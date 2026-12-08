import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from zipfile import ZipFile

from test_pbp_identity import pbp

TOOL = Path(__file__).with_name("package_psp.py")

class PackageTests(unittest.TestCase):
    def test_reproducible_source_only_zip(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            raw = root / "input.pbp"
            raw.write_bytes(pbp(version="01.00", markers=("1.0.0",)))
            a, b = root / "a.zip", root / "b.zip"
            for dest in (a, b):
                subprocess.run([sys.executable, str(TOOL), str(raw), str(dest)], check=True)
            self.assertEqual(a.read_bytes(), b.read_bytes())
            with ZipFile(a) as z:
                self.assertEqual(z.read("PSP/GAME/JUMPKINGLET/EBOOT.PBP"), raw.read_bytes())
                self.assertIn("docs/BUILD.md", z.namelist())
                for line in z.read("SHA256SUMS").decode().splitlines():
                    digest, name = line.split("  ", 1)
                    self.assertEqual(digest, hashlib.sha256(z.read(name)).hexdigest())
            result = subprocess.run([sys.executable, str(TOOL), str(raw), str(a)], capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(a.read_bytes(), b.read_bytes())

    def test_reject_diagnostic(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            raw, out = root / "diag.pbp", root / "out.zip"
            raw.write_bytes(pbp("JK1000 BENCH", "01.00", ("1.0.0",)))
            result = subprocess.run([sys.executable, str(TOOL), str(raw), str(out)], capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse(out.exists())

    def test_reject_stale_or_missing_native_identity(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            raw, out = root / "input.pbp", root / "out.zip"
            for payload in (pbp(), pbp(version="01.00", markers=()),
                            pbp(version="01.00", markers=("1.0.1",))):
                with self.subTest(payload=payload):
                    raw.write_bytes(payload)
                    result = subprocess.run([sys.executable, str(TOOL), str(raw), str(out)], capture_output=True)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertFalse(out.exists())

if __name__ == "__main__":
    unittest.main()
