"""Behavioral checks for honest suite discovery and executed JUnit counts.
A runner accepting empty/skipped reports or absent module trees must fail these.
"""
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('run_suite', ROOT/'scripts/ci/run_suite.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)

class SuiteRegistryTests(unittest.TestCase):
    def test_absent_suite_is_not_implemented(self):
        with tempfile.TemporaryDirectory() as root:
            for suite in ('runtime','memory','cognition','frontend','integration','all'):
                self.assertFalse(runner.suite_ready(suite, Path(root)), suite)
            self.assertTrue(runner.suite_ready('foundation', Path(root)))

    def test_empty_ctest_fails(self):
        with tempfile.TemporaryDirectory() as root:
            path=Path(root)/'empty.xml'; path.write_text('<testsuites/>')
            with self.assertRaises(ValueError): runner.junit_counts(path)

    def test_counts_actual_testcases_and_rejects_skips(self):
        with tempfile.TemporaryDirectory() as root:
            path=Path(root)/'tests.xml'
            path.write_text('<testsuites><testsuite tests="999"><testcase name="a"/><testcase name="b"><failure>actual assertion</failure></testcase></testsuite></testsuites>')
            value=runner.junit_counts(path)
            self.assertEqual(value['test_count'],2)
            self.assertEqual(value['failed_count'],1)
            self.assertEqual(value['failures'][0]['message'],'actual assertion')
            path.write_text('<testsuite><testcase name="skip"><skipped/></testcase></testsuite>')
            self.assertEqual(runner.junit_counts(path)['skipped_count'],1)

    def test_loader_error_is_not_behavioral_red(self):
        with tempfile.TemporaryDirectory() as root:
            path=Path(root)/'loader.xml'
            path.write_text('<testsuite><testcase classname="contracts.test.ts" name="contracts.test.ts"><failure>Error: Cannot find module /@fs/contracts.test.ts</failure></testcase></testsuite>')
            value=runner.junit_counts(path)
            self.assertEqual(value['failed_count'],1)
            self.assertEqual(value.get('setup_failure_count',0),1)

    def test_optional_structured_response_rejects_null(self):
        import json
        from jsonschema import Draft202012Validator
        schema=json.loads((ROOT/'contracts/v1/schema.json').read_text())
        cases=json.loads((ROOT/'contracts/fixtures/v1/cases.json').read_text())
        response=next(item['value'] for item in cases if item['dto']=='ModelResponse' and item['valid'])
        response['structured']=None
        validator=Draft202012Validator(schema).evolve(schema={'$ref':'#/$defs/ModelResponse'})
        self.assertFalse(validator.is_valid(response))

    def test_failed_service_teardown_returns_nonzero(self):
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)), patch.object(runner,'suite_ready',return_value=True), patch.dict(runner.os.environ,{'GITHUB_ACTIONS':'true'}):
            instance=runner.Runner('memory')
            instance.result['required_counts']={'cpp':1,'sanitizer':1,'services':1}
            def external(argv,**options):
                if argv[-1]=='stop': raise runner.StageFailed('fixture teardown failed')
            with patch.object(instance,'run',side_effect=external),patch.object(instance,'cpp'):
                self.assertNotEqual(instance.execute(),0)

    def test_integration_uses_declared_browser_script(self):
        # Package-manager/build/services are external; record the runner's real
        # command decisions without starting any of them in this unit test.
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)), patch.object(runner,'suite_ready',return_value=True), patch.dict(runner.os.environ,{'GITHUB_ACTIONS':'true'}):
            instance=runner.Runner('integration'); commands=[]
            instance.result['required_counts']={name:1 for name in runner.REQUIRED['integration']}
            def external(argv,**options): commands.append(argv)
            with patch.object(instance,'run',side_effect=external),patch.object(instance,'cpp'):
                self.assertEqual(instance.execute(),0)
            self.assertIn(['npm','run','test:e2e','--','--reporter=junit'],commands)

    def test_foundation_runs_dependency_audit_before_success(self):
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)), patch.object(runner,'suite_ready',return_value=True), patch.dict(runner.os.environ,{'GITHUB_ACTIONS':'true'}):
            instance=runner.Runner('foundation'); commands=[]
            instance.result['required_counts']={name:1 for name in runner.REQUIRED['foundation']}
            def external(argv,**options): commands.append(argv)
            with patch.object(instance,'run',side_effect=external),patch.object(instance,'cpp'):
                self.assertEqual(instance.execute(),0)
            self.assertIn(['npm','audit','--audit-level=high'],commands)

    def test_cli_accepts_frozen_build_dir_argument(self):
        import contextlib
        import io
        with patch.object(runner.sys,'argv',['run_suite.py','--suite','foundation','--build-dir','build-contract-check','--plan']), contextlib.redirect_stderr(io.StringIO()), contextlib.redirect_stdout(io.StringIO()):
            try: status=runner.main()
            except SystemExit as error: status=error.code
        self.assertEqual(status,0,'frozen runner --build-dir CLI rejected')

    def test_cognition_uses_approved_entrypoint_and_preserves_json(self):
        payload=b'{"fixture_hash":"handoff-fixture","metrics":{"H1":1}}\n'
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)), patch.object(runner,'suite_ready',return_value=True), patch.dict(runner.os.environ,{'GITHUB_ACTIONS':'true'}):
            instance=runner.Runner('cognition'); commands=[]
            instance.result['required_counts']={name:1 for name in runner.REQUIRED['cognition']}
            def external(argv,**options):
                commands.append(argv)
                (Path(root)/'artifacts/experiments.json').write_bytes(payload)
            with patch.object(instance,'run',side_effect=external),patch.object(instance,'cpp'):
                self.assertEqual(instance.execute(),0)
            self.assertIn([runner.sys.executable,'experiments/run.py','--fixture-only','--output','artifacts/experiments.json','--junit',str(instance.out/'experiments.xml')],commands)
            preserved=instance.out/'experiments.json'
            self.assertTrue(preserved.is_file(),'canonical experiment JSON was not included in suite evidence')
            self.assertEqual(preserved.read_bytes(),payload)

    def test_cognition_readiness_uses_planned_experiment_path(self):
        with tempfile.TemporaryDirectory() as root:
            for name in ('backend/cognition/CMakeLists.txt','tests/cognition/CMakeLists.txt','experiments/run.py'):
                path=Path(root)/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_text('')
            self.assertTrue(runner.suite_ready('cognition',Path(root)))

    def test_build_dir_separates_normal_and_sanitizer_commands(self):
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)):
            instance=runner.Runner('foundation'); instance.build_dir=Path(root)/'chosen-build'; commands=[]
            def external(argv,**options): commands.append(argv)
            with patch.object(instance,'run',side_effect=external):
                instance.cpp(); instance.cpp(sanitizer=True)
            for path in (Path(root)/'chosen-build',Path(root)/'chosen-build-san'):
                self.assertIn(['cmake','--build',str(path),'--parallel','2'],commands)

    def test_stale_junit_cannot_satisfy_new_command(self):
        import subprocess
        with tempfile.TemporaryDirectory() as root, patch.object(runner,'ROOT',Path(root)):
            instance=runner.Runner('foundation'); path=instance.out/'stale.xml'
            path.write_text('<testsuite><testcase name="old-success"/></testsuite>')
            with patch.object(runner.subprocess,'run',return_value=subprocess.CompletedProcess(['external-tool'],0)):
                with self.assertRaises(runner.StageFailed):
                    instance.run(['external-tool'],cwd=Path(root),junit=path,category='cpp')
            self.assertEqual(instance.result['test_count'],0)

    def test_missing_report_and_untrusted_suite_fail(self):
        with tempfile.TemporaryDirectory() as root:
            with self.assertRaises((ValueError, OSError)): runner.junit_counts(Path(root)/'absent.xml')
            with self.assertRaises(ValueError): runner.suite_ready('foundation;touch pwned',Path(root))
