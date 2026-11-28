"""Behavioral checks for honest suite discovery and executed JUnit counts.
A runner accepting empty/skipped reports or absent module trees must fail these.
"""
import importlib.util
from pathlib import Path
import tempfile
import unittest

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

    def test_missing_report_and_untrusted_suite_fail(self):
        with tempfile.TemporaryDirectory() as root:
            with self.assertRaises((ValueError, OSError)): runner.junit_counts(Path(root)/'absent.xml')
            with self.assertRaises(ValueError): runner.suite_ready('foundation;touch pwned',Path(root))
