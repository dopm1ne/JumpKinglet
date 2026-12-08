#!/usr/bin/env python3
"""Suggest valid starts for fresh PC captures; never alter recorded observations."""
import argparse
import csv
import hashlib
import json
import pathlib
import re
import struct
from functools import lru_cache

from audit_long_seeds import contacts, UNIT, ROWS, NAMES
from reconcile_terrain import REFERENCE_SHA, decode_reference


def read_cases(blob):
    _, _, count, _ = struct.unpack_from('<4s3I', blob)
    offset = 16 + 7*ROWS*8 + 43
    for _ in range(count):
        name, mode, hold, direction, n = struct.unpack_from('<48sIiiI', blob, offset)
        offset += 64
        if not 0 < n <= 180 or mode > 1 or b'\0' not in name:
            raise ValueError('invalid reference case')
        name = name.split(b'\0', 1)[0].decode('ascii')
        ticks = []
        for _ in range(n):
            tick = struct.unpack_from('<14i', blob, offset)
            offset += 56
            ticks.append(tick)
        yield name, mode, ticks


def category(name):
    s = name.lower()
    if 'snow' in s:
        return 'snow', (6,)
    if 'ice' in s:
        return 'ice', (5,)
    if 'slope' in s:
        return 'slope', (1, 2)
    if 'wind' in s:
        return 'wind', (0, 1, 2)
    if 'collision_left' in s:
        return 'left_wall', (0,)
    return 'general', (0, 1, 2)


def propose(rows, wind, name, x, y):
    kind, materials = category(name)
    match = re.search(r'matrix_fall_[^_]+_(\d+)', name)
    drop = int(match[1]) if match else 0
    if drop > 128:
        return None
    origin = max(0, min(42, y//(360*UNIT)))
    best = None
    score = None
    order = sorted(range(43), key=lambda r: abs(r-origin))
    for room in order:
        if kind == 'wind' and not wind[room]:
            continue
        # Do not search farther rooms once a closer room has a usable start.
        if best is not None and abs(room-origin) > score[0]:
            break
        for r in range(room*45, (room+1)*45):
            for k in materials:
                bits = rows[k][r]
                while bits:
                    bit = bits & -bits
                    bits ^= bit
                    c = bit.bit_length()-1
                    for foot in (c*8+1, c*8+4, c*8+7):
                        px = (foot-9)*UNIT
                        for offset in (range(8) if k in (1, 2) else (0,)):
                            py = (r*8+offset-26)*UNIT
                            sy = py-drop*UNIT
                            if px < 0 or sy < room*360*UNIT or py+26*UNIT >= (room+1)*360*UNIT:
                                continue
                            if contacts(rows, px, py):
                                continue
                            support = contacts(rows, px, py+UNIT)
                            if not support:
                                continue
                            if k in (1, 2) and not any(h[0] == NAMES[k] for h in support):
                                continue
                            if kind in ('ice', 'snow') and not any(
                                    rr >= 0 and rows[k][rr] & (1 << cc) for _, rr, cc in support):
                                continue
                            if kind == 'left_wall' and not contacts(rows, px-UNIT, py):
                                continue
                            if drop and any(contacts(rows, px, yy) for yy in range(sy, py, UNIT)):
                                continue
                            rank = (abs(room-origin), abs(px-x)+abs(sy-y), px, sy)
                            if score is None or rank < score:
                                score = rank
                                best = {'screen': 43-room, 'x_q8': px, 'y_q8': sy,
                                        'pc_x': px/UNIT, 'pc_y': sy/UNIT-15120,
                                        'drop_pixels': drop, 'support_material': NAMES[k],
                                        'same_screen': room == origin}
    return best


def build(blob, lines):
    rows = decode_reference(blob)
    wind = blob[16+7*ROWS*8:16+7*ROWS*8+43]
    @lru_cache(maxsize=128)
    def candidate(kind, drop, x, y):
        # Normalize equivalent case names only for the geometric search.
        return propose(rows, wind, kind + ('_0' if not drop else ''), x, y)
    def case_result(name, states):
        invalid = []
        for tick, x, y in states:
            hit = contacts(rows, x, y)
            if hit:
                invalid.append({'tick': tick, 'x_q8': x, 'y_q8': y, 'contacts': hit})
        if not invalid:
            return None
        first = invalid[0]
        kind, _ = category(name)
        drop = re.search(r'matrix_fall_[^_]+_(\d+)', name)
        search = 'matrix_fall_'+kind+'_'+drop[1] if drop else ('collision_left' if kind == 'left_wall' else kind)
        return {'case': name, 'invalid_count': len(invalid), 'first_invalid': first,
                'invalid_ticks': [i['tick'] for i in invalid],
                'suggested_new_start': candidate(search, int(drop[1]) if drop else 0, first['x_q8'], first['y_q8'])}
    independent = []
    for name, mode, ticks in read_cases(blob):
        if mode != 1:
            continue
        result = case_result(name, ((t[13], t[0], t[1]) for t in ticks))
        if result:
            independent.append(result)
    groups = {}
    for row in csv.reader(lines):
        values = list(map(int, row[1:]))
        if len(values) != 14:
            raise ValueError('invalid continuous row')
        groups.setdefault(row[0], []).append((values[13], values[1], values[2]))
    continuous = [r for name, ticks in groups.items() if (r := case_result(name, ticks))]
    return {'reference_sha256': hashlib.sha256(blob).hexdigest(), 'independent': independent,
            'continuous': continuous,
            'note': 'Suggested positions are new experiment starts, not substitutes for original samples. Check actual PC collision and material at capture time; no recorded coordinates changed.'}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('reference', 'continuous', 'output'):
        p.add_argument(name, type=pathlib.Path)
    a = p.parse_args()
    blob = a.reference.read_bytes()
    if hashlib.sha256(blob).hexdigest() != REFERENCE_SHA:
        raise ValueError('reference SHA-256 not approved')
    with a.continuous.open(newline='') as f:
        result = build(blob, f)
    with a.output.open('x', encoding='utf-8') as f:
        json.dump(result, f, indent=2)
    print('NEW_CAPTURE_STARTS:', len(result['independent']), len(result['continuous']))


if __name__ == '__main__':
    main()
