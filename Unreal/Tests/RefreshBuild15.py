from pathlib import Path
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'ci'))
from refresh_build15 import replacement, old

class Refresh(unittest.TestCase):
    def setUp(self):
        self.rev = 'ad'*20
        self.number = old.RUN+10
        repo = dict(id=old.REPO_ID)
        base = dict(id=self.number, head_sha=self.rev,head_branch=old.BRANCH)
        self.run = dict(base, run_attempt=1, repository=repo, head_repository=repo,
                        workflow_id=old.WORKFLOW,event='push',status='completed',conclusion='success')
        origin = dict(base,repository_id=old.REPO_ID,head_repository_id=old.REPO_ID)
        self.items = [dict(name='sporerun-'+kind+'-'+self.rev,id=i,workflow_run=origin,
                           expired=False,expires_at='2027-01-04T06:00:00Z',size_in_bytes=100,
                           digest='sha256:'+str(i)*64) for i,kind in enumerate(('shipping','cook'),1)]

    def check(self):
        return replacement(self.run,self.items,self.rev,self.number,1798800000)

    def test_new(self):
        self.assertEqual(self.check()[old.SOURCE],self.rev)

    def test_invalid(self):
        for obj,field,value in [(self.run,'head_branch','other'),(self.run,'run_attempt',2),
               (self.run,'conclusion','failure'),(self.items[1],'expired',True),
               (self.items[0],'expires_at','2026-12-30T01:00:00Z'),
               (self.items[1]['workflow_run'],'id',old.RUN),(self.items[0],'digest','bad')]:
            before=obj[field]
            obj[field]=value
            with self.assertRaises(ValueError):
                self.check()
            obj[field]=before
        self.items.pop()
        with self.assertRaises(ValueError):
            self.check()

if __name__=='__main__':
    unittest.main()
