"""Exercise the release packaging path without Apple credentials, signing or uploads."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import plistlib
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from Tools import ios_release as release


class CameraMetadata(unittest.TestCase):
    def test_conflicting_settings(self):
        config = (ROOT/'Config/DefaultEngine.ini').read_text()
        for source in ('', config + config, release.with_camera_description(config)):
            with self.assertRaisesRegex(ValueError, 'plist settings'):
                release.with_camera_description(source)

    def simulate(self, latest, expected, issue=None):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            ini = root/'Config/DefaultEngine.ini'
            ini.parent.mkdir()
            original = (ROOT/'Config/DefaultEngine.ini').read_bytes()
            ini.write_bytes(original)
            out = root/'output'
            out.mkdir()

            def fake_archive(args, cwd, check):
                self.assertEqual(cwd, root)
                self.assertTrue(check)
                self.assertIn('-skipcook', args)
                self.assertIn('-skipbuildclient', args)
                self.assertIn(f'CURRENT_PROJECT_VERSION={expected} ', args[-1])
                config = ini.read_text()
                self.assertEqual(config.count('AdditionalPlistData='), 1)
                body = config.split('AdditionalPlistData=')[1].splitlines()[0]
                self.assertEqual(body.count('<key>NSCameraUsageDescription</key>'), 1)
                info = plistlib.loads(('<plist version="1.0"><dict>'+body+'</dict></plist>').encode())
                camera = info['NSCameraUsageDescription']
                self.assertEqual(camera, release.CAMERA)
                self.assertIn('camera', camera.lower())
                if issue == 'archive':
                    raise RuntimeError('Simulated archive error')
                info.update(CFBundleIdentifier=release.BUNDLE, CFBundleExecutable='SporeRun',
                            CFBundleVersion=expected, CFBundleShortVersionString=release.VERSION,
                            DTPlatformName='iphoneos')
                if issue == 'missing':
                    del info['NSCameraUsageDescription']
                if issue == 'changed':
                    info['NSCameraUsageDescription'] = 'Incorrect camera notice'
                if issue == 'stale':
                    info['CFBundleVersion'] = '11'
                with ZipFile(out/'fixture.ipa', 'w') as archive:
                    prefix = 'Payload/SporeRun.app/'
                    archive.writestr(prefix+'Info.plist', plistlib.dumps(info, fmt=plistlib.FMT_BINARY))
                    for item in ('SporeRun', 'embedded.mobileprovision',
                                 '_CodeSignature/CodeResources', 'Content/game.pak'):
                        archive.writestr(prefix+item, b'fixture')

            with patch.object(release, 'select_profile', return_value=('mock', 'mock')), \
                 patch.object(release.subprocess, 'check_output', return_value=latest), \
                 patch.object(release.subprocess, 'run', side_effect=fake_archive), \
                 redirect_stdout(StringIO()):
                try:
                    result = release.package('mock', root, out, prepared=True)
                    self.assertEqual(result, out/'fixture.ipa')
                finally:
                    self.assertEqual(ini.read_bytes(), original)

    def test_valid_metadata_and_version(self):
        for latest, expected in [('10', '12'), ('11', '12'), ('12', '13')]:
            with self.subTest(latest=latest):
                self.simulate(latest, expected)

    def test_reject_incorrect_metadata(self):
        for issue, reason in [('missing', 'camera'), ('changed', 'camera'), ('stale', 'version')]:
            with self.subTest(issue=issue), self.assertRaisesRegex(ValueError, reason):
                self.simulate('11', '12', issue)

    def test_restore_after_archive_failure(self):
        with self.assertRaisesRegex(RuntimeError, 'Simulated archive error'):
            self.simulate('11', '12', 'archive')


if __name__ == '__main__':
    unittest.main()
