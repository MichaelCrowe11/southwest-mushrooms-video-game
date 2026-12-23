"""Prepare the new Build 15 pair in a clean release checkout. No signing or push."""
import argparse
import datetime as dt
import json
from pathlib import Path
import re
import subprocess
import time

import mother_run as old

GAME = 'fde050654b179239c7ff545cbb6fc875073213f3'
ROOT = Path(__file__).resolve().parents[2]


def replacement(run, artifacts, revision, expected_run, now):
    if (expected_run <= old.RUN or run['id'] != expected_run or run['run_attempt'] != 1
            or revision == old.SOURCE or not re.fullmatch('[a-f0-9]{40}',revision)):
        raise ValueError('Expected a fresh first attempt')
    if run['head_sha'] != revision or run['workflow_id'] != old.WORKFLOW or run['event'] != 'push':
        raise ValueError('Unexpected workflow or revision')
    if (run['repository']['id'] != old.REPO_ID or run['head_repository']['id'] != old.REPO_ID
            or run['head_branch'] != old.BRANCH or run['status'] != 'completed' or run['conclusion'] != 'success'):
        raise ValueError('Check repository, branch and result')
    changes = {str(old.RUN):str(expected_run), old.SOURCE:revision}
    deadline = float('inf')
    if len(artifacts)!=2 or len({item['id'] for item in artifacts})!=2:
        raise ValueError('Expected exactly two products')
    for kind in ('shipping','cook'):
        item, = [a for a in artifacts if a['name']==f'sporerun-{kind}-{revision}']
        origin = item['workflow_run']
        if (origin['id'] != expected_run or origin['head_sha'] != revision or origin['head_branch'] != old.BRANCH
                or origin['repository_id'] != old.REPO_ID or origin['head_repository_id'] != old.REPO_ID
                or item['expired'] or item['size_in_bytes'] <= 0 or type(item['id']) is not int or item['id']<=0
                or not re.fullmatch('sha256:[0-9a-f]{64}',item['digest'])):
            raise ValueError('Invalid '+kind)
        expires = dt.datetime.fromisoformat(item['expires_at'].replace('Z','+00:00'))
        if not expires.tzinfo or expires.timestamp() <= now+7200:
            raise ValueError('Insufficient time to package')
        deadline = min(deadline,int(expires.timestamp())-3600)
        source = (ROOT/'Unreal/ci/mother_run.py').read_text()
        match = re.search(r"'"+kind+r"': \(([0-9]+), '(sha256:[0-9a-f]{64})'\)",source)
        if not match or item['id']==int(match[1]) or item['digest']==match[2]:
            raise ValueError('Refusing stale input')
        changes.update({match[1]:str(item['id']),match[2]:item['digest']})
    changes['1798605012'] = str(deadline)
    return changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run',type=int)
    parser.add_argument('revision')
    parser.add_argument('--apply',action='store_true')
    args = parser.parse_args()
    def cmd(*argv):
        return subprocess.check_output(argv,cwd=ROOT,text=True).strip()
    def api(path):
        return json.loads(cmd('gh','api',f'repos/{old.REPO}/actions/runs/{args.run}'+path))
    if cmd('git','branch','--show-current') != old.BRANCH or cmd('git','rev-parse','HEAD') != args.revision:
        raise SystemExit('Use the verified Mother Network branch at the new release revision')
    if cmd('git','status','--porcelain','--untracked-files=no'):
        raise SystemExit('Tracked changes present')
    cmd('git','diff','--exit-code',GAME,'HEAD','--','Unreal/Source','Unreal/Content','Unreal/Build','Unreal/Config','Unreal/SporeRun.uproject')
    cert='Unreal/ci/transfer.crt'
    if cmd('git','rev-parse','HEAD:'+cert)==cmd('git','rev-parse',old.SOURCE+':'+cert):
        raise SystemExit('Transfer certificate must be renewed before rebuilding')
    cmd('openssl','x509','-in',cert,'-noout','-checkend','43200')
    changes = replacement(api(''),api('/artifacts?per_page=100')['artifacts'],args.revision,args.run,time.time())
    targets = ['Unreal/ci/mother_run.py','Unreal/ci/release_pair.py','Unreal/Tests/MotherRelease.py',
               '.github/workflows/controls-archive.yml','.github/workflows/mother-network.yml']
    transform = re.compile('|'.join(map(re.escape,changes)))
    updates = {}
    for name in targets:
        path = ROOT/name
        src = path.read_text()
        updated = transform.sub(lambda m:changes[m[0]],src)
        if updated==src or transform.search(updated):
            raise ValueError('Review template '+name)
        updates[path] = updated
    for path,data in updates.items():
        if args.apply:
            path.write_text(data)
        print('Updated' if args.apply else 'Would update',path.relative_to(ROOT))


if __name__=='__main__':
    main()
