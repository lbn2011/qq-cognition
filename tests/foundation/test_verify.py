"""Adversarial trust-boundary tests; these never call GitHub or compile locally."""
import copy
import hashlib
import importlib.util
import io
from pathlib import Path
import tempfile
import unittest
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
