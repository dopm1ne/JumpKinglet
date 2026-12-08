import random
import tempfile
from pathlib import Path
import struct
import unittest
from prepare_packed93 import BLOCK,TILE,encode_block,decode_block,encode,decode,checksum,prepare

class PackedTests(unittest.TestCase):
    def test_blocks(self):
        rng=random.Random(93)
        for raw in (bytes(BLOCK),bytes(range(64))*256,rng.randbytes(BLOCK),b"x"*64+b"y"*64+b"x"*64):
            self.assertEqual(decode_block(encode_block(raw),len(raw)),raw)
        self.assertLess(len(encode_block(bytes(BLOCK))),400)
        self.assertEqual(checksum(bytes([1,2,3])),0x56cf37ab)
    def test_corrupt(self):
        for raw in (b"\x01\x00",b"\x80",b"\x00",b"\x01\xff"):
            with self.assertRaises(ValueError):decode_block(raw,64)
    def test_sidecar(self):
        length=2*512*384*2
        source=struct.pack("<4sIII",b"JK19",14,1,length)+bytes(512-16)+bytes(length)
        packed=encode(source,14)
        self.assertEqual(decode(packed,14),source)
        for broken in (packed[:-1],packed+b"x",packed[:520]+bytes([packed[520]^1])+packed[521:]):
            with self.assertRaises(ValueError):decode(broken,14)
        with self.assertRaises(ValueError):decode(packed,15)

    def test_reuse_and_repair(self):
        with tempfile.TemporaryDirectory() as tmp:
            data=Path(tmp)
            source=data/"parallax19-14.bin"
            target=data/"parallax93-14.bin"
            length=2*512*384*2
            raw=struct.pack("<4sIII",b"JK19",14,1,length)+bytes(512-16)+bytes(length)
            source.write_bytes(raw)
            self.assertFalse(prepare(data)["screens"][0]["reused"])
            first=target.read_bytes()
            self.assertTrue(prepare(data)["screens"][0]["reused"])
            target.write_bytes(first[:-1])
            self.assertFalse(prepare(data)["screens"][0]["reused"])
            self.assertEqual(target.read_bytes(),first)
            source.write_bytes(raw[:-64]+b"x"*64)
            self.assertFalse(prepare(data)["screens"][0]["reused"])
            self.assertEqual(decode(target.read_bytes(),14),source.read_bytes())
            source.unlink()
            self.assertFalse(prepare(data)["screens"])
            self.assertFalse(target.exists())
