"""Export the single encrypted controls archive on an attended signing Mac."""
import hashlib
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import zipfile
from urllib.parse import urlsplit

import release_pair
import restore_release
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools import ios_release

SOURCE = '4ba90c938ad4a9b077b675fb9f247787bed688bd'
RUN = 51199852915
ARTIFACT = 17608652993
SIZE = 116881475
DIGEST = 'fed1e784ffdef7b0ad8c31bf1fc823a97a20213b4f37dbff7f4e1f48849d7629'
BUILD = '14'


def check_zip(bundle):
    if bundle.stat().st_size != SIZE:
        raise ValueError('Unexpected ZIP size')
    digest = hashlib.sha256()
    with bundle.open('rb') as f:
        for block in iter(lambda: f.read(1048576), b''):
            digest.update(block)
    if digest.hexdigest() != DIGEST:
        raise ValueError('Unexpected archive digest')
    with zipfile.ZipFile(bundle) as z:
        if z.namelist() != ['archive.cms'] or z.testzip() is not None:
            raise ValueError('Unexpected ZIP contents')
    print('Verified encrypted archive', ARTIFACT, 'from run', RUN, flush=True)


def restore(tmp, dest):
    body = release_pair.receive(tmp)
    if body.get('archive_run') != RUN or body.get('artifact') != ARTIFACT or body.get('revision') != SOURCE:
        raise ValueError('Wrong assembly handoff')
    url = body['archive']
    if urlsplit(url).scheme != 'https' or any(c in url for c in ('"', chr(92), chr(10), chr(13))):
        raise ValueError('Invalid archive location')
    bundle = tmp/'controls.zip'
    subprocess.run(['/usr/bin/curl','-q','--config','-','--proto','=https','--proto-redir','=https',
                    '-sfL','--max-time','80','--max-filesize',str(SIZE),'-o',str(bundle)],
                   input=('url = "'+url+'"\n').encode(),capture_output=True,check=True)
    check_zip(bundle)
    encrypted = tmp/'archive.cms'
    with zipfile.ZipFile(bundle) as z, z.open('archive.cms') as src, encrypted.open('xb') as out:
        shutil.copyfileobj(src,out)
    key = tmp/'temporary.pem'
    key.write_text(body.pop('archive_key'))
    ssl = Path(release_pair.run('brew','--prefix','openssl@3').decode().strip())/'bin/openssl'
    restore_release.PRODUCTS['archive']='SporeRun.xcarchive'
    try:
        with subprocess.Popen([ssl,'cms','-decrypt','-binary','-inform','DER','-in',encrypted,'-inkey',key],
                              stdout=subprocess.PIPE,stderr=subprocess.DEVNULL) as proc:
            with proc.stdout as stream:
                count = restore_release.unpack(stream,'archive',dest)
                while stream.read(1048576):
                    pass
            if proc.wait():
                raise ValueError('Incomplete archive')
    finally:
        key.unlink(missing_ok=True)
    print('Restored archive files',count,flush=True)


def main():
    os.umask(0o077)
    if len(sys.argv)==3 and sys.argv[1]=='--verify-zip':
        check_zip(Path(sys.argv[2]))
        return
    if len(sys.argv)!=1:
        raise ValueError('Unknown arguments')
    subprocess.run(['git','diff','--quiet',SOURCE,'HEAD','--','Unreal/Source','Unreal/Content',
                    'Unreal/Config','Unreal/Build','Unreal/SporeRun.uproject','Unreal/ci/transfer.crt'],check=True)
    dest = Path(os.environ['CM_BUILD_DIR'])/'build/unreal/package'
    dest.mkdir(parents=True,exist_ok=False)
    team,uuid=ios_release.select_profile()
    with tempfile.TemporaryDirectory() as tmp:
        restore(Path(tmp),dest)
    app,=(dest/'SporeRun.xcarchive/Products/Applications').glob('*.app')
    info=plistlib.loads((app/'Info.plist').read_bytes())
    if (info.get('CFBundleIdentifier'),info.get('CFBundleShortVersionString'),info.get('CFBundleVersion'),
        info.get('DTPlatformName'),info.get('NSCameraUsageDescription')) != (
        ios_release.BUNDLE,ios_release.VERSION,BUILD,'iphoneos',ios_release.CAMERA):
        raise ValueError('Unexpected device metadata')
    ipa=ios_release.export_ipa(dest,team,uuid,BUILD)
    ios_release.verify_release(ipa,BUILD)


if __name__=='__main__':
    try:
        main()
    except Exception as error:
        sys.exit('Archive verification or export stopped: '+type(error).__name__)
