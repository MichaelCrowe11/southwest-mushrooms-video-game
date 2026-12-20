"""BuildCookRun arguments and fail-closed checks for a staged iOS app."""
from pathlib import Path
import plistlib
from zipfile import ZipFile

BUNDLE='com.crowelogic.sporerun'

def command(engine,project,out,config='Development',distribution=False):
    if config not in ('Development','Shipping'):
        raise ValueError('Unsupported iOS client config: '+config)
    args=[str(Path(engine)/'Build/BatchFiles/RunUAT.sh'),'BuildCookRun',
            '-project='+str(project),'-platform=IOS','-clientconfig='+config,
            '-map=/Engine/Maps/Entry','-noP4','-unattended','-build','-cook',
            '-stage','-pak','-package','-archive','-archivedirectory='+str(out)]
    if distribution:
        if config!='Shipping':
            raise ValueError('Distribution packaging requires the Shipping config')
        args.append('-distribution')
    return args

def check_app(info,names):
    if info.get('CFBundleIdentifier')!=BUNDLE:
        raise ValueError('Unexpected iOS bundle identifier')
    if info.get('DTPlatformName')!='iphoneos':
        raise ValueError('Build is not for a physical iOS device')
    if not info.get('CFBundleExecutable') or info['CFBundleExecutable'] not in names:
        raise ValueError('Missing app executable')
    if not any(s.endswith(('.pak','.utoc')) for s in names):
        raise ValueError('Missing cooked game data')
    if '_CodeSignature/CodeResources' not in names or 'embedded.mobileprovision' not in names:
        raise ValueError('Missing development signature or provisioning profile')

def verify(folder):
    root=Path(folder)
    for candidate in root.rglob('*.ipa'):
        with ZipFile(candidate) as archive:
            for item in archive.namelist():
                if item.startswith('Payload/') and item.count('/')==2 and item.endswith('.app/Info.plist'):
                    prefix=item[:-len('Info.plist')]
                    check_app(plistlib.loads(archive.read(item)),{v[len(prefix):] for v in archive.namelist() if v.startswith(prefix)})
                    return candidate
    for app in root.rglob('*.app'):
        if (app/'Info.plist').is_file():
            check_app(plistlib.loads((app/'Info.plist').read_bytes()),{p.relative_to(app).as_posix() for p in app.rglob('*') if p.is_file()})
            return app
    raise ValueError('No archived device .app or .ipa found')
