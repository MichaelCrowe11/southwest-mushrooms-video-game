"""Offline release guard tests. No secrets, signing or live Apple calls."""
import plistlib
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from zipfile import ZipFile
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from ci import internal_release as tf, mother_run as source


class Delivery(unittest.TestCase):
    def test_source(self):
        run = dict(id=source.RUN, workflow_id=source.WORKFLOW, event='push', head_branch=source.BRANCH,
                   head_sha=source.SOURCE, repository=dict(id=source.REPO_ID), head_repository=dict(id=source.REPO_ID),
                   status='completed', conclusion='success')
        files = [dict(name='sporerun-'+kind+'-'+source.SOURCE, id=i, expired=False, size_in_bytes=12,
                      digest='sha256:'+'f'*64, workflow_run=dict(id=source.RUN, head_sha=source.SOURCE,
                      repository_id=source.REPO_ID,head_repository_id=source.REPO_ID))
                 for i,kind in enumerate(('cook','shipping'))]
        self.assertEqual(set(source.validate(run, files)), {'cook','shipping'})
        for change in (dict(head_sha='other'),dict(event='pull_request'),dict(conclusion='failure'),
                       dict(status='in_progress'),dict(id=1),dict(head_repository={'id':0})):
            with self.assertRaises(ValueError):
                source.validate({**run,**change},files)
        for bad in (files[:1], files+files[:1], [files[0],dict(files[1],expired=True)],
                    [files[0],dict(files[1],digest='')]):
            with self.assertRaises(ValueError):
                source.validate(run,bad)

    def test_pinned_pair(self):
        outputs = {
            'cook': dict(id=17828056842, digest='sha256:9bb761969fedcdbaa55727785b9d97f89f4dd4a33218d5d26b47bc27e1bec4ea'),
            'shipping': dict(id=17825537633, digest='sha256:67e1085a2448f937c4a85270f3e20c14238488609595f9f67cf881a56bfb5c6f'),
        }
        with patch.object(source,'api',return_value={'artifacts':[]}), patch.object(source,'validate',return_value=outputs):
            self.assertEqual(source.ready(), outputs)
            for name in outputs:
                with patch.dict(outputs[name], digest='sha256:'+'0'*64):
                    with self.assertRaises(ValueError):
                        source.ready()
                with patch.dict(outputs[name], id=1):
                    with self.assertRaises(ValueError):
                        source.ready()

    def test_ipa(self):
        with TemporaryDirectory() as d:
            path = Path(d)/'game.ipa'
            for build, bundle, accept in [('12',tf.BUNDLE,True),('18',tf.BUNDLE,True),
                                          ('11',tf.BUNDLE,False),('18','different',False)]:
                info=dict(CFBundleIdentifier=bundle,CFBundleVersion=build,CFBundleShortVersionString=tf.VERSION,
                          NSCameraUsageDescription='fixture',DTPlatformName='iphoneos')
                with ZipFile(path,'w') as z:
                    z.writestr('Payload/Spore.app/Info.plist',plistlib.dumps(info))
                if accept:
                    self.assertEqual(tf.number_from_ipa(path),build)
                else:
                    with self.assertRaises(ValueError):
                        tf.number_from_ipa(path)

    def test_duplicate_upload(self):
        upload = {'attributes':dict(platform='IOS',cfBundleShortVersionString=tf.VERSION,cfBundleVersion='17')}
        with patch.object(tf,'apple',return_value={'data':[upload]}):
            with self.assertRaises(ValueError):
                tf.check_uploads('17')
            tf.check_uploads('18')

    def test_processed(self):
        def response(state):
            return dict(included=[dict(id='v',type='preReleaseVersions',attributes=dict(version=tf.VERSION,platform='IOS'))],
                        data=[dict(id='unique', attributes=dict(version='15',processingState=state,expired=False),
                                   relationships=dict(preReleaseVersion=dict(data=dict(id='v'))))])
        with patch.object(tf,'apple',side_effect=[response('PROCESSING'),response('VALID'),response('INVALID')]), patch.object(tf.time,'sleep'):
            self.assertEqual(tf.verify_build('15'),'unique')
            with self.assertRaises(ValueError):
                tf.verify_build('15')

    def test_group(self):
        group=dict(id=tf.GROUP_ID,attributes=dict(name=tf.GROUP,isInternalGroup=True))
        empty=dict(data=[])
        found=dict(data=[dict(id='selected')])
        with patch.object(tf.time,'sleep'), patch.object(tf,'apple',side_effect=[dict(data=[group]), empty, {}, found, empty]) as calls:
            tf.group_access('selected','15')
            writes=[call for call in calls.call_args_list if call.kwargs.get('method')=='POST']
            self.assertEqual(len(writes),1)
            self.assertEqual(writes[0].args[0], 'betaGroups/'+tf.GROUP_ID+'/relationships/builds')
            self.assertEqual(writes[0].kwargs['data']['data'],[dict(id='selected',type='builds')])
        group['attributes']['isInternalGroup']=False
        with patch.object(tf,'apple',return_value=dict(data=[group])) as calls, self.assertRaises(ValueError):
            tf.group_access('selected','15')
        self.assertEqual(calls.call_count,1)

if __name__=='__main__':
    unittest.main()
