#!/usr/bin/env python3
"""Bind suite evidence to a GitHub run; merge only matching immutable identities."""
from datetime import datetime, timezone
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(Path(__file__).parent))
from run_suite import SUITES, suite_ready

def identity():
    return {'schema_version':1,'repository':os.environ['GITHUB_REPOSITORY'],'workflow_path':'.github/workflows/verify.yml',
            'head_sha':os.environ['GITHUB_SHA'],'run_id':os.environ['GITHUB_RUN_ID'],'run_attempt':os.environ['GITHUB_RUN_ATTEMPT'],
            'ref':os.environ['GITHUB_REF_NAME'],'event':os.environ['GITHUB_EVENT_NAME'],'request_id':os.environ.get('REQUEST_ID') or None,
            'requested_suite':os.environ.get('REQUESTED_SUITE','foundation')}

def suite_report(name):
    out=ROOT/'artifacts'/name; out.mkdir(parents=True,exist_ok=True)
    report=identity(); report['suite']=name
    (out/'job.json').write_text(json.dumps(report,indent=2)+'\n')
    if not (out/'result.json').exists():
        (out/'result.json').write_text(json.dumps({'status':'failed','test_count':0,'failed_count':0,'skipped_count':0,'commands':[],
            'required_counts':{},'failures':[],'failure_kind':'setup','error':'Setup failed before the suite runner produced evidence'},indent=2)+'\n')
    locks=['infra/ci/toolchains.lock.json','infra/ci/images.lock.json','infra/dependencies.lock.json','cmake/Dependencies.cmake','scripts/ci/requirements.lock','frontend/package-lock.json']
    for relative in locks:
        target=out/'locks'/relative; target.parent.mkdir(parents=True,exist_ok=True); shutil.copyfile(ROOT/relative,target)
    versions={}
    for name,command in {'python':[sys.executable,'--version'],'node':['node','--version'],'npm':['npm','--version'],'cmake':['cmake','--version'],'ninja':['ninja','--version'],'clang':['clang++','--version'],'docker':['docker','--version']}.items():
        try:
            value=subprocess.run(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=10)
            versions[name]={'argv':command,'exit_code':value.returncode,'output':value.stdout[:3000]}
        except (OSError,subprocess.TimeoutExpired) as error: versions[name]={'argv':command,'exit_code':127,'output':str(error)}
    (out/'versions.json').write_text(json.dumps(versions,indent=2)+'\n')
    licenses={}
    package_lock=json.loads((ROOT/'frontend/package-lock.json').read_text())
    for package,entry in package_lock.get('packages',{}).items():
        if package: licenses[package]={'version':entry.get('version'),'license':entry.get('license','SEE INSTALLED PACKAGE NOTICE')}
    (out/'npm-licenses.json').write_text(json.dumps(licenses,indent=2)+'\n')
    # Preserve actual upstream notices fetched by CMake. No copied source is committed.
    for build in (ROOT/('build-'+name),ROOT/('build-'+name+'-san')):
        deps=build/'_deps'
        if deps.exists():
            for source in deps.glob('*-src'):
                for pattern in ('LICENSE*','COPYING*'):
                    for path in source.glob(pattern):
                        if path.is_file() and path.stat().st_size<1024*1024:
                            target=out/'licenses'/source.name/path.name; target.parent.mkdir(parents=True,exist_ok=True); shutil.copyfile(path,target)

def merge_reports():
    directory=ROOT/'artifacts'; directory.mkdir(exist_ok=True)
    report=identity(); report['collected_at']=datetime.now(timezone.utc).isoformat(); report['suites']={}
    selected=json.loads(os.environ['SELECTED_SUITES'])
    for name in SUITES:
        path=directory/name/'result.json'
        if name not in selected:
            report['suites'][name]={'status':'not_requested' if suite_ready(name) else 'not_implemented','test_count':0,'failed_count':0,'skipped_count':0,'commands':[]}
            continue
        job=directory/name/'job.json'
        if not path.is_file() or not job.is_file(): raise RuntimeError('Missing required suite evidence: '+name)
        identity_file=json.loads(job.read_text())
        for key,value in identity().items():
            if identity_file.get(key)!=value: raise RuntimeError('Mixed run evidence: '+name+':'+key)
        report['suites'][name]=json.loads(path.read_text())
    report['files']={str(p.relative_to(directory)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(directory.rglob('*')) if p.is_file() and p.name!='verification.json'}
    (directory/'verification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({name:value['status'] for name,value in report['suites'].items()},indent=2))
    return 0 if all(report['suites'][name]['status']=='passed' for name in selected) else 1

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('--suite',choices=SUITES); parser.add_argument('--merge',action='store_true'); args=parser.parse_args()
    if args.merge: return merge_reports()
    if not args.suite: parser.error('--suite or --merge is required')
    suite_report(args.suite); return 0
if __name__=='__main__': raise SystemExit(main())
