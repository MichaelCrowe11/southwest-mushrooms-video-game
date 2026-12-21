"""Use disposable keys. Neither the real release inputs nor Apple are accessed."""
from pathlib import Path
import base64
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'ci'))
import release_pair as receiver
from seal_mother import seal

with TemporaryDirectory() as tmp:
    d=Path(tmp)
    sender=d/'sender.pem'
    cert=d/'sender.crt'
    receiver.run('openssl','req','-x509','-nodes','-newkey','rsa:2048','-days','1',
                 '-subj','/CN=Test sender','-keyout',sender,'-out',cert)
    key,der=receiver.recipient(d,'openssl')
    links=dict(shipping='https://fixture.invalid/a',cook='https://fixture.invalid/b')
    packet=seal(d,der,links,sender,cert)
    payload=base64.b64decode(packet['sealed'])
    with patch.object(receiver,'CERT',cert):
        result=receiver.open_envelope('openssl',key,der,payload)
        assert result['shipping']==links['shipping'] and result['cook']==links['cook']
        assert result['archive_key']==sender.read_text()
        for wrong,clock in [(der+b'0',packet['expires']-30),(der,packet['expires']+1)]:
            with patch.object(receiver.time,'time',return_value=clock):
                try:
                    receiver.open_envelope('openssl',key,wrong,payload)
                except ValueError:
                    continue
                raise AssertionError('Recipient or expiration check failed')
print('Matching recipient passed. Rejected wrong recipient and expired delivery.')
