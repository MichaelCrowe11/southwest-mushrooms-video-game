"""Public provenance for the one Mother Network build eligible for internal testing."""
import json
import re
import urllib.request

REPO = 'MichaelCrowe11/southwest-mushrooms-video-game'
BRANCH = 'spore-run-unreal-59-mother-network'
SOURCE = '1aaa6526ce967f5627903132f3757245e16c803d'
RUN = 50751148797
WORKFLOW = 461166815
REPO_ID = 1155993490
API = 'https://api.github.com/repos/' + REPO + '/actions/runs/' + str(RUN)


def api(path=''):
    request = urllib.request.Request(API + path, headers={'Accept': 'application/vnd.github+json',
                                                          'User-Agent': 'SporeRun-Internal'})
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
    return validate(api(), api('/artifacts?per_page=100')['artifacts'])


if __name__ == '__main__':
    for kind, item in ready().items():
        print('Validated release input', kind, item['id'], item['digest'])
