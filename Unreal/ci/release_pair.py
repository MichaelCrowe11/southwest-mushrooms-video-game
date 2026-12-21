"""Receive a short-lived, signed release envelope for one private Mac build."""
import base64
import hashlib
import json
from pathlib import Path
import subprocess
import time
import urllib.error
import urllib.request

RELAY = 'https://spore-run-handoff-59.yellow-block-3adc.workers.dev/'
CERT = Path(__file__).with_name('transfer.crt')


def run(*args, data=None):
    return subprocess.run(args, input=data, check=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE).stdout


def recipient(directory, ssl):
    private = directory/'receiver.key'
    der = run(ssl, 'req', '-x509', '-nodes', '-newkey', 'rsa:2048', '-days', '1',
              '-subj', '/CN=Spore Run assembly', '-keyout', private, '-outform', 'DER')
    private.chmod(0o600)
    return private, der


def open_envelope(ssl, private, der, message):
    sealed = run(ssl, 'cms', '-verify', '-verify_retcode', '-binary', '-inform', 'DER',
                 '-nointern', '-certfile', CERT, '-noverify', data=message)
    body = json.loads(run(ssl, 'cms', '-decrypt', '-binary', '-inform', 'DER',
                          '-inkey', private, data=sealed))
    if body['recipient'] != hashlib.sha256(der).hexdigest() or not time.time() < body['expires'] <= time.time()+900:
        raise ValueError('Expired or mismatched release transfer')
    return body


def receive(directory):
    ssl = Path(run('brew', '--prefix', 'openssl@3').decode().strip())/'bin/openssl'
    private, der = recipient(directory, ssl)
    url = RELAY + hashlib.sha256(der).hexdigest()
    print('Public assembly certificate: ' + base64.b64encode(der).decode(), flush=True)
    for _ in range(100):
        try:
            with urllib.request.urlopen(url, timeout=8) as r:
                if r.url != url:
                    raise ValueError('Unexpected redirect')
                msg = r.read(24577)
        except (urllib.error.URLError, TimeoutError):
            time.sleep(5)
            continue
        if not msg or len(msg)>24576:
            raise ValueError('Invalid transfer length')
        result = open_envelope(ssl, private, der, msg)
        private.unlink()
        print('Received authenticated, single-build release inputs', flush=True)
        return result
    raise TimeoutError('Release handoff expired')
