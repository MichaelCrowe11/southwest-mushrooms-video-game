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
if __package__:
    from .mother_run import SOURCE, RUN, REPO, ready
else:
    from mother_run import SOURCE, RUN, REPO, ready

COMMITS = {kind: SOURCE for kind in ('shipping', 'cook')}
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


def restore(product, directory, key, artifact):
    link = os.environ[product.upper()+'_ZIP_URL']
    expected = artifact['digest']
    if artifact['name'] != 'sporerun-' + product + '-' + SOURCE:
        raise ValueError('Wrong artifact for selected product')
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
        # curl sends authorization to the original GitHub host only. Do not
        # propagate it to storage redirects or put it in the process arguments.
        config = 'url = "'+link+'"\n'
        if link == direct_url(artifact):
            token = os.environ['SPORE_ACTIONS_READ_TOKEN']
            if not token.isascii() or not all(c.isalnum() or c in '_.-' for c in token):
                raise ValueError('Invalid artifact reader configuration')
            config += 'header = "Authorization: Bearer '+token+'"\n'
        response = subprocess.run(['/usr/bin/curl','-q','--config','-','--proto','=https','--proto-redir','=https',
                                   '-sSfL','--max-time','180','--retry','1','-w','%{http_code}','-o',str(bundle)],
                                  input=config.encode(),capture_output=True)
        if response.returncode:
            sys.exit('Download failed. curl '+str(response.returncode)+' HTTP '+response.stdout[-3:].decode())
    # GitHub provides the SHA-256 of the entire ZIP, including commit.txt
    # and the encrypted payload. Check it before parsing any ZIP entries.
    digest = hashlib.sha256()
    with bundle.open('rb') as f:
        for block in iter(lambda: f.read(1048576), b''):
            digest.update(block)
    if 'sha256:'+digest.hexdigest()!=expected:
        raise ValueError('Incorrect GitHub artifact digest')
    with zipfile.ZipFile(bundle) as z:
        if sorted(z.namelist()) != sorted(['commit.txt', path.name]):
            raise ValueError('Unexpected release archive contents')
        if z.read('commit.txt').decode().strip()!=COMMITS[product]:
            raise ValueError('Unexpected source commit')
        with z.open(path.name) as src,path.open('xb') as out:
            shutil.copyfileobj(src,out)
    prefix=subprocess.check_output(['brew','--prefix','openssl@3'],text=True).strip() if sys.platform == 'darwin' else '/usr'
    with subprocess.Popen([str(Path(prefix)/'bin/openssl'),'cms','-decrypt','-binary',
                           '-inform','DER','-in',str(path),'-inkey',str(key)],stdout=subprocess.PIPE) as proc:
        count=unpack(proc.stdout, product, ROOT)
        if proc.stdout.read(1) or proc.wait()!=0:
            raise ValueError('Incomplete archive')
    print(product, count, 'files restored')


def direct_url(artifact):
    return 'https://api.github.com/repos/'+REPO+'/actions/artifacts/'+str(int(artifact['id']))+'/zip'


def main():
    outputs = ready()
    print('Matched both GitHub artifacts to run', RUN, SOURCE, flush=True)
    for commit in set(COMMITS.values()):
        subprocess.run(['git','diff','--quiet',commit,'HEAD','--','Unreal/Source','Unreal/Config',
                        'Unreal/Content','Unreal/SporeRun.uproject','Unreal/Build',
                        'Unreal/ci/transfer.crt'],cwd=ROOT,check=True)
    with TemporaryDirectory() as d:
        key=Path(d)/'temporary.pem'
        if 'SPORE_TRANSFER_PEM' in os.environ:
            key.write_text(os.environ.pop('SPORE_TRANSFER_PEM'))
            if os.environ.get('SPORE_ACTIONS_READ_TOKEN'):
                for kind, artifact in outputs.items():
                    os.environ[kind.upper()+'_ZIP_URL'] = direct_url(artifact)
        else:
            from release_pair import receive
            release = receive(Path(d))
            key.write_text(release.pop('archive_key'))
            for product in PRODUCTS:
                os.environ[product.upper()+'_ZIP_URL'] = release[product]
        key.chmod(0o600)
        for product in PRODUCTS:
            print('Restoring', product, flush=True)
            restore(product,Path(d),key,outputs[product])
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
    except ValueError as e:
        # Only these static diagnostic messages are safe for public job logs.
        known = {'Invalid GitHub artifact reader configuration', 'Invalid artifact reader configuration',
                 'Expected a successful Mother Network run from the official repository',
                 'Missing or duplicate shipping output', 'Missing or duplicate cook output',
                 'Unusable shipping output', 'Unusable cook output', 'Unexpected release inputs',
                 'Unexpected release revision', 'Incorrect GitHub artifact digest',
                 'Unexpected release archive contents', 'Unexpected source commit',
                 'Incomplete archive', 'Missing or ambiguous Shipping executable',
                 'Shipping executable must target physical iOS'}
        sys.exit('Private release input check failed: '+(str(e) if str(e) in known else 'ValueError')+'. No archive submitted.')
    except Exception as e:
        sys.exit('Private release input check failed ('+type(e).__name__+'). No archive submitted.')
