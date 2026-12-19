"""Install a verified UE development archive on one explicitly selected iPhone."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile
import plistlib
import subprocess
from .ios_package import BUNDLE, check_app


def device_command(device, *args):
    if not device.strip() or device.startswith('-'):
        raise ValueError('Specify a paired iPhone by device name or identifier')
    return ['xcrun', 'devicectl', 'device', *args, '--device', device]


def preflight(device):
    subprocess.run(device_command(device, 'info', 'details'),
                   check=True, stdout=subprocess.DEVNULL, timeout=60)


def install(package, device, run=subprocess.run):
    package = Path(package).resolve()
    install_args = device_command(device, 'install', 'app')
    launch_args = device_command(device, 'process', 'launch')
    with TemporaryDirectory() as tmp:
        if package.suffix == '.ipa':
            with ZipFile(package) as archive:
                apps = [n for n in archive.namelist() if n.startswith('Payload/')
                        and n.count('/') == 2 and n.endswith('.app/Info.plist')]
                if len(apps) != 1 or '..' in Path(apps[0]).parts:
                    raise ValueError('Expected one top-level iPhone app')
                archive.extractall(tmp)
                app = (Path(tmp) / apps[0]).parent
        elif package.suffix == '.app':
            app = package
        else:
            raise ValueError('Expected an app bundle or IPA')
        info = plistlib.loads((app / 'Info.plist').read_bytes())
        check_app(info, {p.relative_to(app).as_posix() for p in app.rglob('*') if p.is_file()})
        executable = info['CFBundleExecutable']
        if Path(executable).name != executable:
            raise ValueError('Invalid bundle executable name')
        run(['xcrun', 'lipo', str(app / executable), '-verify_arch', 'arm64'], check=True)
        run(['codesign', '--verify', '--deep', '--strict', str(app)], check=True)
        run([*install_args, str(app)], check=True, timeout=300)
        run([*launch_args, BUNDLE], check=True, timeout=90)
