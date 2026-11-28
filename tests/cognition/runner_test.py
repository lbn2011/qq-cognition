#!/usr/bin/env python3
"""Report plumbing tests; the fake probe is never research evidence."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
RUNNER = ROOT / 'experiments/run.py'
FIXTURE = json.loads((ROOT / 'experiments/fixtures.json').read_text())


def observation(failure=False, empty=False):
    cases = []
    for item in FIXTURE['cases']:
        arm = {'name': 'test-only-observation', 'budget': {'max_model_calls': 1},
               'usage': {'model_calls': 0}, 'metrics': {'observed': 1}}
        bad = failure and not cases
        cases.append({'id': item['id'], 'hypothesis': item['hypothesis'], 'status': 'failed' if bad else 'passed',
                      'failures': ['injected assertion failure'] if bad else [],
                      'candidate': arm, 'baseline': arm, 'ablation': arm})
    return {'mode': 'fixture-only', 'seed': 42, 'model': 'fixture/recording/1', 'cases': [] if empty else cases}


class RunnerReports(unittest.TestCase):
    def invoke(self, payload, junit=True):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        directory = Path(temp.name)
        probe = directory / 'probe'
        probe.write_text('#!' + sys.executable + '\nimport json\nprint(' + repr(json.dumps(payload)) + ')\n')
        probe.chmod(0o700)
        output = directory / 'result.json'
        sidecar = directory / 'result.xml'
        args = [sys.executable, str(RUNNER), '--fixture-only', '--output', str(output)]
        if junit:
            args += ['--junit', str(sidecar)]
        env = dict(os.environ, QQ_COGNITION_PROBE=str(probe))
        result = subprocess.run(args, cwd=ROOT, env=env, text=True, capture_output=True, timeout=15)
        return result, output, sidecar

    def test_optional_junit_preserves_json_case_identity(self):
        plain, output, absent = self.invoke(observation(), False)
        self.assertEqual(plain.returncode, 0, plain.stderr)
        self.assertFalse(absent.exists())
        plain_ids = [case['id'] for case in json.loads(output.read_text())['cases']]
        both, output, xml = self.invoke(observation())
        self.assertEqual(both.returncode, 0, both.stderr)
        json_ids = [case['id'] for case in json.loads(output.read_text())['cases']]
        xml_ids = [case.get('name') for case in ET.parse(xml).iter('testcase')]
        self.assertEqual(plain_ids, json_ids)
        self.assertEqual(json_ids, xml_ids)
        self.assertEqual(len(xml_ids), 5)

    def test_actual_failure_remains_failure_in_both_reports(self):
        process, output, xml = self.invoke(observation(failure=True))
        self.assertNotEqual(process.returncode, 0)
        self.assertEqual(json.loads(output.read_text())['cases'][0]['status'], 'failed')
        failures = list(ET.parse(xml).iter('failure'))
        self.assertEqual(len(failures), 1)
        self.assertIn('injected assertion failure', failures[0].text)

    def test_zero_case_probe_cannot_pass(self):
        process, output, xml = self.invoke(observation(empty=True))
        self.assertNotEqual(process.returncode, 0)
        report = json.loads(output.read_text())
        self.assertEqual(report['cases'], [])  # Never invent a research observation for missing execution.
        self.assertTrue(report['validation_errors'])
        self.assertTrue(list(ET.parse(xml).iter('failure')))

    def test_skipped_or_duplicate_case_cannot_pass(self):
        for mutation in ('skipped', 'duplicate', 'missing'):
            with self.subTest(mutation=mutation):
                payload = observation()
                if mutation == 'skipped':
                    payload['cases'][0]['status'] = 'skipped'
                elif mutation == 'duplicate':
                    payload['cases'][1] = payload['cases'][0]
                else:
                    payload['cases'].pop()
                process, _, _ = self.invoke(payload)
                self.assertNotEqual(process.returncode, 0)


if __name__ == '__main__':
    unittest.main()
