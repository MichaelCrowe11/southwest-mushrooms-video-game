"""Prepare only unpublished Mother Network store text, rights and age rating.
All commercial settings are read-only. Never submit or associate a build.
"""
from internal_release import APP, BUNDLE, VERSION, AppleError, apple, one

APP_PATH = 'apps/' + APP
DECLARATION = 'DOES_NOT_USE_THIRD_PARTY_CONTENT'
COPY = {
    "description": "“If you hear my whistle twice, don’t answer.”\n\nThat’s what Pip told you at Copper Wash. Now a child is calling from deep below the valley. The rope is too short. Do you whistle back or lower a second rope?\n\nPlay as a mushroom courier in a 3D adventure through a valley that traded its memories for warmth. Travel from Dawn Refuge to Whisperfall, face the Echo Warden, and follow the glowing roots into the Mother Network.\n\nListen for the missing notes\n\nRecover eight memory shards across four regions. Stand still to hear a hidden call in the Mycelial Depths. Strike the bells of Sporewood Canopy in midair. Cool a path through the Ashen Kingdom before the heat returns.\n\nFind your fighting rhythm\n\nChain three hits, launch a jumping slam, or dash at the last flash of an attack to open an Echo Break counter. Spend skill points on the abilities you use most. Try Blue Oyster for a longer glide or Lion’s Mane for an extra heart against the Warden.\n\nDecide what the valley remembers\n\nEach seed holds part of a conversation. Your answers change what the characters tell you next and lead to four possible endings.\n\nPlay offline with local checkpoints. No account, ads, or in-app purchases.",
    "keywords": "mushroom,fantasy,adventure,action,explore,platformer,combat,puzzle,forest,offline,choices,story",
    "promotionalText": "Pip warned you never to answer the second whistle. Now it’s coming from below the waterfall, and the voice on the other end knows your name."
}
NOTES = "Use landscape orientation. No sign-in is required. Tap to skip the opening scene. In Copper Wash, move with the left control, attack on the right, and jump or dash through the warning flash. Tap Follow after winning.\n\nTo explore the new story, select Free Roam. Cross Whisperfall and defeat the Echo Warden in Lantern Grotto. Make the Heartseed choice, then use Pulse at the seed to enter the next region. Find two memory shards in each region. Pulse starts the memory and Pulse or Dash selects an answer. Use Skills for travel, upgrades and graphics settings.\n\nThe app saves on the device. The shipping game does not enable the experimental store or cloud services."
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



def update(obj, changes):
    kind, oid = obj['type'], obj['id']
    if kind not in ('appStoreVersionLocalizations', 'appStoreReviewDetails', 'ageRatingDeclarations'):
        raise ValueError('Unexpected object type')
    path = kind+'/'+oid
    def matches(item):
        return all(item['attributes'].get(k)==v for k,v in changes.items())
    if not matches(obj):
        body = ref(kind, oid)
        body['data']['attributes'] = changes
        apple(path, method='PATCH', data=body)
    if not matches(apple(path)['data']):
        raise ValueError('Readback mismatch')
    print('Verified',kind)


def copy():
    vid,_=draft()
    vpath='appStoreVersions/'+vid
    if apple(vpath+'/relationships/build')['data']:
        raise ValueError('Check attached build before changing text')
    loc=one([i for i in apple(vpath+'/appStoreVersionLocalizations')['data']
             if i['attributes']['locale']=='en-US'], 'en-US listing')
    review=apple(vpath+'/appStoreReviewDetail')['data']
    if (len(loc['attributes'].get('description') or '')!=621 and loc['attributes'].get('description')!=COPY['description']):
        raise ValueError('Description changed since inspection')
    if len(review['attributes'].get('notes') or '')!=294 and review['attributes'].get('notes')!=NOTES:
        raise ValueError('Notes changed since inspection')
    update(loc,COPY)
    update(review,{'notes':NOTES})


def rating():
    draft()
    r=apple(APP_PATH+'/appInfos',{'include':'ageRatingDeclaration'})
    obj=one([o for o in r['included'] if o['type']=='ageRatingDeclarations'],'age rating')
    flags='advertising ageAssurance gambling healthOrWellnessTopics lootBox messagingAndChat parentalControls unrestrictedWebAccess userGeneratedContent'.split()
    fields='alcoholTobaccoOrDrugUseOrReferences contests gamblingSimulated gunsOrOtherWeapons matureOrSuggestiveThemes medicalOrTreatmentInformation profanityOrCrudeHumor sexualContentOrNudity violenceRealistic'.split()
    values={**dict.fromkeys(flags,False), **dict.fromkeys(fields,'NONE'),
            'sexualContentGraphicAndNudity':'NONE', 'violenceRealisticProlongedGraphicOrSadistic':'NONE',
            'violenceCartoonOrFantasy':'FREQUENT', 'horrorOrFearThemes':'INFREQUENT'}
    for key in ('datingAndRelationships','sharedLocation','socialMedia','socialMediaAgeRestricted'):
        if key in obj['attributes']:
            values[key]=False
    if any(obj['attributes'].get(k) not in (None,v) for k,v in values.items()):
        raise ValueError('Existing rating answers need review')
    update(obj,values)
    print('Store rating',apple(APP_PATH+'/appInfos')['data'][0]['attributes'].get('appStoreAgeRating'))


def availability():
    res=optional(APP_PATH+'/appAvailabilityV2',{'include':'territoryAvailabilities'})
    rows=[x['attributes'] for x in res.get('included',[]) if x['type']=='territoryAvailabilities']
    print('Availability record',bool(res['data']),'included',len(rows),'available',sum(bool(x.get('available')) for x in rows))


def price_readonly():
    s=optional(APP_PATH+'/appPriceSchedule',{'include':'baseTerritory,manualPrices'})
    print('Pricing record',bool(s['data']))
    items=s.get('included',[])
    print('Manual prices',len([i for i in items if i['type']=='appPrices']))
    for i in items:
        if i['type']=='territories':
            print('Base territory',i['id'])
        elif i['type']=='appPrices':
            o=apple('appPrices/'+i['id'],{'include':'appPricePoint,territory'})
            print('Store price data',[(k['type'],k.get('attributes',{}).get('customerPrice') if k['type']=='appPricePoints' else k['id']) for k in o.get('included',[])])
if __name__ == '__main__':
    failed=[]
    for check in (rights,copy,rating,availability,price_readonly):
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
