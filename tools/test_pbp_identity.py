import struct
import unittest

from pbp_info import identity, metadata, release, verify, verify_production


def pbp(title="JumpKinglet", version="00.26", markers=("0.26.0",), extra_executable=b""):
    keys = b"TITLE\0APP_VER\0"
    strings = [title.encode()+b"\0", version.encode()+b"\0"]
    entries = b"".join(struct.pack("<HHIII", key, 0x204, len(value), len(value), location)
                       for key, value, location in zip((0, 6), strings, (0, len(strings[0]))))
    sfo = struct.pack("<4s4I", b"\0PSF", 0x101, 52, 52+len(keys), 2)+entries+keys+b"".join(strings)
    executable = b"\x7fELF"+b"".join(b"JUMPKINGLET_RELEASE="+s.encode()+b"\0" for s in markers)
    sections = [sfo, b"", b"", b"", b"", b"", executable + extra_executable, b""]
    offsets = []
    pos = 40
    for section in sections:
        offsets.append(pos)
        pos += len(section)
    return b"\0PBP"+struct.pack("<I8I", 0x10000, *offsets)+b"".join(sections)


class IdentityTests(unittest.TestCase):
    def test_production_scan_uses_executable_region(self):
        production = pbp(version="01.00", markers=("1.0.0",))
        self.assertEqual(verify_production(production, "1.0.0")["app_ver"], "01.00")
        diagnostic_panel = pbp(version="01.00", markers=("1.0.0",),
                               extra_executable=b"DEVELOPER - TEST SAVE\0")
        with self.assertRaisesRegex(ValueError, "developer feature"):
            verify_production(diagnostic_panel, "1.0.0")

    def test_production(self):
        raw = pbp()
        self.assertEqual(metadata(raw), "00.26")
        self.assertEqual(release(raw), "0.26.0")
        self.assertEqual(verify(raw, "0.26.0", "JumpKinglet")["app_ver"], "00.26")

    def test_diagnostic_not_production(self):
        raw = pbp("JK260 BENCH")
        self.assertEqual(identity(raw), ("JK260 BENCH", "00.26"))
        verify(raw, "0.26.0", "JK260 BENCH")
        with self.assertRaises(ValueError):
            verify(raw, "0.26.0", "JumpKinglet")

    def test_current_candidate(self):
        for title in ("JumpKinglet", "JK261 BENCH"):
            raw = pbp(title, "00.26", ("0.26.1",))
            self.assertEqual(verify(raw, "0.26.1", title)["release"], "0.26.1")
            with self.assertRaises(ValueError):
                verify(raw, "0.26.0", title)

    def test_layered_candidate(self):
        for title in ("JumpKinglet", "JK270 BENCH"):
            raw = pbp(title, "00.27", ("0.27.0",))
            self.assertEqual(verify(raw, "0.27.0", title)["release"], "0.27.0")
            with self.assertRaises(ValueError):
                verify(raw, "0.26.1", title)

    def test_developer_center_candidate(self):
        for title in ("JumpKinglet", "JK280 BENCH"):
            raw = pbp(title, "00.28", ("0.28.0",))
            self.assertEqual(verify(raw, "0.28.0", title)["release"], "0.28.0")
            with self.assertRaises(ValueError):
                verify(raw, "0.27.0", title)

    def test_engine_consolidation_candidate(self):
        for title in ("JumpKinglet", "JK290 BENCH"):
            raw = pbp(title, "00.29", ("0.29.0",))
            self.assertEqual(verify(raw, "0.29.0", title)["release"], "0.29.0")
            with self.assertRaises(ValueError):
                verify(raw, "0.28.0", title)

    def test_xmb_candidate(self):
        raw = pbp("JK291 BENCH", "00.29", ("0.29.1",))
        verify(raw,"0.29.1","JK291 BENCH")
        with self.assertRaises(ValueError):verify(raw,"0.29.0","JK291 BENCH")

    def test_consolidated_030_candidate(self):
        for title in ("JumpKinglet", "JK300 BENCH"):
            raw = pbp(title, "00.30", ("0.30.0",))
            self.assertEqual(verify(raw, "0.30.0", title)["release"], "0.30.0")
            with self.assertRaises(ValueError):
                verify(raw, "0.29.1", title)

    def test_hardware_beta(self):
        for title in ("JumpKinglet", "JK900 BENCH"):
            raw = pbp(title, "00.90", ("0.90.0",))
            self.assertEqual(verify(raw, "0.90.0", title)["release"], "0.90.0")
            with self.assertRaises(ValueError):
                verify(raw, "0.30.0", title)

    def test_native_streaming_candidate(self):
        for title in ("JumpKinglet", "JK910 BENCH"):
            raw = pbp(title, "00.91", ("0.91.0",))
            self.assertEqual(verify(raw,"0.91.0",title)["release"],"0.91.0")
            with self.assertRaises(ValueError):verify(raw,"0.90.0",title)

    def test_audio_io_candidate(self):
        for title in ("JumpKinglet", "JK920 BENCH"):
            raw = pbp(title, "00.92", ("0.92.0",))
            self.assertEqual(verify(raw,"0.92.0",title)["release"],"0.92.0")
            with self.assertRaises(ValueError):verify(raw,"0.91.0",title)

    def test_packed_stream_candidate(self):
        for title in ("JumpKinglet", "JK930 BENCH"):
            raw = pbp(title, "00.93", ("0.93.0",))
            self.assertEqual(verify(raw,"0.93.0",title)["release"],"0.93.0")
            with self.assertRaises(ValueError):verify(raw,"0.92.0",title)

    def test_final_engineering_candidate(self):
        for title in ("JumpKinglet", "JK940 BENCH"):
            raw=pbp(title,"00.94",("0.94.0",))
            self.assertEqual(verify(raw,"0.94.0",title)["release"],"0.94.0")
            with self.assertRaises(ValueError):verify(raw,"0.93.0",title)

    def test_release_candidate_095(self):
        for title in ("JumpKinglet", "JK950 BENCH"):
            raw=pbp(title,"00.95",("0.95.0",))
            self.assertEqual(verify(raw,"0.95.0",title)["release"],"0.95.0")
            with self.assertRaises(ValueError):verify(raw,"0.94.0",title)

    def test_maintenance_candidate_096(self):
        for title in ("JumpKinglet", "JK960 BENCH"):
            raw=pbp(title,"00.96",("0.96.0",))
            self.assertEqual(verify(raw,"0.96.0",title)["release"],"0.96.0")
            with self.assertRaises(ValueError):verify(raw,"0.95.0",title)

    def test_1_0_playtest_identity(self):
        for title in ("JumpKinglet", "JK1000 BENCH"):
            raw = pbp(title, "01.00", ("1.0.0",))
            self.assertEqual(verify(raw, "1.0.0", title)["app_ver"], "01.00")
            with self.assertRaises(ValueError):
                verify(raw, "0.96.0", title)

    def test_stale_sfo(self):
        with self.assertRaises(ValueError):
            verify(pbp(version="00.25"), "0.26.0", "JumpKinglet")

    def test_stale_native_marker(self):
        with self.assertRaises(ValueError):
            verify(pbp(markers=("0.25.7",)), "0.26.0", "JumpKinglet")

    def test_missing_or_conflicting_marker(self):
        for markers in ((), ("0.26.0", "0.25.7")):
            with self.subTest(markers=markers), self.assertRaises(ValueError):
                verify(pbp(markers=markers), "0.26.0", "JumpKinglet")

    def test_old_package_readable(self):
        raw = pbp("JK257 BENCH", "00.25", ("0.25.7",))
        self.assertEqual(release(raw), "0.25.7")
        verify(raw, "0.25.7", "JK257 BENCH")

    def test_truncated(self):
        with self.assertRaises(ValueError):
            verify(pbp()[:50], "0.26.0", "JumpKinglet")


if __name__ == "__main__":
    unittest.main()
