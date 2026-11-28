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

    def test_missing_report_and_untrusted_suite_fail(self):
        with tempfile.TemporaryDirectory() as root:
            with self.assertRaises((ValueError, OSError)): runner.junit_counts(Path(root)/'absent.xml')
            with self.assertRaises(ValueError): runner.suite_ready('foundation;touch pwned',Path(root))
