"""Prepare Spore Run's unreleased US base price only.
Never replace existing custom territory prices, change availability, attach a
build, submit for review, enroll in an agreement or release the app.
"""
import time
from datetime import date
from decimal import Decimal
from internal_release import APP, BUNDLE, VERSION, AppleError, apple, one

APP_PATH = 'apps/' + APP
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


def point():
    points = apple(APP_PATH+'/appPricePoints', {'filter[territory]': 'USA', 'limit': 200})
    return one([p for p in points['data'] if Decimal(p['attributes']['customerPrice']) == USD],
               'US price point')['id']


def price_status(pid):
    try:
        sc = apple(APP_PATH+'/appPriceSchedule', {'include':'baseTerritory'})
    except AppleError as exc:
        if "HTTP 404 " not in str(exc):
            raise
        sc = {'data': None}
    if not sc['data']:
        return 'absent'
    base = sc['data'].get('relationships', {}).get('baseTerritory', {}).get('data') or {}
    print('Schedule base', base.get('id'))
    if base.get('id')!='USA':
        return 'custom'
    path = 'appPriceSchedules/'+sc['data']['id']+'/manualPrices'
    manual = optional(path, {'include':'appPricePoint,territory','limit':200})
    if manual['data'] is None:
        # An unpublished app can have a base territory without a price schedule.
        check=optional(APP_PATH+'/appPriceSchedule',{'include':'manualPrices,baseTerritory'})
        if not check['data']:
            return 'absent'
        return 'unknown'
    rows=manual['data']
    print('Manual price records',len(rows))
    if manual.get('links', {}).get('next') or len(rows)>1:
        return 'custom'
    if not rows:
        return 'absent'
    row=rows[0]
    pp=row['relationships']['appPricePoint']['data']['id']
    region=row['relationships']['territory']['data']['id']
    start=row['attributes'].get('startDate')
    if region=='USA' and pp==pid and not row['attributes'].get('endDate') and (
            not start or date.fromisoformat(start)<=date.today()):
        print('Verified Apple US base price USD 2.99')
        return 'confirmed'
    return 'existing'


def price():
    draft()
    pid = point()
    state = price_status(pid)
    print('Initial price state', state)
    if state == 'absent':
        local = '${price1}'
        body = {'data': {'type': 'appPriceSchedules', 'relationships': {
            'app': ref('apps', APP), 'baseTerritory': ref('territories', 'USA'),
            'manualPrices': {'data': [ref('appPrices', local)['data']]}}},
            'included': [{'type': 'appPrices', 'id': local, 'attributes': {'startDate': None},
                          'relationships': {'appPricePoint': ref('appPricePoints', pid)}}]}
        apple('appPriceSchedules', method='POST', data=body)
        print('Apple accepted the initial price schedule')
        for delay in (2, 6, 12, 20):
            time.sleep(delay)
            state=price_status(pid)
            if state=='confirmed':
                break
    print('US price 2.99', state)
    if state != 'confirmed':
        raise ValueError('Check schedule before continuing')


if __name__ == '__main__':
    try:
        price()
    except (AppleError,ValueError) as exc:
        raise SystemExit(str(exc))
