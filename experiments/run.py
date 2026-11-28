#!/usr/bin/env python3
"""Execute the frozen synthetic H1-H5 cognition probes and report only observations."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / 'experiments/fixtures.json'
EXPECTED_ARMS = ('candidate', 'baseline', 'ablation')


def stable_json(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':'), ensure_ascii=False, allow_nan=False)


def validate_report(report, fixture):
    errors = []
    expected = [case['id'] for case in fixture['cases']]
    if not isinstance(report, dict) or report.get('mode') != 'fixture-only':
        return ['probe output is not a fixture-only report'], []
    if report.get('seed') != fixture['seed'] or report.get('model') != fixture['model']:
        errors.append('probe model or seed differs from the frozen fixture')
    cases = report.get('cases')
    if not isinstance(cases, list) or not cases:
        return [*errors, 'probe produced no executed H1-H5 cases'], []
    seen = set()
    for index, case in enumerate(cases):
        if not isinstance(case, dict):
            errors.append(f'case {index} is not an object')
            continue
        case_id = case.get('id')
        if case_id not in expected:
            errors.append(f'case {index} has an unknown stable ID')
            continue
        if case_id in seen:
            errors.append(f'duplicate case ID: {case_id}')
        seen.add(case_id)
        if case.get('status') not in ('passed', 'failed'):
            errors.append(f'{case_id} has an absent, skipped or invalid status')
        if case.get('hypothesis') != fixture['cases'][expected.index(case_id)]['hypothesis']:
            errors.append(f'{case_id} hypothesis differs from the frozen fixture')
        if not isinstance(case.get('failures'), list):
            errors.append(f'{case_id} has no explicit assertion-failure list')
        elif case['status'] == 'failed' and not case['failures']:
            errors.append(f'{case_id} failed without preserving assertion details')
        for arm in EXPECTED_ARMS:
            measured = case.get(arm)
            if not isinstance(measured, dict) or not measured.get('name'):
                errors.append(f'{case_id} has no named {arm} arm')
                continue
            if not isinstance(measured.get('budget'), dict) or not isinstance(measured.get('usage'), dict):
                errors.append(f'{case_id} {arm} arm omits budget or actual usage')
            metrics = measured.get('metrics')
            if not isinstance(metrics, dict) or not metrics:
                errors.append(f'{case_id} {arm} arm omits measured metrics')
    if seen != set(expected):
        errors.append('one or more frozen H1-H5 case IDs were not executed')
    return errors, cases


def junit_bytes(cases, integrity_errors):
    suite = ET.Element('testsuite', name='cognition-experiments', tests=str(len(cases) + bool(integrity_errors)),
                       failures=str(sum(1 for case in cases if case.get('status') == 'failed') + bool(integrity_errors)),
                       errors='0', skipped='0')
    for case in cases:
        identifier = str(case.get('id', 'invalid-case'))
        node = ET.SubElement(suite, 'testcase', classname='qq.cognition.' + str(case.get('hypothesis', 'invalid')),
                             name=identifier)
        if case.get('status') != 'passed':
            failure = ET.SubElement(node, 'failure', type='assertion', message=identifier + ' assertions failed')
            failure.text = '\n'.join(str(item) for item in case.get('failures', [])) or 'No passing result was recorded.'
    if integrity_errors:
        node = ET.SubElement(suite, 'testcase', classname='qq.cognition.runner', name='report-integrity')
        failure = ET.SubElement(node, 'failure', type='report-integrity', message='Probe report is incomplete or invalid')
        failure.text = '\n'.join(integrity_errors)
    return ET.tostring(suite, encoding='utf-8', xml_declaration=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fixture-only', action='store_true', required=True,
                        help='require deterministic synthetic probes; no external model calls are supported')
    parser.add_argument('--output', type=Path, required=True, help='JSON observation report destination')
    parser.add_argument('--junit', type=Path, help='optional JUnit sidecar for the same executed cases')
    args = parser.parse_args(argv)
    fixture_bytes = FIXTURE.read_bytes()
    fixture = json.loads(fixture_bytes)
    fixture_sha256 = hashlib.sha256(fixture_bytes).hexdigest()
    expected_cases = fixture.get('cases', [])
    expected_ids = [case.get('id') for case in expected_cases]
    metadata_errors = []
    if fixture.get('version') != 1 or fixture.get('model') != 'fixture/recording/1' or not expected_ids or len(set(expected_ids)) != len(expected_ids):
        raise ValueError('Frozen fixture manifest is invalid')
    probe = Path(os.environ.get('QQ_COGNITION_PROBE', ROOT / 'build-cognition/tests/cognition/qq_cognition_probe')).resolve()
    payload = None
    execution_error = None
    try:
        completed = subprocess.run([str(probe), str(FIXTURE)], cwd=ROOT, text=True, capture_output=True,
                                   timeout=300, check=False)
        try:
            payload = json.loads(completed.stdout)
        except json.JSONDecodeError as error:
            execution_error = f'probe emitted invalid JSON: {error}'
        if completed.returncode:
            metadata_errors.append(f'probe exited with status {completed.returncode}')
    except (OSError, subprocess.TimeoutExpired) as error:
        execution_error = f'probe did not complete: {error}'
    if execution_error:
        metadata_errors.append(execution_error)
    if payload is None:
        payload = {'mode': 'fixture-only', 'seed': fixture['seed'], 'model': fixture['model'], 'cases': []}
    validation_errors, cases = validate_report(payload, fixture)
    errors = [*metadata_errors, *validation_errors]
    sources = sorted((ROOT / 'backend/cognition').rglob('*.cpp')) + sorted((ROOT / 'backend/cognition').rglob('*.hpp'))
    implementation = hashlib.sha256()
    for source in sources:
        implementation.update(str(source.relative_to(ROOT)).encode('utf-8'))
        implementation.update(b'\0')
        implementation.update(source.read_bytes())
    report = {'version': 1, 'mode': 'fixture-only', 'seed': fixture['seed'], 'model': fixture['model'],
              'fixture_sha256': fixture_sha256, 'canonical_fixture_sha256': hashlib.sha256(stable_json(fixture).encode('utf-8')).hexdigest(),
              'implementation_sha256': implementation.hexdigest(),
              'probe_source_sha256': hashlib.sha256((ROOT / 'experiments/probe.cpp').read_bytes()).hexdigest(),
              'probe_binary_sha256': hashlib.sha256(probe.read_bytes()).hexdigest() if probe.is_file() else None,
              'limitations': fixture['limitations'], 'cases': cases, 'validation_errors': errors}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2, ensure_ascii=False, allow_nan=False) + '\n', encoding='utf-8')
    if args.junit:
        args.junit.parent.mkdir(parents=True, exist_ok=True)
        args.junit.write_bytes(junit_bytes(cases, errors))
    return 1 if errors or any(case.get('status') != 'passed' for case in cases) else 0


if __name__ == '__main__':
    raise SystemExit(main())
