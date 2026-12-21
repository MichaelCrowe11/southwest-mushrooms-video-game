"""Select a matching distribution profile, archive, then explicitly export an IPA."""
from datetime import datetime, timezone
from pathlib import Path
import plistlib
import re
import subprocess
import tempfile

from .ios_package import BUNDLE, command, verify

VERSION = '1.0.0'
CAMERA = ('Spore Run includes camera support from Unreal Engine. Gameplay does not use your '
          'iPhone camera or capture photos or video. You can deny access and play normally.')


def with_camera_description(config):
    marker = '[/Script/IOSRuntimeSettings.IOSRuntimeSettings]'
    if config.count(marker) != 1 or 'AdditionalPlistData=' in config:
        raise ValueError('Check existing iOS plist settings before adding the camera explanation')
    extra = 'AdditionalPlistData=<key>NSCameraUsageDescription</key><string>'+CAMERA+'</string>'
    return config.replace(marker, marker+'\n'+extra)


def verify_release(ipa, build):
    from zipfile import ZipFile
    with ZipFile(ipa) as z:
        paths = [p for p in z.namelist() if re.fullmatch(r'Payload/[^/]+\.app/Info\.plist', p)]
        if len(paths) != 1:
            raise ValueError('Expected one exported app')
        info = plistlib.loads(z.read(paths[0]))
        if info.get('NSCameraUsageDescription') != CAMERA:
            raise ValueError('Missing iPhone camera explanation in exported IPA')
        if (info.get('CFBundleShortVersionString'),info.get('CFBundleVersion')) != (VERSION,build):
            raise ValueError('Unexpected exported version')
        print('Verified camera description in signed IPA',VERSION,build)


def profile_identity(profile, now):
    ent = profile.get('Entitlements', {})
    prefixes = profile.get('ApplicationIdentifierPrefix', [])
    teams = profile.get('TeamIdentifier', [])
    if (len(teams) != 1 or not re.fullmatch('[A-Z0-9]{10}', teams[0])
            or ent.get('application-identifier') not in {p+'.'+BUNDLE for p in prefixes}
            or ent.get('get-task-allow') is not False
            or profile.get('ProvisionedDevices') or profile.get('ProvisionsAllDevices')
            or 'iOS' not in profile.get('Platform', [])
            or profile.get('ExpirationDate', datetime.min) <= now
            or not re.fullmatch('[A-Fa-f0-9-]{36}', profile.get('UUID',''))):
        return None
    return teams[0], profile['UUID']


def select_profile():
    now = datetime.now(timezone.utc).replace(tzinfo=None)
    matches = []
    for folder in ['MobileDevice', 'Developer/Xcode/UserData']:
        location = Path.home() / 'Library' / folder / 'Provisioning Profiles'
        for path in location.glob('*.mobileprovision'):
            data = subprocess.run(['security','cms','-D','-i',str(path)], capture_output=True)
            if data.returncode:
                continue
            profile = plistlib.loads(data.stdout)
            ident = profile_identity(profile, now)
            if ident:
                matches.append((profile['ExpirationDate'], ident))
    if not matches or len({team for _,(team,_) in matches}) != 1:
        raise ValueError('Missing or ambiguous App Store team for Spore Run')
    return max(matches)[1]


def next_build(value):
    if not re.fullmatch(r'[0-9]+(?:\.[0-9]+){0,2}', value):
        raise ValueError('Expected numeric TestFlight build number')
    return str(int(value.split('.')[0]) + 1)


def export_ipa(dest, team, uuid, build, run=subprocess.run):
    dest = Path(dest)
    if not list(dest.rglob('*.ipa')):
        archives = list(dest.rglob('*.xcarchive'))
        if len(archives) != 1:
            raise ValueError('Expected exactly one Unreal Xcode archive')
        archive = archives[0]
        info = plistlib.loads((archive/'Info.plist').read_bytes())['ApplicationProperties']
        if (info.get('CFBundleIdentifier'),info.get('CFBundleShortVersionString'),info.get('CFBundleVersion')) != (BUNDLE,VERSION,build):
            raise ValueError('Unexpected app, version or build number in archive')
        options = dict(method='app-store-connect',destination='export',teamID=team,
                       signingStyle='manual',signingCertificate='Apple Distribution',
                       provisioningProfiles={BUNDLE:uuid},manageAppVersionAndBuildNumber=False,
                       uploadSymbols=False)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'ExportOptions.plist'
            path.write_bytes(plistlib.dumps(options))
            run(['xcodebuild','-exportArchive','-archivePath',str(archive),
                 '-exportPath',str(dest/'export'),'-exportOptionsPlist',str(path)],check=True)
    ipas=list(dest.rglob('*.ipa'))
    if len(ipas)!=1 or verify(dest)!=ipas[0]:
        raise ValueError('Expected a single verified device IPA')
    return ipas[0]


def package(engine, root, dest, prepared=False):
    team,uuid=select_profile()
    current=subprocess.check_output(['app-store-connect','get-latest-testflight-build-number',
                                     '6847863852','--platform','IOS','--pre-release-version',VERSION],
                                    text=True,stderr=subprocess.DEVNULL).strip()
    # Apple rejected 11 after delivery, so the latest valid build may still be 10.
    build=str(max(12,int(next_build(current))))
    args=command(engine,Path(root)/'SporeRun.uproject',dest,config='Shipping',distribution=True)
    if prepared:
        args=[a for a in args if a not in ('-build','-cook')]
        args.extend(['-skipcook','-skipbuildeditor','-skipbuildclient'])
    options=(f'DEVELOPMENT_TEAM={team} CODE_SIGN_STYLE=Manual '
             f'CODE_SIGN_IDENTITY="Apple Distribution" PROVISIONING_PROFILE_SPECIFIER={uuid} '
             f'CURRENT_PROJECT_VERSION={build} UE_IOS_BUILD_VERSION={build} MARKETING_VERSION={VERSION}')
    args.append('-xcodebuildoptions='+options)
    # Supply the plist metadata to Unreal before Xcode archives and signs the app.
    ini=Path(root)/'Config/DefaultEngine.ini'
    original=ini.read_bytes()
    changed=with_camera_description(original.decode('utf-8'))
    try:
        ini.write_bytes(changed.encode('utf-8'))
        subprocess.run(args,cwd=root,check=True)
    finally:
        ini.write_bytes(original)
    ipa=export_ipa(dest,team,uuid,build)
    verify_release(ipa,build)
    return ipa
