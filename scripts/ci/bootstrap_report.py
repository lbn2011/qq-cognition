#!/usr/bin/env python3
"""Retired bootstrap reporter: its sparse historical reports are not current passes."""
import sys
if __name__=='__main__':
    print('Retired: use scripts/ci/run_suite.py and scripts/ci/report.py; no evidence was fabricated.',file=sys.stderr)
    raise SystemExit(2)
