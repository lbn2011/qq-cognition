#!/usr/bin/env python3
"""Verify a pushed SHA using GitHub Actions only; no local installs or builds."""
from __future__ import annotations
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import sys
import time
import uuid
import zipfile

REPOSITORY = 'lbn2011/qq-cognition'
WORKFLOW = '.github/workflows/verify.yml'
SUITES = ('foundation','runtime','memory','cognition','frontend','integration','all')
REQUIRED_COUNTS = {'foundation':('cpp','python','schema','frontend','sanitizer','security'), 'runtime':('cpp','sanitizer'), 'memory':('cpp','sanitizer','services'), 'cognition':('cpp','sanitizer','experiments'), 'frontend':('frontend',), 'integration':('cpp','browser','services','sanitizer')}
ROOT = Path(__file__).resolve().parents[2]

class VerificationError(RuntimeError):
    pass

class PreflightError(VerificationError):
    pass

class MissingEvidence(VerificationError):
    pass

class GhError(PreflightError):
    pass

def validate_run(run, sha, ref, request_id=None, bootstrap=False):
    expected = {'head_sha': sha, 'head_branch': ref, 'path': WORKFLOW, 'event': 'push' if bootstrap else 'workflow_dispatch'}
    for key, value in expected.items():
        if run.get(key) != value:
            raise VerificationError('Run ' + key + ' does not match the requested evidence')
    for key in ['repository', 'head_repository']:
        if run.get(key, {}).get('full_name') != REPOSITORY:
            raise VerificationError('Run repository is not trusted')
    if request_id and not run.get('display_title', '').endswith('-' + sha + '-' + request_id):
        raise VerificationError('Run request ID does not match')
    if run.get('status') != 'completed' or run.get('conclusion') not in ['success', 'failure']:
        raise VerificationError('Run is unfinished, cancelled, skipped, or otherwise unverifiable')

def validate_report(report, sha, suite, expect='success', request_id=None, legacy_red=False):
    if type(report.get('schema_version')) is not int or report['schema_version'] != 1:
        raise VerificationError('Unsupported verification report schema')
    if report.get('repository') != REPOSITORY or report.get('workflow_path') != WORKFLOW or report.get('head_sha') != sha:
        raise VerificationError('Artifact identity does not match the run')
    if not report.get('run_id') or not report.get('run_attempt'):
        raise VerificationError('Artifact does not bind an Actions run and attempt')
    if request_id and report.get('request_id') != request_id:
        raise VerificationError('Artifact request ID does not match')
    bootstrap_push = report.get('event') == 'push' and suite == 'foundation' and legacy_red
    if report.get('requested_suite') != suite and not bootstrap_push:
        raise VerificationError('Artifact was not produced for the requested suite')
    selected = tuple(REQUIRED_COUNTS) if suite == 'all' else (suite,)
    for name in selected:
        result = report.get('suites', {}).get(name)
        if not isinstance(result, dict):
            raise VerificationError('Missing suite report: ' + name)
        count = result.get('test_count')
        failed = result.get('failed_count')
        skipped = result.get('skipped_count')
        if type(count) is not int or count <= 0:
            raise VerificationError('Missing or empty test suite: ' + name)
        if type(failed) is not int or failed < 0 or type(skipped) is not int or skipped < 0:
            raise VerificationError('Invalid test counters: ' + name)
        if skipped:
            raise VerificationError('Mandatory tests were skipped: ' + name)
        commands = result.get('commands')
        if not isinstance(commands, list) or not commands or any(not isinstance(value, dict) or type(value.get('exit_code')) is not int or not isinstance(value.get('argv'), list) or not value['argv'] for value in commands):
            raise VerificationError('Missing command and exit-code evidence: ' + name)
        if expect == 'success':
            if result.get('status') != 'passed' or failed or any(value['exit_code'] != 0 for value in commands):
                raise VerificationError('Suite did not pass: ' + name)
            categories = result.get('required_counts')
            for category in REQUIRED_COUNTS[name]:
                if not isinstance(categories, dict) or type(categories.get(category)) is not int or categories[category] <= 0:
                    raise VerificationError('Missing mandatory category ' + name + ':' + category)
        else:
            failures = result.get('failures')
            if result.get('status') != 'failed' or failed <= 0 or not isinstance(failures, list) or not any(isinstance(item, dict) and isinstance(item.get('name'), str) and item['name'].strip() and isinstance(item.get('message'), str) and item['message'].strip() for item in failures):
                raise VerificationError('No identified failing assertion; setup/compile failures are not behavioral RED')
            if result.get('failure_kind') != 'test' or not any(value['exit_code'] != 0 for value in commands):
                raise VerificationError('Failure is not an executed test assertion')
    files = report.get('files')
    if not isinstance(files, dict) or not files or any(not isinstance(name, str) or not isinstance(digest, str) or not re.fullmatch('[0-9a-f]{64}', digest) for name, digest in files.items()):
        raise VerificationError('Artifact has no valid hashed evidence-file manifest')

def extract_archive(data, destination, expected_digest):
    if len(data)>50*1024*1024: raise VerificationError('Evidence archive exceeds 50 MiB')
    if expected_digest!='sha256:'+hashlib.sha256(data).hexdigest(): raise VerificationError('Actions artifact digest mismatch')
    destination=Path(destination).resolve(); destination.mkdir(parents=True,exist_ok=True)
    try:
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            items=archive.infolist()
            if len(items)>1024 or sum(value.file_size for value in items)>100*1024*1024: raise VerificationError('Artifact expansion limit exceeded')
            seen=set()
            for entry in items:
                path=PurePosixPath(entry.filename)
                if not entry.filename or '\\' in entry.filename or path.is_absolute() or '..' in path.parts or entry.filename in seen or stat.S_ISLNK(entry.external_attr>>16): raise VerificationError('Unsafe artifact member')
                seen.add(entry.filename)
                target=destination.joinpath(*path.parts)
                if not target.resolve().is_relative_to(destination) or target.is_symlink(): raise VerificationError('Artifact path escapes its destination')
            for entry in items:
                target=destination.joinpath(*PurePosixPath(entry.filename).parts)
                if entry.is_dir(): target.mkdir(parents=True,exist_ok=True)
                else:
                    target.parent.mkdir(parents=True,exist_ok=True)
                    target.write_bytes(archive.read(entry))
    except (zipfile.BadZipFile,RuntimeError,OSError) as error:
        raise VerificationError('Cannot extract evidence archive: '+str(error)) from error

def command(argv, binary=False, allowed_failure=False):
    result=subprocess.run(argv,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=not binary)
    if result.returncode and not allowed_failure:
        message=result.stderr.decode(errors='replace') if binary else result.stderr
        raise PreflightError('Command failed: '+argv[0]+' '+message.strip()[:800])
    return result

def gh(path, method='GET', body=None, allowed_missing=False, binary=False):
    argv=['gh','api','--method',method,path]
    if body is not None: argv+=['--input','-']
    payload=json.dumps(body).encode() if body is not None else None
    result=subprocess.run(argv,cwd=ROOT,input=payload,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if result.returncode:
        error=result.stderr.decode(errors='replace')
        if allowed_missing and '(HTTP 404)' in error: return None
        raise GhError('GitHub API failed: '+error.strip()[:800])
    return result.stdout if binary else json.loads(result.stdout) if result.stdout else None

def parse_json_file(path):
    def unique(pairs):
        value={}
        for key,item in pairs:
            if key in value: raise VerificationError('Duplicate key in verification JSON')
            value[key]=item
        return value
    return json.loads(path.read_text(),object_pairs_hook=unique)

def preflight(args):
    if not re.fullmatch('[0-9a-f]{40}',args.sha): raise PreflightError('SHA must be 40 lowercase hexadecimal characters')
    if not re.fullmatch('[A-Za-z0-9][A-Za-z0-9._/-]{0,191}',args.ref) or '..' in args.ref or '//' in args.ref: raise PreflightError('Invalid branch name')
    if command(['git','status','--porcelain','--untracked-files=no']).stdout.strip(): raise PreflightError('Tracked worktree must be clean')
    origin=command(['git','remote','get-url','origin']).stdout.strip().removesuffix('.git').rstrip('/')
    if origin not in ['https://github.com/'+REPOSITORY,'git@github.com:'+REPOSITORY]: raise PreflightError('Origin does not match the configured repository')
    remote=command(['git','ls-remote','--exit-code','origin','refs/heads/'+args.ref]).stdout.split()
    if not remote: raise PreflightError('Requested remote branch does not exist')
    head=command(['git','rev-parse','HEAD']).stdout.strip()
    if args.bootstrap_run:
        command(['git','fetch','--no-tags','origin','refs/heads/'+args.ref])
        ancestry=command(['git','merge-base','--is-ancestor',args.sha,'FETCH_HEAD'],allowed_failure=True)
        if ancestry.returncode: raise PreflightError('Historical SHA is not in the named remote branch history')
    elif head!=args.sha or remote[0]!=args.sha:
        raise PreflightError('Local HEAD, requested SHA and remote branch tip must match')

def wait_for_run(args, request_id, bootstrap, deadline):
    while time.monotonic()<deadline:
        if args.bootstrap_run:
            run=gh('repos/'+REPOSITORY+'/actions/runs/'+str(args.bootstrap_run))
        else:
            path='repos/'+REPOSITORY+'/actions/workflows/verify.yml/runs?branch='+args.ref+'&head_sha='+args.sha+'&event='+('push' if bootstrap else 'workflow_dispatch')+'&per_page=100'
            values=gh(path)['workflow_runs']
            if request_id: values=[value for value in values if value.get('display_title','').endswith('-'+args.sha+'-'+request_id)]
            values=[value for value in values if value.get('head_sha')==args.sha and value.get('path')==WORKFLOW]
            if len(values)>1 and not request_id: raise VerificationError('Ambiguous push evidence; specify --bootstrap-run')
            run=values[0] if values else None
        if run and run.get('status')=='completed': return run
        time.sleep(min(5,max(0,deadline-time.monotonic())))
    raise MissingEvidence('Timed out waiting for the exact run')

def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--suite',choices=SUITES,default='all')
    parser.add_argument('--ref')
    parser.add_argument('--sha')
    parser.add_argument('--expect',choices=['success','failure'],default='success')
    parser.add_argument('--timeout-seconds',type=int,default=1800)
    parser.add_argument('--bootstrap-run',type=int)
    parser.add_argument('--download-dir',type=Path)
    args=parser.parse_args(argv)
    try:
        if args.bootstrap_run and not args.sha: raise PreflightError('Historical evidence requires explicit --sha')
        if not 1<=args.timeout_seconds<=7200: raise PreflightError('Timeout must be 1..7200 seconds')
        args.sha=args.sha or command(['git','rev-parse','HEAD']).stdout.strip()
        args.ref=args.ref or command(['git','branch','--show-current']).stdout.strip()
        preflight(args)
        request_id=None; bootstrap=bool(args.bootstrap_run)
        if not bootstrap:
            repository=gh('repos/'+REPOSITORY)
            registered=gh('repos/'+REPOSITORY+'/contents/'+WORKFLOW+'?ref='+repository['default_branch'],allowed_missing=True)
            workflow=gh('repos/'+REPOSITORY+'/actions/workflows/verify.yml')
            if workflow.get('state')!='active' or workflow.get('path')!=WORKFLOW: raise PreflightError('Verification workflow is disabled or has the wrong path')
            bootstrap=registered is None
            if not bootstrap:
                request_id=uuid.uuid4().hex
                gh('repos/'+REPOSITORY+'/actions/workflows/verify.yml/dispatches',method='POST',body={'ref':args.ref,'inputs':{'suite':args.suite,'expected_sha':args.sha,'request_id':request_id}})
        run=wait_for_run(args,request_id,bootstrap,time.monotonic()+args.timeout_seconds)
        validate_run(run,args.sha,args.ref,request_id,bootstrap)
        jobs=gh('repos/'+REPOSITORY+'/actions/runs/'+str(run['id'])+'/attempts/'+str(run['run_attempt'])+'/jobs?per_page=100')['jobs']
        if not jobs or any(job.get('status')!='completed' or job.get('conclusion') in ['skipped','cancelled','neutral'] for job in jobs): raise VerificationError('Mandatory job is unfinished or skipped')
        if args.expect=='success' and (run['conclusion']!='success' or any(job.get('conclusion')!='success' for job in jobs)): raise VerificationError('Run or required job failed')
        artifacts=gh('repos/'+REPOSITORY+'/actions/runs/'+str(run['id'])+'/artifacts?per_page=100')['artifacts']
        expected_name='verify-'+args.sha+'-'+str(run['run_attempt'])
        selected=[value for value in artifacts if value['name']==expected_name and not value.get('expired')]
        if len(selected)!=1 or not selected[0].get('digest'): raise MissingEvidence('Missing exact-attempt artifact or digest')
        artifact=selected[0]
        data=gh('repos/'+REPOSITORY+'/actions/artifacts/'+str(artifact['id'])+'/zip',binary=True)
        target=args.download_dir or ROOT/'.ci-evidence'/str(run['id'])/str(run['run_attempt'])
        extract_archive(data,target,artifact['digest'])
        report_path=target/'verification.json'
        if not report_path.exists(): raise MissingEvidence('Artifact lacks verification.json')
        report=parse_json_file(report_path)
        for key in ['run_id','run_attempt']:
            if str(report.get(key))!=str(run['id' if key=='run_id' else key]): raise VerificationError('Report '+key+' does not match the Actions API')
        if report.get('event')!=run['event'] or report.get('ref')!=args.ref: raise VerificationError('Report event/ref differs from the selected run')
        for relative,digest in report.get('files',{}).items():
            path=(target/relative).resolve()
            if not path.is_relative_to(target.resolve()) or not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest()!=digest: raise VerificationError('Evidence file hash mismatch: '+relative)
        validate_report(report,args.sha,args.suite,args.expect,request_id,legacy_red=bool(args.bootstrap_run))
        if args.expect=='failure' and run['conclusion']!='failure': raise VerificationError('Expected RED run did not fail')
        receipt={'run_url':run['html_url'],'head_sha':args.sha,'suite':args.suite,'mode':'push_bootstrap' if bootstrap else 'workflow_dispatch','actual_conclusion':run['conclusion'],'expected':args.expect,'expectation_satisfied':True,'artifact_id':artifact['id'],'artifact_digest':artifact['digest'],'suites':report['suites']}
        print(json.dumps(receipt,indent=2))
        return 0
    except MissingEvidence as error:
        print(str(error),file=sys.stderr); return 3
    except PreflightError as error:
        print(str(error),file=sys.stderr); return 2
    except (VerificationError,KeyError,ValueError,OSError) as error:
        print(str(error),file=sys.stderr); return 1

if __name__=='__main__': raise SystemExit(main())
