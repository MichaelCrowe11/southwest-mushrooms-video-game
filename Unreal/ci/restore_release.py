"""Restore authenticated build outputs on a fresh Mac without exposing private links."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
from tempfile import TemporaryDirectory
import urllib.request
from urllib.parse import urlsplit
import zipfile

ROOT = Path(__file__).resolve().parents[2]
COMMITS = {'shipping': '8e71a0781b2f2f20d06db2294cddb0ade4ff9e7b',
           'cook': 'aa3732e88978603d22cb8c162038e92ed05a8895'}
SHIPPING_DIGEST = 'c5c93f1763068a660c188c0c0f4743d9242ad4de9513bb5d4af5055309f40034'
PRODUCTS = {'shipping': 'Unreal/Binaries/IOS', 'cook': 'Unreal/Saved/Cooked/IOS'}


def unpack(stream, product, root):
    prefix = Path(PRODUCTS[product])
    target = root/prefix
    if target.exists():
        raise ValueError('Use a clean workspace for the restore')
    count=0
    with tarfile.open(fileobj=stream,mode='r|gz') as archive:
        for member in archive:
            p=Path(member.name)
            if not p.is_relative_to(prefix) or '..' in p.parts or not (member.isdir() or member.isfile()):
                raise ValueError('Archive contains an unexpected path or file type')
            if member.isfile():
                out = root/p
                out.parent.mkdir(parents=True,exist_ok=True)
                with out.open('xb') as f:
                    shutil.copyfileobj(archive.extractfile(member),f)
                out.chmod(0o755 if member.mode & 0o111 else 0o644)
                count+=1
    if not count:
        raise ValueError('Empty transfer')
    return count


def restore(product, directory, key):
    link = os.environ[product.upper()+'_ZIP_URL']
    expected = SHIPPING_DIGEST if product == 'shipping' else os.environ['COOK_CMS_SHA256']
    if urlsplit(link).scheme != 'https':
        raise ValueError('HTTPS is required')
    path = directory/(product+'.cms')
    bundle = directory/(product+'.zip')
    if urlsplit(link).hostname == 'fixture.invalid':
        with urllib.request.urlopen(link,timeout=180) as src, bundle.open('xb') as out:
            shutil.copyfileobj(src,out)
    else:
        if any(c in link for c in ('"', '\\', '\r', '\n')):
            raise ValueError('Unsafe download URL')
        response = subprocess.run(['/usr/bin/curl','-q','--config','-','--proto','=https','--proto-redir','=https',
                                   '-sSfL','--max-time','180','--retry','1','-w','%{http_code}','-o',str(bundle)],
                                  input=('url = "'+link+'"\n').encode(),capture_output=True)
        if response.returncode:
            sys.exit('Download failed. curl '+str(response.returncode)+' HTTP '+response.stdout[-3:].decode())
    with zipfile.ZipFile(bundle) as z:
        if z.read('commit.txt').decode().strip()!=COMMITS[product]:
            raise ValueError('Unexpected source commit')
        with z.open(path.name) as src,path.open('xb') as out:
            shutil.copyfileobj(src,out)
    with path.open('rb') as f:
        digest = hashlib.sha256()
        for block in iter(lambda: f.read(1048576), b''):
            digest.update(block)
        if digest.hexdigest()!=expected:
            raise ValueError('Incorrect encrypted file digest')
    prefix=subprocess.check_output(['brew','--prefix','openssl@3'],text=True).strip()
    with subprocess.Popen([str(Path(prefix)/'bin/openssl'),'cms','-decrypt','-binary',
                           '-inform','DER','-in',str(path),'-inkey',str(key)],stdout=subprocess.PIPE) as proc:
        count=unpack(proc.stdout, product, ROOT)
        if proc.stdout.read(1) or proc.wait()!=0:
            raise ValueError('Incomplete archive')
    print(product, count, 'files restored')


def main():
    for commit in COMMITS.values():
        subprocess.run(['git','diff','--quiet',commit,'HEAD','--','Unreal/Source','Unreal/Config',
                        'Unreal/Content','Unreal/SporeRun.uproject','Unreal/Build',
                        'Unreal/ci/transfer.crt'],cwd=ROOT,check=True)
    with TemporaryDirectory() as d:
        key=Path(d)/'temporary.pem'
        if 'SPORE_TRANSFER_PEM' in os.environ:
            key.write_text(os.environ.pop('SPORE_TRANSFER_PEM'))
        else:
            from release_pair import receive
            release = receive(Path(d))
            key.write_text(release.pop('archive_key'))
            for product in PRODUCTS:
                os.environ[product.upper()+'_ZIP_URL'] = release[product]
            os.environ['COOK_CMS_SHA256'] = '8df6d580251be12929a87b25c4ff404270f5c59f98821ea45f14f195318d5de0'
        key.chmod(0o600)
        for product in PRODUCTS:
            print('Restoring', product, flush=True)
            restore(product,Path(d),key)
            del os.environ[product.upper()+'_ZIP_URL']
    binary=[p for p in (ROOT/PRODUCTS['shipping']).iterdir() if p.name in {'SporeRun','SporeRun-IOS-Shipping'}]
    if len(binary)!=1:
        raise ValueError('Missing or ambiguous Shipping executable')
    subprocess.run(['xcrun','lipo',str(binary[0]),'-verify_arch','arm64'],check=True)
    platform=subprocess.check_output(['xcrun','vtool','-show-build',str(binary[0])],text=True)
    if not any(line.split()==['platform','IOS'] for line in platform.splitlines()):
        raise ValueError('Shipping executable must target physical iOS')
    print('Verified Spore Run iPhoneOS release inputs')


if __name__=='__main__':
    try:
        main()
    except urllib.error.HTTPError as e:
        sys.exit('Release download failed with HTTP '+str(e.code))
    except Exception as e:
        sys.exit('Private release input check failed ('+type(e).__name__+'). No archive submitted.')
