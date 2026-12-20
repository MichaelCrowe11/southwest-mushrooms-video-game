"""Round-trip native Mac tar and OpenSSL CMS with disposable test inputs."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
from zipfile import ZipFile
import os
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ci import restore_release as release


def run_test(work):
    source = work / 'source'
    target = work / 'output'
    source.mkdir()
    target.mkdir()
    key = work / 'temporary.key'
    cert = work / 'temporary.crt'
    prefix = subprocess.check_output(['brew', '--prefix', 'openssl@3'], text=True).strip()
    openssl = str(Path(prefix) / 'bin/openssl')
    subprocess.run([openssl, 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-days', '1',
                    '-keyout', str(key), '-out', str(cert), '-subj', '/CN=Disposable CI fixture'],
                   stderr=subprocess.PIPE, check=True)
    for product, directory in release.PRODUCTS.items():
        files = source / directory
        files.mkdir(parents=True)
        for i, length in enumerate([1, 10241, 131070, 1048571]):
            (files / f'test {i}').write_bytes(os.urandom(length))
        (files / 'test 1').chmod(0o755)
        sealed = work / (product + '.cms')
        with subprocess.Popen(['tar', '-czf', '-', directory], cwd=source, stdout=subprocess.PIPE) as tar:
            subprocess.run([openssl, 'cms', '-encrypt', '-binary', '-aes-256-cbc', '-stream',
                            '-outform', 'DER', '-out', str(sealed), str(cert)], stdin=tar.stdout, check=True)
            assert tar.wait() == 0
        fixture = work / (product + '.zip')
        with ZipFile(fixture, 'w') as z:
            z.writestr('commit.txt', release.COMMITS[product] + '\n')
            z.write(sealed, sealed.name)
        link = 'https://fixture.invalid/' + fixture.name
        def local_fixture(url, timeout):
            assert url == link
            stream = fixture.open('rb')
            stream.url = url
            return stream
        env = {product.upper() + '_ZIP_URL': link,
               product.upper() + '_CMS_SHA256': sha256(sealed.read_bytes()).hexdigest()}
        with patch.object(release, 'SHIPPING_DIGEST', env[product.upper() + '_CMS_SHA256']), patch.object(release, 'ROOT', target), patch.object(release.urllib.request, 'urlopen', local_fixture), patch.dict(os.environ, env):
            with TemporaryDirectory(dir=work) as tmp:
                release.restore(product, Path(tmp), key)
            for item in files.iterdir():
                restored = target / directory / item.name
                assert item.read_bytes() == restored.read_bytes()
                assert (item.stat().st_mode & 0o111) == (restored.stat().st_mode & 0o111)
            with TemporaryDirectory(dir=work) as tmp:
                release.SHIPPING_DIGEST = '0' * 64
                os.environ[product.upper() + '_CMS_SHA256'] = '0' * 64
                try:
                    release.restore(product, Path(tmp), key)
                except ValueError as error:
                    assert 'digest' in str(error)
                else:
                    raise AssertionError('Mismatched archive digest accepted')


if __name__ == '__main__':
    with TemporaryDirectory() as base:
        run_test(Path(base))
    print('Mac tar and CMS transfer passed for both outputs. Mismatched digests were rejected.')
