"""Operator-side single-build handoff. Use the public certificate from the
authenticated Codemagic log. No sender key or input URL belongs in Git."""
import base64
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import time
from urllib.parse import urlsplit

from mother_run import RUN, SOURCE
from release_pair import CERT, run


def seal(directory, recipient, links, key, signer=CERT, openssl='openssl'):
    if set(links) != {'cook', 'shipping'}:
        raise ValueError('Both private archive links are required')
    for link in links.values():
        parts = urlsplit(link)
        if parts.scheme != 'https' or not parts.hostname or parts.username or parts.password:
            raise ValueError('Invalid link')
    if not 200 <= len(recipient) <= 2048:
        raise ValueError('Invalid public recipient')
    receiver = directory/'receiver.crt'
    receiver.write_bytes(run(openssl, 'x509','-inform','DER',data=recipient))
    subject = run(openssl, 'x509','-in',receiver,'-noout','-subject','-nameopt','RFC2253')
    if subject.strip() != b'subject=CN=Spore Run assembly':
        raise ValueError('Incorrect recipient')
    run(openssl, 'x509','-checkend','720','-noout','-in',receiver)
    payload = dict(links, recipient=sha256(recipient).hexdigest(), expires=int(time.time())+720,
                   run=RUN, source=SOURCE, archive_key=key.read_text())
    ciphertext = run(openssl, 'cms','-encrypt','-binary','-aes-256-cbc','-outform','DER',
                     receiver, data=json.dumps(payload).encode())
    signed = run(openssl, 'cms','-sign','-binary','-nodetach','-md','sha256','-nosmimecap',
                 '-outform','DER','-signer',signer,'-inkey',key,data=ciphertext)
    if len(signed)>24576:
        raise ValueError('Handoff too large')
    return dict(address=payload['recipient'], expires=payload['expires'],
                sealed=base64.b64encode(signed).decode())


def main():
    body=json.load(sys.stdin)
    key = Path(sys.argv[1])
    if key.stat().st_mode & 0o077:
        raise ValueError('Sender key file must be private')
    with TemporaryDirectory() as tmp:
        packet=seal(Path(tmp), base64.b64decode(body['public'],validate=True),body['links'],key)
    print(json.dumps(packet))


if __name__ == '__main__':
    try:
        main()
    except (ValueError,KeyError,OSError,subprocess.CalledProcessError):
        sys.exit('Unable to seal delivery. Check the verified Mac certificate and input files.')
