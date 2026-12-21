"""Check the native Spore Run release and enable only its existing internal group."""
import http.client
import json
import os
import sys
import time
from urllib.parse import urlencode
import jwt
from codemagic.tools.app_store_connect.arguments import Types

APP = '6847863852'
BUNDLE = 'com.crowelogic.sporerun'
VERSION = '1.0.0'
BUILD = '12'
GROUP = 'Spore Run Internal'


class AppleError(Exception):
    pass


def apple(path, params=None, method='GET', data=None):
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


def verify_build():
    app=apple('apps/'+APP)['data']
    if app['attributes']['bundleId']!=BUNDLE:
        raise ValueError('Wrong bundle')
    print('App content rights',app['attributes'].get('contentRightsDeclaration'))
    try:
        uploads=apple('apps/'+APP+'/buildUploads',{'limit':50})['data']
        for u in uploads:
            ua=u['attributes']
            if str(ua['cfBundleVersion'])==BUILD:
                print('Apple upload record',ua['cfBundleShortVersionString'],ua['cfBundleVersion'],ua['platform'],flush=True)
                state=ua.get('state') or {}
                print('Apple upload status',str(state.get('state') if isinstance(state,dict) else state))
                if isinstance(state,dict):
                    for field in ('errors','warnings','infos'):
                        for issue in state.get(field) or []:
                            print(field,issue.get('code'),str(issue.get('description',''))[:550])
    except (AppleError, KeyError) as e:
        print('Upload summary unavailable',e)
    for attempt in range(9):
        results=apple('builds',{'filter[app]':APP,'filter[version]':BUILD,'include':'preReleaseVersion'})
        print('iOS version candidates',[(x.get('type'),x.get('attributes',{}).get('version'),x.get('attributes',{}).get('platform')) for x in results.get('included',[])])
        print('Build candidates',[(b['attributes'].get('version'),b['attributes'].get('processingState')) for b in results['data']])
        versions={v['id'] for v in results.get('included',[]) if v['type']=='preReleaseVersions'
                  and v['attributes']['version']==VERSION and v['attributes']['platform']=='IOS'}
        matches=[b for b in results['data'] if b['attributes']['version']==BUILD and
                 b['relationships']['preReleaseVersion']['data']['id'] in versions]
        if matches:
            item=one(matches,'iOS build')
            a=item['attributes']
            state=a['processingState']
            print('Native build',VERSION,BUILD,'processing',state,'expired',a['expired'],
                  'usesNonExemptEncryption',a.get('usesNonExemptEncryption'),flush=True)
            if state=='VALID' and not a['expired']:
                return item['id']
            if state!='PROCESSING':
                raise ValueError('Unusable build')
        else:
            print('Waiting for processing record',flush=True)
        if attempt<8:
            time.sleep(20)
    return None


def group_access(bid):
    groups=apple('apps/'+APP+'/betaGroups',{'limit':200})['data']
    group=one([g for g in groups if g['attributes']['name']==GROUP and g['attributes']['isInternalGroup'] is True],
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
    print('Confirmed membership',GROUP,'version',VERSION,'build',BUILD,flush=True)
    testers=apple('betaGroups/'+gid+'/relationships/betaTesters',{'limit':200})
    print('Internal group tester count',len(testers['data']))


def report_store(bid):
    items=apple('apps/'+APP+'/appStoreVersions',{'filter[platform]':'IOS','limit':50})['data']
    v=one([i for i in items if i['attributes']['versionString']==VERSION],'store version')
    vid=v['id']
    print('App Store version',VERSION,'state',v['attributes'].get('appStoreState'),'release',v['attributes'].get('releaseType'))
    prefix='appStoreVersions/'+vid
    build=apple(prefix+'/relationships/build').get('data')
    print('Store build attached',bool(build),'is build 12',bool(build and build['id']==bid))
    locs=apple(prefix+'/appStoreVersionLocalizations')['data']
    for loc in locs:
        sets=apple('appStoreVersionLocalizations/'+loc['id']+'/appScreenshotSets',{'include':'appScreenshots'})
        print('Store',loc['attributes']['locale'],'screenshot count',len(sets.get('included',[])))
    infos=apple('apps/'+APP+'/appInfos')['data']
    for info in infos:
        print('Store category set', bool(info.get('relationships',{}).get('primaryCategory')),
              'age rating',info['attributes'].get('appStoreAgeRating'))


def main():
    bid=verify_build()
    if not bid:
        report_store('')
        sys.exit('No matching processed build. Check upload state above.')
    errors=[]
    for action in (group_access,report_store):
        try:
            action(bid)
        except (ValueError,AppleError) as err:
            print('Check',action.__name__,str(err),flush=True)
            errors.append(action.__name__)
    detail=apple('builds/'+bid+'/buildBetaDetail')['data']['attributes']
    print('TestFlight internal state',detail.get('internalBuildState'),'external',detail.get('externalBuildState'))
    if errors:
        sys.exit('Pending checks: '+', '.join(errors))


if __name__=='__main__':
    try:
        main()
    except (ValueError,AppleError) as e:
        sys.exit(str(e))
    except KeyError as e:
        sys.exit('Missing required integration or response field '+str(e))
    except Exception as e:
        sys.exit('Apple request failed ('+type(e).__name__+')')
