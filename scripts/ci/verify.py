#!/usr/bin/env python3
"""Exact-SHA remote verification; behavior implemented after adversarial RED."""
class VerificationError(RuntimeError):
    pass

def validate_run(run, sha, ref, request_id=None, bootstrap=False):
    return None

def validate_report(report, sha, suite, expect='success', request_id=None, legacy_red=False):
    return None

def extract_archive(data, destination, expected_digest):
    return None

if __name__ == '__main__':
    raise SystemExit('verification command is not implemented')
