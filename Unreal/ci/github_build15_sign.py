"""One-time manual signing and upload of the verified Spore Run Build 15 archive."""
import base64
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import plistlib
import secrets
import shlex
import subprocess
import sys
import tempfile
import time
import urllib.request
from urllib.parse import urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools import ios_release

BUILD = '15'
TEAM = '6QLMV9UCPP'
PROFILE = '9e5c2af6-3580-4487-8819-0bff709ab945'
FINGERPRINT = '850B17CD839C5325907542A4440837286F72DE4C'
ISSUER = 'b99206e7-dc6a-452f-b39c-8cfb978c6160'
KEY_ID = 'KQ29WDPYBA'
APP = '6847863852'
API = 'https://api.appstoreconnect.apple.com'
BUNDLE = ios_release.BUNDLE


def b64url(value):
    return base64.urlsafe_b64encode(value).rstrip(b'=')


def ecdsa_raw(der):
    # ES256 signs two positive DER integers. JWT requires fixed-width r || s.
    if len(der) < 8 or der[0] != 0x30 or der[1] != len(der)-2:
        raise ValueError('Invalid ECDSA sequence')
    i = 2
    result = []
    for _ in range(2):
        if der[i] != 2:
            raise ValueError('Invalid ECDSA integer')
        n = der[i+1]
        value = int.from_bytes(der[i+2:i+2+n], 'big', signed=True)
        if not 0 < value < 2**256:
            raise ValueError('Invalid ECDSA value')
        result.append(value.to_bytes(32, 'big'))
        i += n+2
    if i != len(der):
        raise ValueError('Unexpected ECDSA bytes')
    return b''.join(result)


def jwt(key):
    now = int(time.time())
    header = dict(alg='ES256', kid=KEY_ID, typ='JWT')
    body = dict(iss=ISSUER, iat=now, exp=now+600, aud='appstoreconnect-v1')
    signing_input = b'.'.join(b64url(json.dumps(v,separators=(',',':')).encode()) for v in (header,body))
    sig = subprocess.check_output(['openssl','dgst','-sha256','-sign',str(key)], input=signing_input)
    return (signing_input+b'.'+b64url(ecdsa_raw(sig))).decode()


def api(key, path):
    url = API+path if path.startswith('/') else path
    parsed = urlsplit(url)
    if parsed.scheme != 'https' or parsed.netloc != 'api.appstoreconnect.apple.com':
        raise ValueError('Unexpected Apple API URL')
    request = urllib.request.Request(url, headers={'Authorization': 'Bearer '+jwt(key)})
    with urllib.request.urlopen(request,timeout=60) as res:
        return json.load(res)


VALIDATION_RESERVATION = 'ad699f15-01e7-4291-80b2-44b2f17198b6'
VALIDATION_DESCRIPTION = '2591b9c2-4b4a-45d4-bf14-37ec19c7b27c'


def no_duplicate(key):
    app = api(key, '/v1/apps/'+APP)['data']
    if app['id'] != APP or app['attributes']['bundleId'] != BUNDLE:
        raise ValueError('Unexpected Apple app')
    # A successful validation-only altool run created this one known
    # reservation and uploaded its asset-description XML, not an IPA.
    # Never allow any other Build 15 reservation or any uploaded binary.
    builds = api(key, '/v1/builds?filter[app]='+APP+'&filter[version]='+BUILD+'&limit=20')
    if builds['data'] or builds.get('links',{}).get('next'):
        raise ValueError('Build 15 already exists; do not upload')
    path = '/v1/apps/'+APP+'/buildUploads?limit=200'
    matches = []
    while path:
        page = api(key,path)
        matches.extend(x for x in page['data'] if x['attributes'].get('cfBundleVersion')==BUILD)
        path = page.get('links',{}).get('next')
    if matches:
        if len(matches) != 1 or matches[0]['id'] != VALIDATION_RESERVATION:
            raise ValueError('Unknown Build 15 upload reservation; do not upload')
        a = matches[0]['attributes']
        if (a.get('cfBundleShortVersionString'),a.get('platform'),a.get('state',{}).get('state'),a.get('uploadedDate')) != (ios_release.VERSION,'IOS','AWAITING_UPLOAD',None):
            raise ValueError('Build 15 is not validation-only; do not upload')
        files = api(key, '/v1/buildUploads/'+VALIDATION_RESERVATION+'/buildUploadFiles')
        if files.get('links',{}).get('next') or len(files['data']) != 1:
            raise ValueError('Unexpected files in validation reservation; do not upload')
        file, = files['data']
        fa = file['attributes']
        fn = fa.get('fileName','')
        if (file['id'] != VALIDATION_DESCRIPTION or not fn.startswith('asset-description-')
                or not fn.endswith('.xml') or fa.get('assetDeliveryState',{}).get('state')!='COMPLETE'):
            raise ValueError('Validation reservation may contain a binary; do not upload')
        print('Confirmed validation-only XML reservation; no IPA uploaded',flush=True)
    else:
        print('Confirmed no existing Build 15 upload',flush=True)


def decode_profile(path):
    return plistlib.loads(subprocess.check_output(['security','cms','-D','-i',str(path)],stderr=subprocess.DEVNULL))


def check_profile(path):
    profile = decode_profile(path)
    if ios_release.profile_identity(profile, datetime.now(timezone.utc).replace(tzinfo=None)) != (TEAM,PROFILE):
        raise ValueError('Incorrect iOS provisioning profile')
    if {hashlib.sha1(c).hexdigest().upper() for c in profile.get('DeveloperCertificates',[])} != {FINGERPRINT}:
        raise ValueError('Provisioning certificate mismatch')


def run(*args, **kwargs):
    subprocess.run([str(arg) for arg in args],check=True,**kwargs)


def security_step(label, *args):
    # Static label and allowlisted failure category; do not log secret arguments.
    print('Signing preflight:', label, flush=True)
    result = subprocess.run(['security',*map(str,args)],capture_output=True)
    if result.returncode:
        err = result.stderr.decode(errors='replace').lower()
        category = next((x for x in ('mac verification failed','unknown format','user interaction is not allowed',
            'the specified keychain could not be found','the specified item could not be found',
            'certificate is not trusted','unable to import') if x in err),'security command rejected')
        print('Signing preflight failed:', label, category, 'exit',result.returncode,flush=True)
        raise ValueError('Security command failed')
    return result.stdout


def main(preflight=False):
    os.umask(0o077)
    temp=Path(os.environ['RUNNER_TEMP'])
    if not preflight:
        archive=temp/'SporeRun.xcarchive'
        app,=(archive/'Products/Applications').glob('*.app')
        info=plistlib.loads((app/'Info.plist').read_bytes())
        if (info.get('CFBundleIdentifier'),info.get('CFBundleVersion'),info.get('CFBundleShortVersionString'),info.get('DTPlatformName'),info.get('NSCameraUsageDescription')) != (BUNDLE,BUILD,ios_release.VERSION,'iphoneos',ios_release.CAMERA):
            raise ValueError('Incorrect archive metadata')
        if not any(app.rglob('*.pak')):
            raise ValueError('Missing cooked game data')
        run('xcrun','lipo',app/info['CFBundleExecutable'],'-verify_arch','arm64')

    with tempfile.TemporaryDirectory(dir=temp) as tmp:
        root=Path(tmp)
        p12=root/'dist.p12'
        p12.write_bytes(base64.b64decode(os.environ.pop('SPORE_DIST_P12_B64'),validate=True))
        password=os.environ.pop('SPORE_DIST_P12_PASSWORD').rstrip('\r\n')
        profile=root/'profile.mobileprovision'
        profile.write_bytes(base64.b64decode(os.environ.pop('SPORE_PROFILE_B64'),validate=True))
        api_key_dir=Path.home()/'.appstoreconnect/private_keys'
        api_key_dir.mkdir(parents=True,exist_ok=True)
        api_key_dir.chmod(0o700)
        key=api_key_dir/('AuthKey_'+KEY_ID+'.p8')
        # Exclusive write avoids replacement of an existing credential.
        with key.open('x') as f:
            f.write(os.environ.pop('SPORE_ASC_P8'))
        key.chmod(0o600)
        keychain=root/'signing.keychain-db'
        profile_dest=Path.home()/'Library/Developer/Xcode/UserData/Provisioning Profiles'/(PROFILE+'.mobileprovision')
        profile_created=False
        original_keychains=shlex.split(subprocess.check_output(['security','list-keychains','-d','user'],text=True))
        try:
            no_duplicate(key)
            print('Signing preflight: inspect App Store profile',flush=True)
            check_profile(profile)
            print('Verified exact profile and certificate',flush=True)
            keychain_pw=secrets.token_hex(24)
            security_step('create isolated keychain','create-keychain','-p',keychain_pw,keychain)
            security_step('set keychain lifetime','set-keychain-settings','-lut','7200',keychain)
            security_step('unlock isolated keychain','unlock-keychain','-p',keychain_pw,keychain)
            security_step('set isolated search list','list-keychains','-d','user','-s',keychain,*original_keychains)
            security_step('import distribution PKCS12','import',p12,'-k',keychain,'-P',password,'-T','/usr/bin/codesign','-T','/usr/bin/security')
            security_step('authorize Apple signing tools','set-key-partition-list','-S','apple-tool:,apple:','-s','-k',keychain_pw,keychain)
            identities=security_step('verify signing identity','find-identity','-v','-p','codesigning',keychain).decode()
            if FINGERPRINT not in identities:
                raise ValueError('Signing identity not available')
            print('Verified dedicated distribution signing identity',flush=True)
            if preflight:
                print('Signing credentials preflight succeeded; no archive or upload attempted',flush=True)
                return
            profile_dest.parent.mkdir(parents=True,exist_ok=True)
            with profile_dest.open('xb') as f:
                f.write(profile.read_bytes())
            profile_created=True
            options=root/'ExportOptions.plist'
            options.write_bytes(plistlib.dumps(dict(method='app-store-connect',destination='export',
                teamID=TEAM,signingStyle='manual',signingCertificate=FINGERPRINT,
                provisioningProfiles={BUNDLE:PROFILE},manageAppVersionAndBuildNumber=False,uploadSymbols=False)))
            dest=root/'export'
            run('xcodebuild','-exportArchive','-archivePath',archive,'-exportPath',dest,'-exportOptionsPlist',options)
            ipa,=dest.rglob('*.ipa')
            if ios_release.verify(dest)!=ipa:
                raise ValueError('Missing verified IPA')
            ios_release.verify_release(ipa,BUILD)
            extracted=root/'verified-ipa'
            extracted.mkdir()
            run('ditto','-x','-k',ipa,extracted)
            signed,=(extracted/'Payload').glob('*.app')
            check_profile(signed/'embedded.mobileprovision')
            run('codesign','--verify','--deep','--strict',signed)
            run('xcrun','lipo',signed/info['CFBundleExecutable'],'-verify_arch','arm64')
            # Do not upload to GitHub, external testers, or App Store review.
            opts=['--type','ios','-f',ipa,'--apiKey',KEY_ID,'--apiIssuer',ISSUER]
            # The previous identical source/profile build already passed altool
            # validation. A second --validate-app would reserve another upload.
            # The upload command runs Apple's delivery checks; check both actual
            # build records and reservation files immediately before it.
            no_duplicate(key)
            run('xcrun','altool','--upload-app',*opts)
            print('Build 15 upload accepted; verify internal TestFlight processing separately',flush=True)
        finally:
            key.unlink(missing_ok=True)
            if profile_created:
                profile_dest.unlink(missing_ok=True)
            subprocess.run(['security','list-keychains','-d','user','-s',*original_keychains],capture_output=True)
            subprocess.run(['security','delete-keychain',str(keychain)],capture_output=True)


if __name__=='__main__':
    try:
        if sys.argv[1:] not in ([],['--preflight']):
            raise ValueError('Unknown arguments')
        main(preflight=sys.argv[1:]==['--preflight'])
    except Exception as error:
        sys.exit('Build 15 signing/upload halted: '+type(error).__name__)
