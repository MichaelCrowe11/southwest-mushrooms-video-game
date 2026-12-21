"""Check the native Spore Run release and enable only its existing internal group."""
import http.client
import json
import os
import sys
import time
from urllib.parse import urlencode
from pathlib import Path
import re
import plistlib
from zipfile import ZipFile
import subprocess


APP = '6847863852'
BUNDLE = 'com.crowelogic.sporerun'
VERSION = '1.0.0'
GROUP_ID = '60a81ada-4e59-4845-83a0-24130e02df35'
GROUP = 'Spore Run Internal'


class AppleError(Exception):
    pass


def apple(path, params=None, method='GET', data=None):
    import jwt
    from codemagic.tools.app_store_connect.arguments import Types
    now = int(time.time())
    token = jwt.encode({'iss':Types.IssuerIdArgument(os.environ['APP_STORE_CONNECT_ISSUER_ID']).value, 'iat':now-10,
                        'exp':now+180,'aud':'appstoreconnect-v1'},
                       Types.PrivateKeyArgument(os.environ['APP_STORE_CONNECT_PRIVATE_KEY']).value,
                       algorithm='ES256', headers={'kid':Types.KeyIdentifierArgument(os.environ['APP_STORE_CONNECT_KEY_IDENTIFIER']).value,'typ':'JWT'})
    conn = http.client.HTTPSConnection('api.appstoreconnect.apple.com',timeout=40)
    try:
        uri='/v1/'+path+('?' + urlencode(params) if params else '')
        conn.request(method,uri,body=json.dumps(data) if data else None,
                     headers={'Authorization':'Bearer '+token,'Content-Type':'application/json'})
        res=conn.getresponse()
        body=res.read()
        payload=json.loads(body) if body else {}
        if not 200 <= res.status < 300:
            codes=[e.get('code','unknown') for e in payload.get('errors',[])]
            raise AppleError(f"{method} {path.split('/')[0]} {path.split('/')[-1]} HTTP {res.status} {codes}")
        return payload
    finally:
        conn.close()


def one(matches, label):
    if len(matches)!=1:
        raise ValueError(f'Expected one {label}, found {len(matches)}')
    return matches[0]


def check_app():
    if apple('apps/'+APP)['data']['attributes']['bundleId'] != BUNDLE:
        raise ValueError('Wrong bundle')


def number_from_ipa(path):
    with ZipFile(path) as z:
        plist = one([n for n in z.namelist() if re.fullmatch(r'Payload/[^/]+[.]app/Info[.]plist', n)], 'signed app')
        info = plistlib.loads(z.read(plist))
    build = info['CFBundleVersion']
    if (info['CFBundleIdentifier'] != BUNDLE or info['CFBundleShortVersionString'] != VERSION
            or info.get('DTPlatformName') != 'iphoneos' or not info.get('NSCameraUsageDescription')
            or not re.fullmatch(r'[0-9]+',build) or int(build)<12):
        raise ValueError('Wrong bundle, camera disclosure, platform or build')
    return build


def check_uploads(build):
    uploads = apple('apps/'+APP+'/buildUploads', {'limit':100})['data']
    for row in uploads:
        a = row['attributes']
        if (a['platform']=='IOS' and a['cfBundleShortVersionString']==VERSION
            and str(a['cfBundleVersion'])==build):
            raise ValueError('Apple already has this build number. Check the existing upload before retrying.')


def verify_build(build):
    for attempt in range(60):
        results=apple('builds',{'filter[app]':APP,'filter[version]':build,'include':'preReleaseVersion'})
        print('iOS version candidates',[(x.get('type'),x.get('attributes',{}).get('version'),x.get('attributes',{}).get('platform')) for x in results.get('included',[])])
        print('Build candidates',[(b['attributes'].get('version'),b['attributes'].get('processingState')) for b in results['data']])
        versions={v['id'] for v in results.get('included',[]) if v['type']=='preReleaseVersions'
                  and v['attributes']['version']==VERSION and v['attributes']['platform']=='IOS'}
        matches=[b for b in results['data'] if b['attributes']['version']==build and
                 b['relationships']['preReleaseVersion']['data']['id'] in versions]
        if matches:
            item=one(matches,'iOS build')
            a=item['attributes']
            state=a['processingState']
            print('Native build',VERSION,build,'processing',state,'expired',a['expired'],
                  'usesNonExemptEncryption',a.get('usesNonExemptEncryption'),flush=True)
            if state=='VALID' and not a['expired']:
                return item['id']
            if state!='PROCESSING':
                raise ValueError('Unusable build')
        else:
            print('Waiting for processing record',flush=True)
        if attempt<59:
            time.sleep(20)
    return None


def group_access(bid,build):
    groups=apple('apps/'+APP+'/betaGroups',{'limit':200})['data']
    group=one([g for g in groups if g['id']==GROUP_ID and g['attributes']['name']==GROUP and g['attributes']['isInternalGroup'] is True],
              'matching internal group')
    gid=group['id']
    path='betaGroups/'+gid+'/relationships/builds'
    def assigned():
        return any(b['id']==bid for b in apple(path,{'limit':200})['data'])
    linked=assigned()
    print('Internal group already assigned', linked, 'automatic distribution', group['attributes'].get('hasAccessToAllBuilds'))
    if not linked:
        apple(path,method='POST',data={'data':[{'type':'builds','id':bid}]})
        time.sleep(3)
        if not assigned():
            raise ValueError('Automatic assignment not yet confirmed')
    print('Confirmed membership',GROUP,'version',VERSION,'build',build,flush=True)
    testers=apple('betaGroups/'+gid+'/relationships/betaTesters',{'limit':200})
    print('Internal group tester count',len(testers['data']))


def main():
    if len(sys.argv)!=2:
        sys.exit('Expected exactly one verified IPA')
    path = Path(sys.argv[1]).resolve(strict=True)
    build = number_from_ipa(path)
    check_app()
    check_uploads(build)
    # Upload only. Never submit for external review, expire prior builds,
    # attach an App Store version, or change the export declaration.
    print('Uploading Mother Network to App Store Connect', VERSION, build, flush=True)
    subprocess.run(['app-store-connect', 'publish', '--path', str(path),
                    '--enable-package-validation'], check=True)
    print('Upload command succeeded for Mother Network', VERSION, build, flush=True)
    bid = verify_build(build)
    if not bid:
        sys.exit('Apple processing still pending. Check this upload without uploading again.')
    group_access(bid,build)
    detail=apple('builds/'+bid+'/buildBetaDetail')['data']['attributes']
    print('TestFlight internal state',detail.get('internalBuildState'),flush=True)
    if detail.get('internalBuildState') not in ('IN_BETA_TESTING', 'READY_FOR_BETA_TESTING'):
        sys.exit('Group linked, internal availability still pending. Inspect App Store Connect.')


if __name__=='__main__':
    try:
        main()
    except (ValueError,AppleError) as e:
        sys.exit(str(e))
    except KeyError as e:
        sys.exit('Missing required integration or response field '+str(e))
    except Exception as e:
        sys.exit('Apple request failed ('+type(e).__name__+')')
