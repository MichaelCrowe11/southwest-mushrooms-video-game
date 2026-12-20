from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
import sys,plistlib
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from Tools.ios_package import check_app,verify,command,BUNDLE
info={'CFBundleIdentifier':BUNDLE,'DTPlatformName':'iphoneos','CFBundleExecutable':'SporeRun'}
names={'SporeRun','Content/Paks/SporeRun-IOS.pak','_CodeSignature/CodeResources','embedded.mobileprovision'}
def reject(metadata,files):
    try:check_app(metadata,files)
    except ValueError:return
    raise AssertionError('accepted invalid archive')
for s in names:reject(info,names-{s})
reject(dict(info,DTPlatformName='iphonesimulator'),names)
reject(dict(info,CFBundleIdentifier='other'),names)
with TemporaryDirectory() as tmp:
    root=Path(tmp)
    args=command('/UE/Engine','/path with space/SporeRun.uproject',root)
    assert '-platform=IOS' in args and '-package' in args and '-project=/path with space/SporeRun.uproject' in args
    shipping=command('/UE/Engine','/path with space/SporeRun.uproject',root,config='Shipping',distribution=True)
    assert shipping[0]=='/UE/Engine/Build/BatchFiles/RunUAT.sh'
    assert '-distribution' in shipping and '-clientconfig=Shipping' in shipping
    app=root/'Payload'/'SporeRun.app'
    app.mkdir(parents=True)
    (app/'Info.plist').write_bytes(plistlib.dumps(info))
    for s in names:
        p=app/s
        p.parent.mkdir(exist_ok=True,parents=True)
        p.touch()
    assert verify(root)==app
    file=root/'SporeRun.ipa'
    with ZipFile(file,'w') as z:
        for p in app.rglob('*'):z.write(p,p.relative_to(root))
    assert verify(root)==file
print('Packaging checks passed using synthetic app and IPA fixtures')

from Tools.ios_device import install,device_command
import subprocess
with TemporaryDirectory() as tmp:
    root=Path(tmp)
    app=root/'Payload'/'SporeRun.app'
    app.mkdir(parents=True)
    (app/'Info.plist').write_bytes(plistlib.dumps(info))
    for s in names:
        p=app/s
        p.parent.mkdir(exist_ok=True,parents=True)
        p.touch()
    file=root/'SporeRun.ipa'
    with ZipFile(file,'w') as z:
        for p in app.rglob('*'):
            if p.is_file():z.write(p,p.relative_to(root))
    for package in (app,file):
        calls=[]
        def capture(args,**kwargs):
            assert kwargs['check']
            calls.append(args)
            if 'install' in args:assert Path(args[-1]).is_dir()
        install(package,'Test Phone',capture)
        assert [cmd[1] for cmd in calls]==['lipo','--verify','devicectl','devicectl']
        assert calls[-2][3:7]==['install','app','--device','Test Phone']
        assert calls[-1][3:]==['process','launch','--device','Test Phone',BUNDLE]
        calls=[]
        def refuse(args,**kwargs):
            capture(args,**kwargs)
            if args[0]=='codesign':raise subprocess.CalledProcessError(1,args)
        try:install(package,'Test Phone',refuse)
        except subprocess.CalledProcessError:pass
        else:raise AssertionError('signature failure ignored')
        assert len(calls)==2
    for device in ('','  ','--help'):
        try:device_command(device,'info','details')
        except ValueError:pass
        else:raise AssertionError('invalid device selector accepted')
print('Mocked app and IPA device deployments passed, including signature rejection')

# Test export-only behavior with a synthetic Xcode archive and a mock exporter.
from Tools.ios_release import export_ipa, profile_identity, next_build
from datetime import datetime
now=datetime(2026,12,20)
team='Q1W2E3R4T5'
uuid='10000000-0000-0000-0000-000000000001'
prov=dict(TeamIdentifier=[team],ApplicationIdentifierPrefix=[team],Platform=['iOS'],
          ExpirationDate=datetime(2027,1,1),UUID=uuid,
          Entitlements={'get-task-allow':False,'application-identifier':team+'.'+BUNDLE})
assert profile_identity(prov,now)==(team,uuid)
for bad in [dict(prov,ProvisionedDevices=['test']),dict(prov,ExpirationDate=now),
            dict(prov,ProvisionsAllDevices=True),dict(prov,ApplicationIdentifierPrefix=['OTHER'])]:
    assert profile_identity(bad,now) is None
assert next_build('10.0.1')=='11'
with TemporaryDirectory() as d:
    base=Path(d)
    arc=base/'Spore Run.xcarchive'
    arc.mkdir()
    (arc/'Info.plist').write_bytes(plistlib.dumps(dict(ApplicationProperties=dict(
        CFBundleIdentifier=BUNDLE,CFBundleShortVersionString='1.0.0',CFBundleVersion='11'))))
    def mock_export(argv,check):
        assert check and argv[:2]==['xcodebuild','-exportArchive']
        options=plistlib.loads(Path(argv[argv.index('-exportOptionsPlist')+1]).read_bytes())
        assert options['provisioningProfiles']=={BUNDLE:uuid}
        assert options['method']=='app-store-connect' and options['destination']=='export'
        dest=Path(argv[argv.index('-exportPath')+1])
        dest.mkdir()
        with ZipFile(dest/'SporeRun.ipa','w') as archive:
            prefix='Payload/SporeRun.app/'
            archive.writestr(prefix+'Info.plist',plistlib.dumps(info))
            for n in names:archive.writestr(prefix+n,b'x')
    try:export_ipa(base,team,uuid,'12',mock_export)
    except ValueError:pass
    else:raise AssertionError('wrong archive build was exported')
    assert export_ipa(base,team,uuid,'11',mock_export).is_file()
print('Mock Xcode export, profile selection and build-number checks passed')

# Only restore files beneath the expected cooked and Shipping roots.
import io,tarfile
from ci.restore_release import unpack
def fixture(name,kind=tarfile.REGTYPE):
    stream=io.BytesIO()
    with tarfile.open(fileobj=stream,mode='w:gz') as tar:
        item=tarfile.TarInfo(name)
        item.type=kind
        item.size=1
        tar.addfile(item,io.BytesIO(b'X'))
    stream.seek(0)
    return stream
with TemporaryDirectory() as d:
    folder=Path(d)
    for name,kind in [('Unreal/Saved/Cooked/IOS/../../wrong',tarfile.REGTYPE),
                      ('Unreal/Binaries/IOS/SporeRun',tarfile.REGTYPE),
                      ('Unreal/Saved/Cooked/IOS/link',tarfile.SYMTYPE)]:
        try:unpack(fixture(name,kind),'cook',folder)
        except ValueError:pass
        else:raise AssertionError('accepted wrong output tree')
    assert unpack(fixture('Unreal/Saved/Cooked/IOS/map.umap'),'cook',folder)==1
    assert unpack(fixture('Unreal/Binaries/IOS/SporeRun-IOS-Shipping'),'shipping',folder)==1
print('Separate cook and shipping archive restore checks passed')
