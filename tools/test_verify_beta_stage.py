import json
from pathlib import Path
import tempfile
import unittest
import zlib
import struct
from zipfile import ZipFile
from embed_xmb import embed
from test_pbp_identity import pbp
from verify_beta_stage import check, REQUIRED, CONFIGS, SIZES, digest

def png(w,h):
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+
            chunk(b"IDAT",zlib.compress((b"\0"*(1+w*3))*h))+chunk(b"IEND",b""))

class BetaPreflightTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        self.stage=self.root/"game"
        self.data=self.stage/"data"
        self.data.mkdir(parents=True)
        self.commit="a"*40
        raw=pbp("JumpKinglet","00.90",("0.90.0",))
        self.eboot=self.stage/"EBOOT.PBP"
        self.eboot.write_bytes(embed(raw,png(144,80),png(480,272)))
        for name in REQUIRED:
            content=CONFIGS[name].encode() if name in CONFIGS else b"0"*SIZES.get(name,16)
            (self.data/name).write_bytes(content)
    def verify(self, baseline=None):
        return check(self.stage,"0.90.0",self.commit,baseline)
    def test_valid(self):
        self.assertEqual(self.verify()["status"],"structural_pass_not_hardware_certified")
    def test_missing(self):
        (self.data/"campaign-4-zone-23.jka").unlink()
        with self.assertRaises(ValueError):self.verify()
    def test_diagnostic_marker(self):
        (self.data/"diagnostic250.txt").write_text("focused")
        with self.assertRaises(ValueError):self.verify()
    def test_gallery_marker_rejected(self):
        (self.data/"gallery-capture.txt").write_text("1")
        with self.assertRaises(ValueError):self.verify()
    def test_bad_runtime(self):
        (self.data/"perf212-mode.txt").write_text("159")
        with self.assertRaises(ValueError):self.verify()
    def test_same_resources(self):
        report=self.root/"report.zip"
        records=[{"path":"data/"+p.name,"bytes":p.stat().st_size,"sha256":digest(p)} for p in self.data.iterdir()]
        with ZipFile(report,"w") as z:
            z.writestr("run-metadata.txt","suite=IntegratedAudit\nrecovery_only=0\ncommit="+self.commit+"\nrun_id=test\n")
            z.writestr("jk-diag254-done.txt","exit")
            z.writestr("jk-diag287-beta-data.json",json.dumps(records))
        self.assertIsNotNone(self.verify(report)["baseline"])
        (self.data/"reference253.bin").write_bytes(b"changed")
        with self.assertRaises(ValueError):self.verify(report)

if __name__=="__main__":
    unittest.main()
