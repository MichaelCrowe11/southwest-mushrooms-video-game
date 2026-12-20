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
