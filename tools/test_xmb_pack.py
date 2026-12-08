import io
import struct
import tempfile
import unittest
import wave
import zipfile
import zlib
from pathlib import Path

from embed_xmb import archive_assets,embed,sections,sound_info,validate_png
from prepare_xmb_preview import extract
from test_pbp_identity import pbp

def chunk(k,p):
    return struct.pack(">I",len(p))+k+p+struct.pack(">I",zlib.crc32(k+p)&0xffffffff)

def png(w,h):
    return b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(bytes(h*(1+3*w))))+chunk(b"IEND",b"")

def at3(samples=1024,tag=0x270):
    def c(k,b):return k+struct.pack("<I",len(b))+b+(b"\0" if len(b)&1 else b"")
    fmt=struct.pack("<HHIIHHH",tag,2,44100,8250,192,0,0)
    body=b"WAVE"+c(b"fmt ",fmt)+c(b"fact",struct.pack("<I",samples))+c(b"data",bytes(192))
    return b"RIFF"+struct.pack("<I",len(body))+body

class XmbTests(unittest.TestCase):
    def test_pack_preserves_executable(self):
        raw=pbp()
        pic,icon=png(480,272),png(144,80)
        out=embed(raw,icon,pic,at3())
        self.assertEqual(sections(out)[6],sections(raw)[6])
        self.assertEqual(sections(out)[5],at3())
        self.assertEqual(sections(embed(out,icon,pic))[5],at3())
    def test_reject_audio(self):
        for sound in (b"RIFF",at3(1025),at3(tag=1),at3()[:-1],bytes(500001)):
            with self.subTest(size=len(sound)),self.assertRaises(ValueError):sound_info(sound)
    def test_dimensions_and_crc(self):
        self.assertEqual(validate_png(png(144,80),(144,80)),png(144,80))
        for raw in (png(80,144),png(144,80)[:-1]):
            with self.assertRaises(ValueError):validate_png(raw,(144,80))
    def test_reject_crc_valid_bad_inflation(self):
        head=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",144,80,8,2,0,0,0))
        for payload in (b"invalid zlib",zlib.compress(bytes(1)),zlib.compress(bytes(1000000)),zlib.compress(bytes([5])+bytes(80*(1+144*3)-1))):
            with self.subTest(payload_length=len(payload)),self.assertRaises(ValueError):
                validate_png(head+chunk(b"IDAT",payload)+chunk(b"IEND",b""),(144,80))
    def test_zip_duplicate_and_audio(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"x.zip"
            with zipfile.ZipFile(p,"w") as z:
                z.writestr("ICON0.PNG",png(144,80));z.writestr("PIC1.PNG",png(480,272));z.writestr("SND0.AT3",at3())
            self.assertEqual(archive_assets(p)[2],at3())
            import warnings
            with warnings.catch_warnings():
                warnings.simplefilter("ignore",UserWarning)
                with zipfile.ZipFile(p,"a") as z:z.writestr("SND0.AT3",at3())
            with self.assertRaises(ValueError):archive_assets(p)
    def test_zip_allowlist(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"x.zip"
            with zipfile.ZipFile(p,"w") as z:
                z.writestr("ICON0.PNG",png(144,80));z.writestr("PIC1.PNG",png(480,272))
            self.assertIsNone(archive_assets(p)[2])
            with zipfile.ZipFile(p,"a") as z:z.writestr("../outside",b"x")
            with self.assertRaises(ValueError):archive_assets(p)
    def test_pcm_preview(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);src=p/"menu13.music.pcm";src.write_bytes(bytes(44100*4*2))
            out=p/"preview.wav";r=extract(p,out,1)
            self.assertEqual(r["frames"],44100)
            with wave.open(str(out)) as w:self.assertEqual((w.getnchannels(),w.getnframes()),(2,44100))
            with self.assertRaises(FileExistsError):extract(p,out,1)
    def test_jka_preview(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);src=p/"menu13.music.jka";src.write_bytes(struct.pack("<4sIII",b"JKAD",1,44100,1000)+bytes(2056))
            out=p/"preview.wav";self.assertEqual(extract(p,out,1)["frames"],1000)
            with wave.open(str(out)) as w:self.assertEqual(w.readframes(1000),bytes(4000))

if __name__=="__main__":unittest.main()
