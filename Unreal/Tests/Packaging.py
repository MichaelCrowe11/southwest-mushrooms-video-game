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
