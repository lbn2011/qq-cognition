"""Capture actual first-workflow test evidence, even on RED."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET

root = Path("artifacts")
root.mkdir(exist_ok=True)
xml = root / "ctest.xml"
count = failed = 0
failures = []
for report_path in [xml, root / 'python.xml']:
    if not report_path.exists():
        continue
    document = ET.parse(report_path)
    cases = document.findall(".//testcase")
    count = len(cases)
    for case in cases:
        if case.find("failure") is not None:
            failed += 1
            failures.append({"name": case.get("name"), "message": "".join(case.find("failure").itertext())})
status = "passed" if os.environ.get("TEST_CONCLUSION") == "success" and count > 0 else "failed"
report = {"schema_version": 1, "repository": os.environ["GITHUB_REPOSITORY"], "run_id": os.environ["GITHUB_RUN_ID"], "run_attempt": os.environ["GITHUB_RUN_ATTEMPT"], "workflow_path": ".github/workflows/verify.yml", "event": os.environ["GITHUB_EVENT_NAME"], "ref": os.environ["GITHUB_REF_NAME"], "head_sha": subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(), "request_id": os.environ["REQUEST_ID"], "requested_suite": "foundation", "suites": {"foundation": {"status": status, "required": True, "test_count": count, "failed_count": failed, "failures": failures, "commands": [{"argv": ["ctest", "--test-dir", "build/foundation", "-L", "foundation"], "exit_code": 0 if status == "passed" else 8}]}}, "files": {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in (xml, root / 'python.xml') if path.exists()}}
(root / "verification.json").write_text(json.dumps(report, indent=2) + "\n")
