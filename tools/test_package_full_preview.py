import json
from pathlib import Path
import tempfile
import unittest
from zipfile import ZipFile

from package_full_preview import package, digest, REQUIRED, PREFIX
from test_pbp_identity import pbp

class FullPreviewTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        self.commit="a"*40
        self.run="20261203-144136-074"
        self.stage=self.root/self.run/"BETA-CANDIDATE"/"PSP"/"GAME"/"JumpKinglet"
        (self.stage/"data").mkdir(parents=True)
        self.eboot=self.stage/"EBOOT.PBP"
        self.eboot.write_bytes(pbp("JumpKinglet","00.30",("0.30.0",)))
        self.entries=[]
        for name in sorted(REQUIRED):
            path=self.stage/"data"/name
            path.write_bytes(name.encode())
            self.entries.append({"path":"data\\"+name,"bytes":path.stat().st_size,"sha256":digest(path)})
        (self.stage/"private-save.sav").write_bytes(b"never include")
        self.report=self.root/"report.zip"
        self.out=self.root/"output"

    def report_zip(self, recovery=0, done=True):
        with ZipFile(self.report,"w") as z:
            z.writestr("run-metadata.txt",f"commit={self.commit}\nrun_id={self.run}\nrelease=0.30.0\nsuite=IntegratedAudit\nrecovery_only={recovery}\n")
            z.writestr("jk-diag287-beta-package.txt",f"commit={self.commit}\ncandidate_pbp_sha256={digest(self.eboot)}\nJK_DEV_TOOLS=OFF\nJK_EMBED_DEMO=OFF\n")
            z.writestr("jk-diag287-beta-data.json",json.dumps(self.entries))
            if done:z.writestr("jk-diag254-done.txt","done")

    def test_full(self):
        self.report_zip()
        archive,checksum=package(self.report,self.root,self.out)
        self.assertEqual(checksum.read_text().split()[0],digest(archive))
        with ZipFile(archive) as z:
            self.assertEqual(z.read(PREFIX+"EBOOT.PBP"),self.eboot.read_bytes())
            self.assertEqual(len(z.namelist()),len(REQUIRED)+3)
            self.assertNotIn(PREFIX+"private-save.sav",z.namelist())
            self.assertIn(self.commit,z.read("BUILD-PROVENANCE.txt").decode())

    def test_modified_resource(self):
        self.report_zip()
        (self.stage/"data"/"campaign-4.pack").write_bytes(b"changed")
        with self.assertRaises(ValueError):package(self.report,self.root,self.out)

    def test_traversal(self):
        self.entries[0]["path"]="data/../secret.txt"
        self.report_zip()
        with self.assertRaises(ValueError):package(self.report,self.root,self.out)

    def test_incomplete(self):
        for recovery,done in [(1,True),(0,False)]:
            self.report_zip(recovery,done)
            with self.assertRaises(ValueError):package(self.report,self.root,self.out)

if __name__=="__main__":
    unittest.main()
