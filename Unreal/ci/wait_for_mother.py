"""A bounded, read-only wait for the build already running on the game commit."""
import json
import subprocess
import time
from mother_run import REPO, RUN, SOURCE, BRANCH, validate


def get(path=''):
    data = subprocess.check_output(['gh','api',f'repos/{REPO}/actions/runs/{RUN}'+path])
    return json.loads(data)


def main():
    start = time.monotonic()
    failures = 0
    previous = None
    while time.monotonic()-start < 350*60:
        try:
            run = get()
            if run['head_sha'] != SOURCE or run['head_branch'] != BRANCH or run['id'] != RUN:
                raise ValueError('Unexpected run target')
            status = (run['status'], run['conclusion'])
            if previous != status:
                print('Unreal run', RUN, status, flush=True)
                previous = status
            if run['status'] == 'completed':
                if run['conclusion'] != 'success':
                    raise ValueError('Unreal job did not succeed. No signing request.')
                items = get('/artifacts?per_page=100')['artifacts']
                for kind, artifact in validate(run, items).items():
                    print('Verified metadata', kind, artifact['id'], artifact['digest'])
                return
            failures = 0
        except (subprocess.CalledProcessError, json.JSONDecodeError):
            failures += 1
            if failures >= 5:
                raise
        time.sleep(60)
    raise TimeoutError('Unreal still pending. No signing request made.')


if __name__ == '__main__':
    main()
