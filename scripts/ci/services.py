#!/usr/bin/env python3
"""Hosted-only fixture lifecycle; service readiness is never product verification."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import time
import urllib.request
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]
COMPOSE=['docker','compose','-f',str(ROOT/'infra/compose.ci.yml')]

def command(args): return subprocess.run([*COMPOSE,*args],check=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=180).stdout

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('action',choices=('start','stop')); args=parser.parse_args()
    if os.environ.get('GITHUB_ACTIONS')!='true' or os.environ.get('RUNNER_ENVIRONMENT')!='github-hosted': raise RuntimeError('Database fixtures are hosted-only')
    if args.action=='stop':
        output=command(['logs','--no-color','--tail','200']); (ROOT/'artifacts/service-logs.txt').write_text(output)
        command(['down','--volumes','--remove-orphans']); return
    suite=ET.Element('testsuite',name='service-readiness'); failed=0
    def check(name,function):
        nonlocal failed
        case=ET.SubElement(suite,'testcase',name=name)
        try: function()
        except Exception as error: failed+=1; ET.SubElement(case,'failure',message=str(error)).text=repr(error)
    try:
        command(['up','-d','--wait','--wait-timeout','120'])
        command(['exec','-T','mongo','mongosh','--quiet','--eval','rs.initiate({_id:"qq-ci",members:[{_id:0,host:"localhost:27017"}]})'])
        def mongo():
            deadline=time.monotonic()+60
            while time.monotonic()<deadline:
                result=command(['exec','-T','mongo','mongosh','--quiet','--eval','JSON.stringify(db.hello())'])
                value=json.loads(result)
                if value.get('isWritablePrimary') and value.get('setName')=='qq-ci': return
                time.sleep(1)
            raise RuntimeError('MongoDB replica set did not elect a primary')
        check('MongoDB replica set primary ready',mongo)
        def qdrant():
            deadline=time.monotonic()+60
            while time.monotonic()<deadline:
                try:
                    with urllib.request.urlopen('http://127.0.0.1:6333/readyz',timeout=3) as response:
                        if response.status==200: return
                except OSError: time.sleep(1)
            raise RuntimeError('Qdrant is not ready')
        check('Qdrant HTTP readiness',qdrant)
    finally:
        suite.set('tests',str(len(suite))); suite.set('failures',str(failed)); suite.set('skipped','0')
        output=ROOT/'artifacts'; output.mkdir(exist_ok=True)
        ET.ElementTree(suite).write(output/'services.xml',encoding='utf-8',xml_declaration=True)
    if failed: raise SystemExit(1)
if __name__=='__main__': main()
