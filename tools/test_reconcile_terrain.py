import struct
import unittest
from reconcile_terrain import ROWS, MATERIALS, EXPECTED, checksum, reconcile, decode_terrain


def terrain(masks):
    body = b''.join(struct.pack(f'<{ROWS}Q', *m) for m in masks)
    return struct.pack('<4s4I', b'JKT1', 43, 123, MATERIALS, checksum(body))+body


def reference(masks):
    return struct.pack('<4s3I', b'JK53', ROWS, 1, 0)+b''.join(
        struct.pack(f'<{ROWS}Q', *m) for m in masks[:7])+bytes(43)


def fixture():
    pc = [[0]*ROWS for _ in range(MATERIALS)]
    imported = [[0]*ROWS for _ in range(MATERIALS)]
    for screen, counts in EXPECTED.items():
        r = (43-screen)*45
        c = 0
        for k, count in enumerate(counts, 1):
            for _ in range(count):
                pc[k][r] |= 1 << c
                imported[0][r] |= 1 << c
                c += 1
    imported[8][0] = 16
    return imported, pc


class RepairTests(unittest.TestCase):
    def test_repair_and_idempotence(self):
        old, pc = fixture()
        fixed, cells = reconcile(terrain(old), reference(pc))
        self.assertEqual(len(cells), 25)
        fp, masks = decode_terrain(fixed)
        self.assertEqual(fp, 123)
        self.assertEqual(masks[:7], pc[:7])
        self.assertEqual(masks[7:], old[7:])
        self.assertEqual(reconcile(fixed, reference(pc)), (fixed, []))

    def test_unexpected_solid(self):
        old, pc = fixture()
        old[0][0] = 1
        with self.assertRaises(ValueError):
            reconcile(terrain(old), reference(pc))

    def test_wrong_position_same_count(self):
        old, pc = fixture()
        r = (43-40)*45
        old[0][r] ^= 1 | 4
        with self.assertRaises(ValueError):
            reconcile(terrain(old), reference(pc))

    def test_other_material_preserved_or_rejected(self):
        old, pc = fixture()
        old[8][(43-40)*45] = 1
        with self.assertRaises(ValueError):
            reconcile(terrain(old), reference(pc))

    def test_corrupt_or_truncated(self):
        old, pc = fixture()
        blob = terrain(old)
        with self.assertRaises(ValueError):
            reconcile(blob[:-1], reference(pc))
        with self.assertRaises(ValueError):
            reconcile(blob[:-1]+bytes([blob[-1]^1]), reference(pc))
        with self.assertRaises(ValueError):
            reconcile(blob, reference(pc)[:16])

    def test_partial_correction_rejected(self):
        old, pc = fixture()
        r = (43-40)*45
        old[0][r] &= ~1
        old[1][r] |= 1
        with self.assertRaises(ValueError):
            reconcile(terrain(old), reference(pc))


if __name__ == '__main__':
    unittest.main()
