import json
from pathlib import Path
import tempfile
import unittest
from zipfile import ZipFile
from export_screenshot_gallery import export, png, FRAME_BYTES
from png_image import decode_png

class ScreenshotGalleryTests(unittest.TestCase):
    def test_rgb565_and_provenance(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            raw=b"\x1f\x00\xe0\x07\x00\xf8" + bytes(FRAME_BYTES-6)
            name="jk-shot250-S01-M511-1.rgb565"
            (root/name).write_bytes(raw)
            (root/"gallery-provenance.txt").write_text("commit="+("a"*40)+"\nrelease=0.96.0\nplatform=PSP_target_unverified\nrun_id=test\n")
            out=root/"gallery.zip"
            export(root,out,[("gameplay",name)])
            with ZipFile(out) as z:
                self.assertIsNone(z.testzip())
                self.assertEqual(json.loads(z.read("PROVENANCE.json"))["capture"]["release"],"0.96.0")
                image=root/"frame.png"
                image.write_bytes(z.read("gameplay.png"))
                self.assertEqual(decode_png(image,(480,272))[4][:12],bytes([0,0,255,255,0,255,0,255,255,0,0,255]))
            with self.assertRaises(ValueError):
                export(root,root/"bad.zip",[("../escape",name)])
            with self.assertRaises(ValueError):png(raw[:-1])
            self.assertFalse((root/"bad.zip").exists())
