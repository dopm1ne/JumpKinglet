import tempfile
import unittest
from pathlib import Path
from audit_sdk import audit

class SdkTests(unittest.TestCase):
    def test_inventory_and_syntax(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root/"one.py").write_text("import json\n", encoding="utf-8")
            m = {"schema":1,"tools":{"one.py":"authoring"},"external_imports":[]}
            self.assertEqual(audit(root,m)["count"],1)
            (root/"extra.py").write_text("",encoding="utf-8")
            with self.assertRaises(ValueError):
                audit(root,m)

    def test_unknown_dependency(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root/"one.py").write_text("import unknown_dependency_123\n",encoding="utf-8")
            with self.assertRaises(ValueError):
                audit(root,{"schema":1,"tools":{"one.py":"authoring"},"external_imports":[]})

    def test_syntax_is_checked_without_execution(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            p = root/"one.py"
            m = {"schema":1,"tools":{"one.py":"test"},"external_imports":[]}
            p.write_text("raise RuntimeError('must not execute')\n",encoding="utf-8")
            self.assertEqual(audit(root,m)["count"],1)
            p.write_text("def broken(\n",encoding="utf-8")
            with self.assertRaises(SyntaxError):
                audit(root,m)

if __name__ == "__main__":
    unittest.main()
