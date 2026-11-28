#!/usr/bin/env python3
"""Behavioral RED stub: suite/count acceptance is intentionally unimplemented."""
def suite_ready(suite, root):
    return True

def junit_counts(path):
    return {'test_count': 0, 'failed_count': 0, 'skipped_count': 0, 'failures': []}
