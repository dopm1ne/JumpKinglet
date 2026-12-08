#!/usr/bin/env python3
"""Check new PC reference fixtures and report recapture coverage without replacing baseline."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import struct

from reconcile_terrain import ROWS, REFERENCE_SHA, decode_reference

HEADER_BYTES = 16 + 7 * ROWS * 8 + 43
EXPECTED = {
    **{f"matrix_fall_SnowBlock_{n}": 48 for n in (12, 32, 64)},
    **{f"matrix_surface_SnowBlock_{n}": 48 for n in (1, 7, 8, 11, 12, 18, 36)},
    "matrix_collision_left": 1, "matrix_wind": 48,
}
CONTINUOUS = {
    "ice_slide_0": 34, "ice_slide_1": 33, "slope_slide_0": 30,
    "matrix_fall_IceBlock_12_0": 159, "matrix_fall_IceBlock_32_0": 159,
    "matrix_fall_SnowBlock_12_0": 92, "matrix_fall_SnowBlock_32_0": 159,
    **{f"matrix_surface_{material}Block_{n}_0": 199 if n == 1 else 200
       for material in ("Ice", "Snow") for n in (1, 7, 8, 11, 12, 18, 36)},
}


def digest(blob):
    return hashlib.sha256(blob).hexdigest()


def cases(blob):
    decode_reference(blob)
    _, _, count, _ = struct.unpack_from("<4s3I", blob)
    offset = HEADER_BYTES
    result = {}
    for _ in range(count):
        name, mode, hold, direction, ticks = struct.unpack_from("<48sIiiI", blob, offset)
        offset += 64
        if b"\0" not in name or mode not in (0, 1) or not 0 <= hold <= 36 or not -1 <= direction <= 1 or not 1 <= ticks <= 180:
            raise ValueError("invalid case header")
        name = name.split(b"\0", 1)[0].decode("ascii")
        if not re.fullmatch(r"[A-Za-z0-9_.-]+", name) or name in result:
            raise ValueError("invalid or duplicate case name")
        start = offset
        for _ in range(ticks):
            values = struct.unpack_from("<14i", blob, offset)
            offset += 56
            for s in (values[:5], values[5:10]):
                if not all(-(1 << 25) <= x <= (1 << 25) for x in s[:2]) or not all(-(1 << 20) <= x <= (1 << 20) for x in s[2:4]) or not 0 <= s[4] <= 3:
                    raise ValueError("out-of-range state")
            if not 0 <= values[10] <= 7 or not -(1 << 16) <= values[11] <= (1 << 16) or values[13] < 0:
                raise ValueError("invalid tick input")
        result[name] = (mode, hold, direction, ticks, digest(blob[start:offset]))
    if offset != len(blob):
        raise ValueError("unexpected trailing data")
    return result


def validate(original, fresh):
    if digest(original) != REFERENCE_SHA:
        raise ValueError("unapproved baseline reference")
    if original[16:HEADER_BYTES] != fresh[16:HEADER_BYTES]:
        raise ValueError("fresh fixture uses different geometry/wind")
    old, new = cases(original), cases(fresh)
    if not set(new) <= set(old):
        raise ValueError("fresh fixture contains unknown case names")
    for name, (mode, hold, direction, ticks, sha) in new.items():
        if (mode, hold, direction) != old[name][:3]:
            raise ValueError("changed case semantics: " + name)
    coverage = {name: ("missing" if name not in new else
                       "unchanged" if new[name][4] == old[name][4] else
                       "short" if new[name][3] < minimum else "fresh_candidate")
                for name, minimum in EXPECTED.items()}
    return {"baseline_sha256": digest(original), "fresh_sha256": digest(fresh),
            "case_coverage": coverage, "note": "Candidate observations only; replay and original capture provenance still required."}


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def evidence(validation, independent, continuous):
    def unique(rows):
        result = {}
        for row in rows:
            name = row["case"]
            if name in result:
                raise ValueError("duplicate report case: " + name)
            result[name] = row
        return result
    ir = unique(r for r in independent if r["arm"] == "candidate")
    cr = unique(continuous)
    independent_status = {}
    for name, minimum in EXPECTED.items():
        r = ir.get(name)
        eligible = validation["case_coverage"].get(name) == "fresh_candidate"
        independent_status[name] = ("missing_or_unchanged" if not eligible or not r else
            "pass_sampled" if r["classification"] == "within_tolerance" and
            int(r["compared_ticks"]) >= minimum and int(r["compared_ticks"]) == int(r["expected_ticks"]) and
            int(r["invalid_seeds"]) == 0 else "incomplete_or_different")
    continuous_status = {}
    for name, minimum in CONTINUOUS.items():
        r = cr.get(name)
        continuous_status[name] = ("missing" if not r else
            "pass_sampled" if r["classification"] == "within_tolerance" and
            r["independent_classification"] == "within_tolerance" and
            int(r["ticks"]) >= minimum and int(r["compared"]) == int(r["ticks"]) and
            int(r["independent_compared"]) == int(r["ticks"]) and int(r["invalid_seed_rows"]) == 0
            else "incomplete_or_different")
    return {"independent": independent_status, "continuous": continuous_status,
            "note": "Sampled results do not certify natural gameplay; review raw PC capture provenance and hashes."}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    v = sub.add_parser("validate")
    for n in ("original", "fresh", "output"):
        v.add_argument(n, type=Path)
    e = sub.add_parser("evidence")
    for n in ("validation", "independent", "continuous", "output"):
        e.add_argument(n, type=Path)
    args = p.parse_args()
    if args.command == "validate":
        report = validate(args.original.read_bytes(), args.fresh.read_bytes())
    else:
        report = evidence(json.loads(args.validation.read_text(encoding="utf-8")),
                          read_csv(args.independent), read_csv(args.continuous))
    with args.output.open("x", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
    print("RECAPTURE_REPORT:", args.output)


if __name__ == "__main__":
    main()
