"""Prepare Spore Run's unreleased US base price and publisher declaration.
Never replace existing custom territory prices, change availability, attach a
build, submit for review, enroll in an agreement or release the app.
"""
from decimal import Decimal
from internal_release import APP, BUNDLE, VERSION, AppleError, apple, one

APP_PATH = 'apps/' + APP
DECLARATION = 'DOES_NOT_USE_THIRD_PARTY_CONTENT'
USD = Decimal('2.99')


def ref(kind, rid):
    return {'data': {'type': kind, 'id': rid}}


def optional(path, params=None):
    try:
        return apple(path, params)
    except AppleError as exc:
        if 'HTTP 404 ' not in str(exc):
            raise
        return {'data': None}


def draft():
    app = apple(APP_PATH)['data']['attributes']
    if app['bundleId'] != BUNDLE or app['name'] != 'Spore Run':
        raise ValueError('Check the app identity')
    versions = apple(APP_PATH + '/appStoreVersions', {'limit': 50})
    if versions.get('links', {}).get('next'):
        raise ValueError('Unexpected version history')
    v = one(versions['data'], 'unreleased version')
    a = v['attributes']
    print('Store version', a.get('versionString'), a.get('platform'), a.get('appStoreState'), a.get('releaseType'))
    if (a['versionString'], a['platform'], a['appStoreState'], a['releaseType']) != (
            VERSION, 'IOS', 'PREPARE_FOR_SUBMISSION', 'MANUAL'):
        raise ValueError('Only the initial manual-release iOS draft is supported')
    return v['id'], app.get('contentRightsDeclaration')


def rights():
    _, declaration = draft()
    if declaration is None:
        body = ref('apps', APP)
        body['data']['attributes'] = {'contentRightsDeclaration': DECLARATION}
        apple(APP_PATH, method='PATCH', data=body)
        declaration = apple(APP_PATH)['data']['attributes'].get('contentRightsDeclaration')
    print('Confirmed content rights', declaration)
    if declaration != DECLARATION:
        raise ValueError('Check existing content rights')


def point():
    points = apple(APP_PATH+'/appPricePoints', {'filter[territory]': 'USA', 'limit': 200})
    return one([p for p in points['data'] if Decimal(p['attributes']['customerPrice']) == USD],
               'US price point')['id']


def price_status(pid):
    sc = optional(APP_PATH+'/appPriceSchedule', {'include': 'baseTerritory'})
    if not sc['data']:
        return 'absent'
    base = sc['data'].get('relationships', {}).get('baseTerritory', {}).get('data') or {}
    print('Schedule base', base.get('id'))
    manual = apple('appPriceSchedules/'+sc['data']['id']+'/manualPrices',
                   {'include': 'appPricePoint,territory', 'limit': 200})
    rows = manual['data']
    print('Manual price records', len(rows))
    if manual.get('links', {}).get('next') or len(rows)>1:
        return 'custom'
    if not rows:
        return 'absent' if base.get('id') in (None, 'USA') else 'custom'
    row = rows[0]
    pp = row['relationships']['appPricePoint']['data']['id']
    for item in manual.get('included', []):
        if item['type']=='appPricePoints' and item['id']==pp:
            print('Base customer price',item['attributes'].get('customerPrice'))
    if (base.get('id') == 'USA' and pp == pid and not row['attributes'].get('endDate')
            and not row['attributes'].get('startDate')):
        return 'confirmed'
    return 'existing'


def price():
    draft()
    pid = point()
    state = price_status(pid)
    print('Initial price state', state)
    if state == 'absent':
        local = '${price-us}'
        body = {'data': {'type': 'appPriceSchedules', 'relationships': {
            'app': ref('apps', APP), 'baseTerritory': ref('territories', 'USA'),
            'manualPrices': {'data': [ref('appPrices', local)['data']]}}},
            'included': [{'type': 'appPrices', 'id': local, 'attributes': {'startDate': None},
                          'relationships': {'appPricePoint': ref('appPricePoints', pid)}}]}
        apple('appPriceSchedules', method='POST', data=body)
        state = price_status(pid)
    print('US price 2.99', state)
    if state != 'confirmed':
        raise ValueError('Check schedule before continuing')


def audit():
    vid, _ = draft()
    vp = 'appStoreVersions/'+vid
    print('Build selected',bool(apple(vp+'/relationships/build')['data']))
    for loc in apple(vp+'/appStoreVersionLocalizations')['data']:
        a = loc['attributes']
        print('Metadata',a['locale'],'description length',len(a.get('description') or ''),
              'support set',bool(a.get('supportUrl')),'keywords set',bool(a.get('keywords')))
        ss = apple('appStoreVersionLocalizations/'+loc['id']+'/appScreenshotSets',{'include':'appScreenshots'})
        print('Screenshots',len(ss.get('included',[])))
    review = optional(vp+'/appStoreReviewDetail')['data']
    print('Review contact complete',bool(review and all(review['attributes'].get('contact'+field)
          for field in ('FirstName','LastName','Phone','Email'))))
    for info in apple(APP_PATH+'/appInfos',{'include':'primaryCategory,ageRatingDeclaration,appInfoLocalizations'})['included']:
        if info['type']=='appCategories':
            print('Category',info['id'])
        if info['type']=='ageRatingDeclarations':
            print('Rating unanswered fields',sorted(k for k,v in info['attributes'].items() if v is None))
        if info['type']=='appInfoLocalizations':
            print('Privacy link set',bool(info['attributes'].get('privacyPolicyUrl')))


def availability():
    res=optional(APP_PATH+'/appAvailabilityV2',{'include':'territoryAvailabilities','limit[territoryAvailabilities]':200})
    rows=[x['attributes'] for x in res.get('included',[]) if x['type']=='territoryAvailabilities']
    print('Store availability configured',bool(res['data']),'available territories',sum(bool(x.get('available')) for x in rows))


if __name__ == '__main__':
    failed=[]
    for check in (rights,price,audit,availability):
        try:
            check()
        except (AppleError, ValueError) as e:
            print('Check',check.__name__,str(e)[:250])
            failed.append(check.__name__)
        except Exception as e:
            print('Check',check.__name__,type(e).__name__)
            failed.append(check.__name__)
    if failed:
        raise SystemExit('Pending checks: '+', '.join(failed))
