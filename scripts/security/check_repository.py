#!/usr/bin/env python3
"""Repository policy checks, with actual assertion evidence (no live secret access)."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]

def main():
    paths=subprocess.check_output(['git','ls-files','-z'],cwd=ROOT).decode().split('\0'); paths=[p for p in paths if p]
    suite=ET.Element('testsuite',name='repository-security'); failed=0
    def check(name,function):
        nonlocal failed
        case=ET.SubElement(suite,'testcase',name=name)
        try: function()
        except Exception as error: failed+=1; ET.SubElement(case,'failure',message=str(error)).text=repr(error)
    def excluded():
        forbidden=('.agent-teams/','.agents/','references/','data/','runtime-data/','node_modules/','build/','artifacts/','.ci-evidence/')
        assert not [p for p in paths if p.startswith(forbidden) or p.endswith(('.pem','.key')) or (Path(p).name.startswith('.env') and p!='.env.example')]
    check('no tracked secrets references data or runtime artifacts',excluded)
    def credentials():
        # Match token syntax, not names such as QQ_UI_BOOTSTRAP_TOKEN or fixtures.
        patterns=[r'gh[pousr]_[A-Za-z0-9]{30,}',r'github_pat_[A-Za-z0-9_]{50,}',r'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----',r'AKIA[0-9A-Z]{16}']
        for path in paths:
            if not (ROOT/path).is_file(): continue
            text=(ROOT/path).read_text(errors='replace')
            assert not any(re.search(pattern,text) for pattern in patterns), 'credential-like content: '+path
    check('no private keys or credential-shaped tokens',credentials)
    def actions():
        for path in paths:
            if path.startswith('.github/workflows/'):
                for repository,pin in re.findall(r'uses:\s+([\w./-]+)@([\w.-]+)',(ROOT/path).read_text()):
                    assert re.fullmatch('[0-9a-f]{40}',pin),repository+' is not commit-pinned'
    check('third-party Actions are immutable commits',actions)
    def packages():
        lock=json.loads((ROOT/'frontend/package-lock.json').read_text())
        assert lock['lockfileVersion']==3
        for name,value in lock['packages'].items():
            if not name: continue
            assert value.get('version') and value.get('integrity','').startswith(('sha512-','sha256-')),name
            assert value.get('resolved','').startswith('https://registry.npmjs.org/'),name
    check('npm dependency graph is integrity locked',packages)
    def python():
        for line in (ROOT/'scripts/ci/requirements.lock').read_text().splitlines():
            if line and not line.startswith('#'): assert re.fullmatch(r'[\w-]+==[\w.]+ --hash=sha256:[0-9a-f]{64}',line),line
    check('Python graph is version and hash locked',python)
    def images():
        lock=json.loads((ROOT/'infra/ci/images.lock.json').read_text())
        compose=(ROOT/'infra/compose.ci.yml').read_text()
        for value in lock.values():
            if isinstance(value,dict) and 'image' in value:
                assert '@sha256:' in value['image'] and value['image'] in compose
    check('service images use the hosted digest lock',images)
    def frontend():
        for path in paths:
            if path.startswith('frontend/src/') and path.endswith(('.ts','.tsx')):
                text=(ROOT/path).read_text(); assert not re.search(r'dangerouslySetInnerHTML|\beval\s*\(|localStorage\s*\.|sessionStorage\s*\.',text),path
    check('UI renders untrusted data without executable HTML or persistent secrets',frontend)
    def licensing():
        inventory=json.loads((ROOT/'infra/dependencies.lock.json').read_text())
        assert inventory['project_license']=='pending-human-selection'
        assert not any(Path(p).name.upper() in ('LICENSE','LICENSE.MD','LICENSE.TXT') and '/' not in p for p in paths)
        assert all(item.get('source') and item.get('license') and item.get('version') for item in inventory['dependencies'])
    check('third-party license inventory and no unsolicited project license',licensing)
    suite.set('tests',str(len(suite))); suite.set('failures',str(failed)); suite.set('skipped','0')
    directory=ROOT/'artifacts'; directory.mkdir(exist_ok=True)
    ET.ElementTree(suite).write(directory/'security.xml',encoding='utf-8',xml_declaration=True)
    print(f'{len(suite)} repository-security assertions, {failed} failed')
    return bool(failed)
if __name__=='__main__': raise SystemExit(main())
