"""Adversarial trust-boundary tests; these never call GitHub or compile locally."""
import copy
from contextlib import redirect_stderr, redirect_stdout
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('verify', ROOT/'scripts/ci/verify.py')
verify = importlib.util.module_from_spec(spec)
spec.loader.exec_module(verify)
SHA = 'a'*40
REF = 'foundation-ci'
REQUEST = 'request_fixture_1'

def run_fixture():
    return {'id':123,'run_attempt':1,'head_sha':SHA,'head_branch':REF,'event':'workflow_dispatch','path':'.github/workflows/verify.yml','display_title':f'verify-foundation-{SHA}-{REQUEST}','repository':{'full_name':'lbn2011/qq-cognition'},'head_repository':{'full_name':'lbn2011/qq-cognition'},'status':'completed','conclusion':'success'}

def report_fixture():
    return {'schema_version':1,'repository':'lbn2011/qq-cognition','run_id':'123','run_attempt':'1','workflow_path':'.github/workflows/verify.yml','event':'workflow_dispatch','ref':REF,'head_sha':SHA,'request_id':REQUEST,'requested_suite':'foundation','suites':{'foundation':{'status':'passed','required':True,'test_count':9,'failed_count':0,'skipped_count':0,'failures':[],'required_counts':{'cpp':2,'python':2,'schema':1,'frontend':1,'sanitizer':2,'security':1},'commands':[{'argv':['ctest'],'exit_code':0}]}},'files':{'ctest.xml':'b'*64}}

class VerifyTrustTests(unittest.TestCase):
    def test_accepts_exact_successful_run(self):
        verify.validate_run(run_fixture(),SHA,REF,REQUEST)
        verify.validate_report(report_fixture(),SHA,'foundation',request_id=REQUEST)

    def test_rejects_wrong_head_and_request(self):
        for field,value in [('head_sha','b'*40),('head_branch','other'),('event','push'),('path','.github/workflows/other.yml'),('display_title','unrelated'),('repository',{'full_name':'attacker/repo'})]:
            with self.subTest(field=field):
                run = run_fixture(); run[field] = value
                with self.assertRaises(verify.VerificationError): verify.validate_run(run,SHA,REF,REQUEST)

    def test_rejects_in_progress_skipped_and_unrelated_green(self):
        for change in [{'status':'in_progress'},{'conclusion':'skipped'},{'head_repository':{'full_name':'fork/repo'}}]:
            run = {**run_fixture(),**change}
            with self.assertRaises(verify.VerificationError): verify.validate_run(run,SHA,REF,REQUEST)

    def test_empty_ctest_fails(self):
        report = report_fixture(); report['suites']['foundation']['test_count'] = 0
        with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation',request_id=REQUEST)

    def test_missing_required_category_and_skipped_tests_fail(self):
        for key in ['cpp','python','schema','frontend','sanitizer','security']:
            report = report_fixture(); report['suites']['foundation']['required_counts'][key]=0
            with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation',request_id=REQUEST)
        report=report_fixture(); report['suites']['foundation']['skipped_count']=1
        with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation',request_id=REQUEST)

    def test_bootstrap_exact_push_and_named_failure(self):
        run=run_fixture(); run.update(event='push',display_title=f'verify-foundation-{SHA}-bootstrap',conclusion='failure')
        verify.validate_run(run,SHA,REF,bootstrap=True)
        report=report_fixture(); report.update(event='push',request_id='bootstrap')
        report['suites']['foundation'].update(status='failed',failure_kind='test',failed_count=1,failures=[{'name':'valid Scope is accepted','message':'expected Json'}],commands=[{'argv':['ctest'],'exit_code':8}])
        verify.validate_report(report,SHA,'foundation',expect='failure')
        report['suites']['foundation'].update(failed_count=0,failures=[])
        with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation',expect='failure')

    def test_compile_failure_is_not_behavioral_red(self):
        report=report_fixture(); report['suites']['foundation'].update(status='failed',failed_count=0,failures=[],failure_kind='compile',commands=[{'argv':['cmake','--build'],'exit_code':2}])
        with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation',expect='failure')

    def test_missing_absent_or_failed_suite_cannot_pass(self):
        for suites in [{},{'foundation':{'status':'not_implemented'}},{'foundation':{'status':'failed'}}]:
            report={**report_fixture(),'suites':suites}
            with self.assertRaises(verify.VerificationError): verify.validate_report(report,SHA,'foundation')

    def test_safe_extract_and_digest(self):
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,'w') as archive: archive.writestr('verification.json','{}')
        data=stream.getvalue()
        with tempfile.TemporaryDirectory() as target:
            verify.extract_archive(data,Path(target),'sha256:'+hashlib.sha256(data).hexdigest())
            self.assertEqual((Path(target)/'verification.json').read_text(),'{}')
            with self.assertRaises(verify.VerificationError): verify.extract_archive(data,Path(target),'sha256:'+'0'*64)

    def test_rejects_artifact_path_traversal_and_symlink(self):
        for name in ['../outside','/absolute','a/../../outside','windows\\outside']:
            stream=io.BytesIO()
            with zipfile.ZipFile(stream,'w') as archive: archive.writestr(name,'x')
            data=stream.getvalue()
            with tempfile.TemporaryDirectory() as target:
                with self.assertRaises(verify.VerificationError): verify.extract_archive(data,Path(target),'sha256:'+hashlib.sha256(data).hexdigest())
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,'w') as archive:
            entry=zipfile.ZipInfo('link'); entry.create_system=3; entry.external_attr=0o120777<<16; archive.writestr(entry,'../outside')
        data=stream.getvalue()
        with tempfile.TemporaryDirectory() as target:
            with self.assertRaises(verify.VerificationError): verify.extract_archive(data,Path(target),'sha256:'+hashlib.sha256(data).hexdigest())


class VerifyLifecycleTests(unittest.TestCase):
    """Run main with only the git/gh process boundary and clock faked."""
    def setUp(self):
        self.directory=tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.root=Path(self.directory.name)
        self.api_run={**run_fixture(),'html_url':'https://github.com/lbn2011/qq-cognition/actions/runs/123'}
        self.report=report_fixture(); self.payload=b'executed fixture evidence\n'
        self.report['files']={'payload.txt':hashlib.sha256(self.payload).hexdigest()}
        self.registered=True; self.workflow_state='active'; self.dispatch_error=False
        self.batches=None; self.poll_count=0; self.clock=0.0; self.sleeps=[]
        self.calls=[]; self.dispatches=[]; self.artifacts=None
        self.jobs=[{'status':'completed','conclusion':'success'}]; self.zip_requests=0

    def archive(self):
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,'w') as archive:
            archive.writestr(zipfile.ZipInfo('verification.json',(2026,11,28,0,0,0)),json.dumps(self.report))
            archive.writestr(zipfile.ZipInfo('payload.txt',(2026,11,28,0,0,0)),self.payload)
        return stream.getvalue()

    def fake_process(self,argv,**kwargs):
        self.calls.append(list(argv))
        if argv[0]=='git':
            outputs={('status','--porcelain','--untracked-files=no'):'',
                     ('remote','get-url','origin'):'https://github.com/lbn2011/qq-cognition.git\n',
                     ('ls-remote','--exit-code','origin','refs/heads/'+REF):SHA+'\trefs/heads/'+REF+'\n',
                     ('rev-parse','HEAD'):SHA+'\n',('branch','--show-current'):REF+'\n',
                     ('fetch','--no-tags','origin','refs/heads/'+REF):'',
                     ('merge-base','--is-ancestor',SHA,'FETCH_HEAD'):''}
            key=tuple(argv[1:])
            if key not in outputs: raise AssertionError('Unexpected git command: '+repr(argv))
            return subprocess.CompletedProcess(argv,0,outputs[key],'')
        self.assertEqual(argv[:3],['gh','api','--method'])
        method,path=argv[3:5]; prefix='repos/lbn2011/qq-cognition'
        if path==prefix: value={'default_branch':'main'}
        elif path==prefix+'/contents/.github/workflows/verify.yml?ref=main':
            if not self.registered:
                return subprocess.CompletedProcess(argv,1,b'',b'gh: Not Found (HTTP 404)')
            value={'path':'.github/workflows/verify.yml'}
        elif path==prefix+'/actions/workflows/verify.yml':
            value={'state':self.workflow_state,'path':'.github/workflows/verify.yml'}
        elif path==prefix+'/actions/workflows/verify.yml/dispatches':
            self.assertEqual(method,'POST'); self.dispatches.append(json.loads(kwargs['input']))
            if self.dispatch_error:
                return subprocess.CompletedProcess(argv,1,b'',b'gh: Forbidden (HTTP 403)')
            return subprocess.CompletedProcess(argv,0,b'',b'')
        elif path.startswith(prefix+'/actions/workflows/verify.yml/runs?'):
            event='workflow_dispatch' if self.registered else 'push'
            self.assertEqual(path,prefix+'/actions/workflows/verify.yml/runs?branch='+REF+'&head_sha='+SHA+'&event='+event+'&per_page=100')
            batches=self.batches if self.batches is not None else [[self.api_run]]
            value={'workflow_runs':batches[min(self.poll_count,len(batches)-1)]}; self.poll_count+=1
        elif path==prefix+'/actions/runs/123': value=self.api_run
        elif path==prefix+'/actions/runs/123/attempts/1/jobs?per_page=100': value={'jobs':self.jobs}
        elif path==prefix+'/actions/runs/123/artifacts?per_page=100':
            value={'artifacts':self.artifacts if self.artifacts is not None else [
                {'id':456,'name':'verify-'+SHA+'-1','expired':False,
                 'digest':'sha256:'+hashlib.sha256(self.archive()).hexdigest()}]}
        elif path==prefix+'/actions/artifacts/456/zip':
            self.zip_requests+=1
            return subprocess.CompletedProcess(argv,0,self.archive(),b'')
        else: raise AssertionError('Unexpected GitHub API request: '+repr(argv))
        self.assertEqual(method,'GET')
        return subprocess.CompletedProcess(argv,0,json.dumps(value).encode(),b'')

    def advance_clock(self,seconds):
        self.assertGreater(seconds,0); self.sleeps.append(seconds); self.clock+=seconds

    def invoke(self,*extra):
        stdout=io.StringIO(); stderr=io.StringIO()
        argv=['--suite','foundation','--sha',SHA,'--ref',REF,'--timeout-seconds','6',
              '--download-dir',str(self.root/'download'),*extra]
        with patch.object(verify,'ROOT',self.root), \
             patch.object(verify.subprocess,'run',side_effect=self.fake_process), \
             patch.object(verify.uuid,'uuid4',return_value=SimpleNamespace(hex=REQUEST)), \
             patch.object(verify.time,'monotonic',side_effect=lambda:self.clock), \
             patch.object(verify.time,'sleep',side_effect=self.advance_clock), \
             redirect_stdout(stdout),redirect_stderr(stderr):
            code=verify.main(argv)
        return code,stdout.getvalue(),stderr.getvalue()

    def test_registered_dispatch_waits_for_its_request_and_exact_run(self):
        foreign={**self.api_run,'id':999,'display_title':'verify-foundation-'+SHA+'-other-request'}
        wrong_sha={**self.api_run,'id':998,'head_sha':'b'*40}
        wrong_workflow={**self.api_run,'id':997,'path':'.github/workflows/unrelated.yml'}
        active={**self.api_run,'status':'in_progress','conclusion':None}
        self.batches=[[foreign,wrong_sha,wrong_workflow],[foreign,active],[foreign,self.api_run]]
        code,output,error=self.invoke('--timeout-seconds','20')
        self.assertEqual((code,error),(0,''))
        receipt=json.loads(output)
        self.assertEqual(receipt['run_url'],'https://github.com/lbn2011/qq-cognition/actions/runs/123')
        self.assertEqual(receipt['mode'],'workflow_dispatch'); self.assertEqual(receipt['head_sha'],SHA)
        self.assertEqual(self.dispatches,[{'ref':REF,'inputs':{'suite':'foundation','expected_sha':SHA,'request_id':REQUEST}}])
        self.assertEqual(self.sleeps,[5,5])
        self.assertEqual((self.root/'download/payload.txt').read_bytes(),self.payload)
        self.assertEqual(self.zip_requests,1)

    def test_unregistered_main_uses_exact_push_without_dispatch(self):
        self.registered=False
        self.api_run.update(event='push',display_title='verify-foundation-'+SHA+'-bootstrap')
        self.report.update(event='push',request_id='bootstrap')
        code,output,error=self.invoke()
        self.assertEqual((code,error),(0,''))
        self.assertEqual(json.loads(output)['mode'],'push_bootstrap'); self.assertEqual(self.dispatches,[])

    def test_explicit_historical_bootstrap_binds_selected_run(self):
        self.api_run.update(event='push',display_title='verify-foundation-'+SHA+'-bootstrap')
        self.report.update(event='push',request_id='bootstrap')
        code,output,error=self.invoke('--bootstrap-run','123')
        self.assertEqual((code,error),(0,'')); self.assertEqual(json.loads(output)['artifact_id'],456)
        self.assertEqual(self.dispatches,[])
        self.assertIn(['git','merge-base','--is-ancestor',SHA,'FETCH_HEAD'],self.calls)

    def test_disabled_workflow_and_dispatch_denial_fail_preflight(self):
        self.workflow_state='disabled_manually'
        code,output,error=self.invoke()
        self.assertEqual((code,output),(2,'')); self.assertIn('disabled',error); self.assertEqual(self.poll_count,0)
        self.workflow_state='active'; self.dispatch_error=True
        code,output,error=self.invoke()
        self.assertEqual((code,output),(2,'')); self.assertIn('HTTP 403',error); self.assertEqual(self.poll_count,0)

    def test_request_delay_times_out_with_controlled_clock(self):
        self.batches=[[{**self.api_run,'display_title':'another-request'}]]
        code,output,error=self.invoke()
        self.assertEqual((code,output),(3,'')); self.assertIn('Timed out waiting for the exact run',error)
        self.assertEqual(self.sleeps,[5,1]); self.assertEqual(self.clock,6); self.assertEqual(self.zip_requests,0)

    def test_run_sha_drift_cannot_select_unrelated_success(self):
        self.api_run['head_sha']='b'*40
        code,output,error=self.invoke()
        self.assertEqual((code,output),(3,'')); self.assertIn('exact run',error); self.assertEqual(self.zip_requests,0)

    def test_run_ref_and_repository_drift_are_rejected_before_download(self):
        for field,value in [('head_branch','wrong-ref'),('repository',{'full_name':'other/repository'})]:
            with self.subTest(field=field):
                self.api_run=run_fixture(); self.api_run[field]=value
                code,output,error=self.invoke()
                self.assertEqual((code,output),(1,'')); self.assertIn('Run ',error); self.assertEqual(self.zip_requests,0)

    def test_incomplete_or_skipped_jobs_cannot_pass(self):
        for job in [{'status':'in_progress','conclusion':None},{'status':'completed','conclusion':'skipped'}]:
            with self.subTest(job=job):
                self.jobs=[job]; code,output,error=self.invoke()
                self.assertEqual((code,output),(1,'')); self.assertIn('unfinished or skipped',error); self.assertEqual(self.zip_requests,0)

    def test_absent_expired_or_wrong_attempt_artifact_returns_missing(self):
        for artifacts in [[],[{'id':456,'name':'verify-'+SHA+'-1','expired':True}],
                          [{'id':456,'name':'verify-'+SHA+'-2','expired':False,'digest':'sha256:'+'a'*64}]]:
            with self.subTest(artifacts=artifacts):
                self.artifacts=artifacts; code,output,error=self.invoke()
                self.assertEqual((code,output),(3,'')); self.assertIn('exact-attempt artifact',error); self.assertEqual(self.zip_requests,0)

    def test_report_sha_ref_request_and_run_attempt_drift_are_rejected(self):
        for field,value in [('head_sha','b'*40),('ref','other-ref'),('request_id','other-request'),('run_attempt','2')]:
            with self.subTest(field=field):
                self.report=report_fixture(); self.report['files']={'payload.txt':hashlib.sha256(self.payload).hexdigest()}
                self.report[field]=value; code,output,error=self.invoke()
                self.assertEqual((code,output),(1,'')); self.assertTrue(error.strip())

    def test_hashed_evidence_tampering_fails_after_real_extraction(self):
        self.report['files']['payload.txt']='0'*64
        code,output,error=self.invoke()
        self.assertEqual((code,output),(1,'')); self.assertIn('Evidence file hash mismatch',error)
        self.assertTrue((self.root/'download/verification.json').is_file())


class ReportNoticeTests(unittest.TestCase):
    def exercise_notices(self,custom=False,commands=True):
        spec=importlib.util.spec_from_file_location('foundation_report',ROOT/'scripts/ci/report.py')
        report_module=importlib.util.module_from_spec(spec); spec.loader.exec_module(report_module)
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)
            for relative in ('infra/ci/toolchains.lock.json','infra/ci/images.lock.json','infra/dependencies.lock.json',
                             'cmake/Dependencies.cmake','scripts/ci/requirements.lock','frontend/package-lock.json'):
                path=root/relative; path.parent.mkdir(parents=True,exist_ok=True); path.write_text('{}')
            normal=root/('selected/native' if custom else 'build-foundation'); sanitizer=Path(str(normal)+'-san')
            notices={normal/'_deps/fmt-src/LICENSE.normal':b'foundation normal fmt notice\n',
                     sanitizer/'_deps/json-src/COPYING.sanitizer':b'foundation sanitizer json notice\n'}
            decoys=[root/'build-docker/_deps/docker-src/LICENSE.decoy',root/'build-memory/_deps/memory-src/LICENSE.decoy']
            if custom: decoys.append(root/'build-foundation/_deps/stale-src/LICENSE.decoy')
            for path,data in [*notices.items(),*((path,b'WRONG SUITE OR UNSELECTED BUILD\n') for path in decoys)]:
                path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(data)
            argv=[{'argv':['cmake','-S','.', '-B',str(build),'-DQQ_SUITE=foundation','-DQQ_SANITIZE='+mode],
                   'cwd':'.','exit_code':0} for build,mode in [(normal,'OFF'),(sanitizer,'ON')]]
            out=root/'artifacts/foundation'; out.mkdir(parents=True)
            (out/'result.json').write_text(json.dumps({'status':'passed','commands':argv if commands else []}))
            env={'GITHUB_REPOSITORY':'lbn2011/qq-cognition','GITHUB_SHA':SHA,'GITHUB_RUN_ID':'123',
                 'GITHUB_RUN_ATTEMPT':'1','GITHUB_REF_NAME':REF,'GITHUB_EVENT_NAME':'push','REQUESTED_SUITE':'foundation'}
            tool=subprocess.CompletedProcess([],0,'fixture tool version\n')
            with patch.object(report_module,'ROOT',root),patch.dict(os.environ,env,clear=True), \
                 patch.object(report_module.subprocess,'run',return_value=tool):
                report_module.suite_report('foundation')
            copied={path.name:path.read_bytes() for path in (out/'licenses').rglob('*') if path.is_file()}
            want={path.name:data for path,data in notices.items()} if commands else {}
            self.assertEqual(copied,want,'Only actual selected normal/sanitizer notices belong in the artifact')
            self.assertEqual(json.loads((out/'job.json').read_text())['suite'],'foundation')

    def test_selected_normal_and_sanitizer_notices_exclude_docker_decoy(self):
        self.exercise_notices()

    def test_custom_build_directories_exclude_stale_default_notices(self):
        self.exercise_notices(custom=True)

    def test_no_recorded_build_does_not_collect_other_suite_notices(self):
        self.exercise_notices(commands=False)
