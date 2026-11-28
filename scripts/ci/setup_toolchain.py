#!/usr/bin/env python3
"""Install verified tools only on an ephemeral GitHub-hosted runner."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
import urllib.request
import zipfile

ROOT=Path(__file__).resolve().parents[2]

def run(args,cwd=None):
    print('+ '+' '.join(map(str,args)),flush=True)
    subprocess.run(list(map(str,args)),cwd=cwd,check=True,timeout=1200)

def install_archive(name,item,root):
    archive=root/(name+('.zip' if item['url'].endswith('.zip') else '.tar.xz' if item['url'].endswith('.xz') else '.tar.gz'))
    with urllib.request.urlopen(item['url'],timeout=120) as response, archive.open('wb') as output: shutil.copyfileobj(response,output)
    if hashlib.sha256(archive.read_bytes()).hexdigest()!=item['sha256']: raise RuntimeError('Tool archive checksum mismatch: '+name)
    directory=root/name; directory.mkdir(exist_ok=True)
    if archive.suffix=='.zip':
        with zipfile.ZipFile(archive) as package:
            if any(Path(p.filename).is_absolute() or '..' in Path(p.filename).parts for p in package.infolist()): raise RuntimeError('Unsafe archive')
            package.extractall(directory)
        (directory/'ninja').chmod(0o755)
    else:
        with tarfile.open(archive) as package: package.extractall(directory,filter='data')
    return directory

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('--suite',required=True); args=parser.parse_args()
    if os.environ.get('GITHUB_ACTIONS')!='true' or os.environ.get('RUNNER_ENVIRONMENT')!='github-hosted': raise RuntimeError('Tool installation is restricted to GitHub-hosted runners')
    tools=json.loads((ROOT/'infra/ci/toolchains.lock.json').read_text())
    # Hosted lock generator uses top-level tools; retain its bytes as authority.
    items=tools.get('tools',tools)
    root=Path(os.environ['RUNNER_TEMP'])/'qq-toolchain'; root.mkdir(exist_ok=True)
    paths=[]
    for name in ('cmake','ninja','llvm'):
        directory=install_archive(name,items[name],root)
        executable='clang++' if name=='llvm' else name
        matches=list(directory.glob('**/'+executable))
        candidates=[p for p in matches if p.is_file() and (p.parent.name=='bin' or name=='ninja')]
        if len(candidates)!=1: raise RuntimeError('Ambiguous tool executable: '+name)
        paths.append(str(candidates[0].parent))
    os.environ['PATH']=os.pathsep.join(paths+[os.environ['PATH']])
    with open(os.environ['GITHUB_PATH'],'a') as stream: stream.write('\n'.join(paths)+'\n')
    clang=next(path for path in paths if (Path(path)/'clang++').exists())
    with open(os.environ['GITHUB_ENV'],'a') as stream: stream.write('CC='+clang+'/clang\nCXX='+clang+'/clang++\n')
    os.environ.update(CC=clang+'/clang',CXX=clang+'/clang++')
    for command in (['cmake','--version'],['ninja','--version'],[clang+'/clang++','--version']): run(command)
    if args.suite not in ('runtime','memory','integration'): return
    prefix=root/'prefix'; prefix.mkdir(exist_ok=True)
    ssl=install_archive('openssl',items['openssl'],root)
    source=next(p for p in ssl.iterdir() if p.is_dir())
    run(['./Configure','--prefix='+str(prefix),'--libdir=lib','no-tests','no-shared'],source)
    run(['make','-j2'],source); run(['make','install_sw'],source)
    envlines=['CMAKE_PREFIX_PATH='+str(prefix),'OPENSSL_ROOT_DIR='+str(prefix)]
    if args.suite in ('memory','integration'):
        for name,repo in (('mongo_c','https://github.com/mongodb/mongo-c-driver.git'),('mongo_cxx','https://github.com/mongodb/mongo-cxx-driver.git')):
            item=items[name]; source=root/name
            run(['git','clone','--filter=blob:none','--no-checkout',repo,str(source)])
            run(['git','checkout','--detach',item['commit']],source)
            build=root/(name+'-build')
            options=['-DBUILD_TESTING=OFF','-DENABLE_TESTS=OFF','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_INSTALL_PREFIX='+str(prefix),'-DCMAKE_PREFIX_PATH='+str(prefix),'-DOPENSSL_ROOT_DIR='+str(prefix)]
            if name=='mongo_c': options+=['-DENABLE_AUTOMATIC_INIT_AND_CLEANUP=OFF','-DENABLE_SASL=OFF','-DENABLE_SSL=OPENSSL']
            run(['cmake','-S',str(source),'-B',str(build),'-G','Ninja',*options]); run(['cmake','--build',str(build),'--parallel','2']); run(['cmake','--install',str(build)])
        envlines.append('LD_LIBRARY_PATH='+str(prefix/'lib'))
    with open(os.environ['GITHUB_ENV'],'a') as stream: stream.write('\n'.join(envlines)+'\n')
if __name__=='__main__': main()
