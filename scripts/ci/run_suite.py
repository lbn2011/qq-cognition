#!/usr/bin/env python3
"""Run real, bounded hosted suites; never turn absence into a passing test."""
from __future__ import annotations
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
SUITES = ('foundation','runtime','memory','cognition','frontend','integration')
REQUIRED = {'foundation':('cpp','python','schema','frontend','sanitizer','security'),
            'runtime':('cpp','sanitizer'), 'memory':('cpp','sanitizer','services'),
            'cognition':('cpp','sanitizer','experiments'), 'frontend':('frontend',),
            'integration':('cpp','browser','services','sanitizer')}
PATHS = {'runtime':('backend/core/CMakeLists.txt','backend/adapters/CMakeLists.txt','tests/runtime/CMakeLists.txt','tests/adapters/CMakeLists.txt'),
         'memory':('backend/memory/CMakeLists.txt','tests/memory/CMakeLists.txt'),
         'cognition':('backend/cognition/CMakeLists.txt','tests/cognition/CMakeLists.txt','experiments/run.py'),
         'frontend':('frontend/src/main.tsx','frontend/tests'),
         'integration':('backend/app/CMakeLists.txt','tests/integration/CMakeLists.txt','frontend/e2e')}

def suite_ready(suite, root=ROOT):
    if suite not in (*SUITES,'all'): raise ValueError('Unknown suite: '+suite)
    if suite=='foundation': return True
    if suite=='all': return all(suite_ready(name,root) for name in SUITES)
    if suite=='integration' and not all(suite_ready(name,root) for name in ('runtime','memory','cognition','frontend')): return False
    return all((Path(root)/path).exists() for path in PATHS[suite])

def junit_counts(path):
    """Count actual cases, never the untrusted tests= aggregate attribute."""
    element=ET.parse(path).getroot()
    cases=list(element.iter('testcase'))
    if not cases: raise ValueError('Empty mandatory JUnit report: '+str(path))
    failures=[]; skipped=0; setup_failures=0
    for case in cases:
        if case.find('skipped') is not None or case.get('status') in ('notrun','disabled'):
            skipped+=1
        errors=[*case.findall('failure'),*case.findall('error')]
        if errors:
            name=case.get('name',''); classname=case.get('classname','')
            if case.find('error') is not None or (name==classname and name.endswith(('.test.ts','.test.tsx','.spec.ts','.spec.tsx'))):
                setup_failures+=1
            failures.append({'name':case.get('classname','')+'::'+case.get('name','unnamed'),
                             'message':'\n'.join((''.join(item.itertext()) or item.get('message','Failure')) for item in errors)[:12000]})
    return {'test_count':len(cases),'failed_count':len(failures),'skipped_count':skipped,'setup_failure_count':setup_failures,'failures':failures}

def now(): return datetime.now(timezone.utc).isoformat()

class StageFailed(RuntimeError): pass

class Runner:
    def __init__(self,suite,build_dir=None):
        self.suite=suite; self.out=ROOT/'artifacts'/suite; self.out.mkdir(parents=True,exist_ok=True)
        self.build_dir=(ROOT/(build_dir or ('build-'+suite))).resolve()
        if self.build_dir==ROOT.resolve() or ROOT.resolve() not in self.build_dir.parents:
            raise ValueError('Build directory must be a child of the checkout')
        self.result={'status':'running','started_at':now(),'test_count':0,'failed_count':0,'skipped_count':0,
                     'commands':[],'required_counts':{},'failures':[],'failure_kind':None}

    def run(self,argv,*,cwd=None,junit=None,category=None,timeout=900,env=None):
        cwd=ROOT if cwd is None else cwd
        index=len(self.result['commands']); log=self.out/f'{index:02d}-{Path(argv[0]).name}.log'
        if junit is not None:
            try:
                junit=Path(junit)
                junit.resolve().relative_to((ROOT/'artifacts').resolve())
                # A zero-exit command must produce a new report, not reuse one.
                junit.unlink(missing_ok=True)
            except (OSError,ValueError) as error:
                self.result['failure_kind']='report'
                raise StageFailed('Cannot prepare fresh report: '+str(error)) from error
        start=time.monotonic(); started=now()
        merged=os.environ.copy(); merged.update(env or {})
        with log.open('w') as stream:
            print('+ '+json.dumps(argv),flush=True)
            try:
                process=subprocess.run(argv,cwd=cwd,env=merged,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
                code=process.returncode
            except (OSError,subprocess.TimeoutExpired) as error:
                stream.write(str(error)); code=124 if isinstance(error,subprocess.TimeoutExpired) else 127
        self.result['commands'].append({'argv':argv,'cwd':str(Path(cwd).relative_to(ROOT)) or '.', 'exit_code':code,
                                       'started_at':started,'duration_seconds':round(time.monotonic()-start,3),
                                       'log':str(log.relative_to(ROOT/'artifacts'))})
        print(log.read_text(errors='replace')[-16000:],flush=True)
        counts=None
        if junit is not None:
            try:
                counts=junit_counts(junit)
                for key in ('test_count','failed_count','skipped_count'): self.result[key]+=counts[key]
                self.result['failures'].extend(counts['failures'])
                if category: self.result['required_counts'][category]=self.result['required_counts'].get(category,0)+counts['test_count']
            except (ValueError,OSError,ET.ParseError) as error:
                self.result['failure_kind']='report'; self.result['report_error']=str(error)
                raise StageFailed(str(error)) from error
        if code or (counts and (counts['failed_count'] or counts['skipped_count'])):
            self.result['failure_kind']=('setup' if counts and counts['setup_failure_count']==counts['failed_count'] and counts['failed_count'] else 'test' if counts and counts['failed_count'] else 'command')
            raise StageFailed('Command/test failed: '+json.dumps(argv))

    def cpp(self,sanitizer=False):
        build=Path(str(self.build_dir)+('-san' if sanitizer else ''))
        flags=['cmake','-S','.', '-B',str(build),'-G','Ninja','-DCMAKE_BUILD_TYPE=Debug','-DQQ_SUITE='+self.suite,
               '-DQQ_SANITIZE='+('ON' if sanitizer else 'OFF')]
        if self.suite=='integration': flags+=['-DQQ_BUILD_APP=ON']
        self.run(flags)
        self.run(['cmake','--build',str(build),'--parallel','2'],timeout=1200)
        report=self.out/('sanitizer.xml' if sanitizer else 'cpp.xml')
        label='runtime|adapters' if self.suite=='runtime' else self.suite
        self.run(['ctest','--test-dir',str(build),'--output-on-failure','--no-tests=error','-L',label,'--output-junit',str(report),'--timeout','180'],
                 junit=report,category='sanitizer' if sanitizer else 'cpp',timeout=1500,
                 env={'ASAN_OPTIONS':'detect_leaks=1:halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'})

    def execute(self):
        cleanup_required=False
        try:
            if not suite_ready(self.suite):
                self.result['status']='not_implemented'; self.result['missing_paths']=[p for p in PATHS.get(self.suite,()) if not (ROOT/p).exists()]
                return 4
            if os.environ.get('GITHUB_ACTIONS')!='true': raise StageFailed('Build/install suites are hosted-only')
            if self.suite=='foundation':
                self.run([sys.executable,'scripts/ci/test_python.py'],junit=ROOT/'artifacts/python.xml',category='python')
                self.run([sys.executable,'scripts/contracts/check.py'],junit=ROOT/'artifacts/schema.xml',category='schema')
                self.run([sys.executable,'scripts/security/check_repository.py'],junit=ROOT/'artifacts/security.xml',category='security')
            if self.suite in ('foundation','frontend'):
                self.run(['npm','ci','--ignore-scripts','--no-audit','--no-fund'],cwd=ROOT/'frontend')
                self.run(['npm','audit','--audit-level=high'],cwd=ROOT/'frontend')
                if self.suite=='foundation':
                    self.run(['npm','run','test:foundation'],cwd=ROOT/'frontend',junit=ROOT/'artifacts/frontend-foundation.xml',category='frontend')
                    self.run(['npm','run','build:foundation'],cwd=ROOT/'frontend')
                else:
                    self.run(['npm','run','typecheck'],cwd=ROOT/'frontend')
                    self.run(['npm','run','test','--','--reporter=junit','--outputFile=../artifacts/frontend.xml'],cwd=ROOT/'frontend',junit=ROOT/'artifacts/frontend.xml',category='frontend')
                    self.run(['npm','run','build'],cwd=ROOT/'frontend')
            if self.suite in ('memory','integration'):
                cleanup_required=True
                self.run([sys.executable,'scripts/ci/services.py','start'],junit=ROOT/'artifacts/services.xml',category='services',timeout=300)
            if self.suite!='frontend':
                self.cpp(); self.cpp(sanitizer=True)
            if self.suite=='cognition':
                output=ROOT/'artifacts/experiments.json'
                output.unlink(missing_ok=True)
                try:
                    self.run([sys.executable,'experiments/run.py','--fixture-only','--output','artifacts/experiments.json','--junit',str(self.out/'experiments.xml')],junit=self.out/'experiments.xml',category='experiments')
                finally:
                    if output.is_file(): (self.out/'experiments.json').write_bytes(output.read_bytes())
                try: json.loads(output.read_bytes())
                except (OSError,ValueError) as error: raise StageFailed('Missing or invalid experiment JSON: '+str(error)) from error
            if self.suite=='integration':
                self.run(['npm','ci','--ignore-scripts','--no-audit','--no-fund'],cwd=ROOT/'frontend')
                self.run(['npx','--no-install','playwright','install','--with-deps','chromium'],cwd=ROOT/'frontend')
                self.run(['npm','run','build'],cwd=ROOT/'frontend')
                self.run(['npm','run','test:e2e','--','--reporter=junit'],cwd=ROOT/'frontend',junit=ROOT/'artifacts/browser.xml',category='browser',env={'PLAYWRIGHT_JUNIT_OUTPUT_FILE':str(ROOT/'artifacts/browser.xml'),'QQ_APP_BINARY':str(self.build_dir/'backend/app/qq-server')})
            if any(self.result['required_counts'].get(name,0)<=0 for name in REQUIRED[self.suite]): raise StageFailed('A mandatory test category was not executed')
            self.result['status']='passed'
        except StageFailed as error:
            self.result['status']='failed'; self.result['error']=str(error)
            if self.result['failure_kind'] is None: self.result['failure_kind']='setup'
        finally:
            if cleanup_required and os.environ.get('GITHUB_ACTIONS')=='true':
                try: self.run([sys.executable,'scripts/ci/services.py','stop'],timeout=120)
                except StageFailed as error:
                    self.result['status']='failed'; self.result['cleanup_error']=str(error)
                    if self.result['failure_kind'] is None: self.result['failure_kind']='command'
            self.result['completed_at']=now()
            (self.out/'result.json').write_text(json.dumps(self.result,indent=2)+'\n')
            # Root reports belong to this job; put them under its suite artifact.
            for name in ('python.xml','schema.xml','security.xml','frontend-foundation.xml','frontend.xml','services.xml','browser.xml'):
                path=ROOT/'artifacts'/name
                if path.exists(): (self.out/name).write_bytes(path.read_bytes())
        return 0 if self.result['status']=='passed' else 1


def main():
    parser=argparse.ArgumentParser(description=__doc__); parser.add_argument('--suite',choices=(*SUITES,'all'),required=True); parser.add_argument('--plan',action='store_true')
    parser.add_argument('--build-dir',type=Path,help='Checkout-relative CMake output directory; sanitizer output appends -san')
    args=parser.parse_args()
    if args.plan:
        names=list(SUITES) if args.suite=='all' else [args.suite]
        print(json.dumps({'include':[{'suite':name} for name in names]})); return 0
    if args.suite=='all':
        codes=[Runner(name,args.build_dir/name if args.build_dir else None).execute() for name in SUITES]; return max(codes)
    return Runner(args.suite,args.build_dir).execute()
if __name__=='__main__': raise SystemExit(main())
