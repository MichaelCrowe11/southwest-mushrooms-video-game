"""Receive a short-lived, signed release envelope for one private Mac build."""
import base64
import hashlib
import json
from pathlib import Path
import subprocess
import time


RELAY = 'https://spore-run-mother-50751148797.yellow-block-3adc.workers.dev/'
CERT = Path(__file__).with_name('transfer.crt')


def run(*args, data=None):
    return subprocess.run(args, input=data, check=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE).stdout


def recipient(directory, ssl):
    private = directory/'receiver.key'
    der = run(ssl, 'req', '-x509', '-nodes', '-newkey', 'ec', '-pkeyopt', 'ec_paramgen_curve:prime256v1', '-days', '1',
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
    if body.get('run') != 51240133002 or body.get('source') != '1af76b4fcede5b259071da2326ca8576882e78c7':
        raise ValueError('Wrong build in transfer')
    return body


def receive(directory):
    ssl = Path(run('brew', '--prefix', 'openssl@3').decode().strip())/'bin/openssl'
    import os
    if os.getenv('GITHUB_ACTIONS')=='true' and os.getenv('GITHUB_WORKFLOW')=='Controls unsigned archive':
        session=Path(os.environ['RUNNER_TEMP'])/'assembly'
        private=session/'receiver.key'
        der=(session/'public.der').read_bytes()
    else:
        private, der = recipient(directory, ssl)
    url = RELAY + hashlib.sha256(der).hexdigest()
    if private.parent==directory: print('Public assembly certificate: ' + base64.b64encode(der).decode(), flush=True)
    for attempt in range(144):
        response = subprocess.run(['/usr/bin/curl','-q','-sS','--max-time','10','--proto','=https',
                                   '--max-filesize','24576','-w','%{http_code}',url],capture_output=True)
        status = response.stdout[-3:]
        if response.returncode or status != b'200':
            if attempt % 6 == 0:
                print('Waiting for handoff. curl', response.returncode, 'HTTP',status.decode(errors='ignore'),flush=True)
            time.sleep(5)
            continue
        msg = response.stdout[:-3]
        if not msg or len(msg)>24576:
            raise ValueError('Invalid transfer length')
        result = open_envelope(ssl, private, der, msg)
        private.unlink()
        print('Received authenticated, single-build release inputs', flush=True)
        return result
    raise TimeoutError('Release handoff expired')
