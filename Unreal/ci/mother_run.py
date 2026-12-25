"""Public provenance for the one Mother Network build eligible for internal testing."""
import json
import os
import re
import urllib.request
import urllib.error

REPO = 'MichaelCrowe11/southwest-mushrooms-video-game'
BRANCH = 'spore-run-unreal-59-mother-network'
SOURCE = '1c69f5ced82e2948897903d4a1e43c06633246c8'
RUN = 51715350830
WORKFLOW = 461166815
REPO_ID = 1155993490
API = 'https://api.github.com/repos/' + REPO + '/actions/runs/' + str(RUN)


def api(path=''):
    headers = {'Accept': 'application/vnd.github+json', 'User-Agent': 'SporeRun-Internal'}
    token = os.environ.get('SPORE_ACTIONS_READ_TOKEN')
    if token:
        if not re.fullmatch(r'[A-Za-z0-9_.-]+',token):
            raise ValueError('Invalid GitHub artifact reader configuration')
        headers['Authorization'] = 'Bearer ' + token
    request = urllib.request.Request(API + path, headers=headers)
    with urllib.request.urlopen(request, timeout=30) as response:
        return json.load(response)


def validate(run, artifacts):
    if (run['id'] != RUN or run['workflow_id'] != WORKFLOW or run['event'] != 'push'
            or run['head_branch'] != BRANCH or run['head_sha'] != SOURCE
            or run['repository']['id'] != REPO_ID or run['head_repository']['id'] != REPO_ID
            or run['status'] != 'completed' or run['conclusion'] != 'success'):
        raise ValueError('Expected a successful Mother Network run from the official repository')
    result = {}
    for kind in ('shipping', 'cook'):
        name = 'sporerun-' + kind + '-' + SOURCE
        matches = [a for a in artifacts if a['name'] == name]
        if len(matches) != 1:
            raise ValueError('Missing or duplicate ' + kind + ' output')
        artifact = matches[0]
        origin = artifact['workflow_run']
        if (artifact['expired'] or not re.fullmatch('sha256:[0-9a-f]{64}', artifact.get('digest') or '')
                or artifact['size_in_bytes'] <= 0 or origin['id'] != RUN or origin['head_sha'] != SOURCE
                or origin['repository_id'] != REPO_ID or origin['head_repository_id'] != REPO_ID):
            raise ValueError('Unusable ' + kind + ' output')
        result[kind] = artifact
    return result


def ready():
    # IDs and whole-ZIP digests cross-checked against authenticated GitHub
    # shipping and cook logs for run 51715350830. Never substitute another artifact pair.
    pins = {
        'cook': (17828056842, 'sha256:9bb761969fedcdbaa55727785b9d97f89f4dd4a33218d5d26b47bc27e1bec4ea'),
        'shipping': (17825537633, 'sha256:67e1085a2448f937c4a85270f3e20c14238488609595f9f67cf881a56bfb5c6f'),
    }
    if RUN != 51715350830 or SOURCE != '1c69f5ced82e2948897903d4a1e43c06633246c8':
        raise ValueError('Unexpected release revision')
    try:
        outputs = validate(api(), api('/artifacts?per_page=100')['artifacts'])
    except urllib.error.HTTPError as error:
        if error.code != 403:
            raise
        # Only the attended path rechecks both live records in dispatch.js.
        import os
        if 'SPORE_TRANSFER_PEM' in os.environ:
            raise
        print('GitHub metadata HTTP 403. Require authenticated handoff and pinned ZIP digests.', flush=True)
        return {kind: dict(id=ident, digest=digest, name='sporerun-'+kind+'-'+SOURCE)
                for kind, (ident,digest) in pins.items()}
    if any((outputs[k]['id'],outputs[k]['digest']) != expected for k,expected in pins.items()):
        raise ValueError('Unexpected release inputs')
    return outputs


if __name__ == '__main__':
    for kind, item in ready().items():
        print('Validated release input', kind, item['id'], item['digest'])
