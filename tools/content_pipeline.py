#!/usr/bin/env python3
"""Read-only XNB inventory and optional lossless RGBA8 texture export."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import sys
import tempfile

from inventory_assets import xnb_header
from convert_xnb_texture import read_color_texture, write_png


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', required=True, type=Path, help='Content directory')
    p.add_argument('--output', required=True, type=Path, help='Separate output directory')
    p.add_argument('--convert-textures', action='store_true', help='Export supported XNB textures to PNG')
    a = p.parse_args()
    src, out = a.source.resolve(), a.output.resolve()
    if not src.is_dir() or out.is_relative_to(src) or src.is_relative_to(out):
        p.error('Use existing source and a separate output directory, neither inside the other.')
    out.mkdir(parents=True, exist_ok=True)
    rows = []
    for f in sorted(src.rglob('*')):
        if f.is_symlink() or not f.is_file():
            continue
        rel = f.relative_to(src).as_posix()
        row = dict(path=rel, bytes=None, extension=f.suffix.lower(), reader='', compression='', format_id=None, width=None, height=None, status='listed', exported='', error='')
        try:
            row['bytes'] = f.stat().st_size
            if f.suffix.lower() == '.xnb':
                with f.open('rb') as s:
                    meta = xnb_header(s.read(4096), row['bytes'])
                tex = meta.get('texture', {})
                row.update(reader=meta.get('root_reader', ''), compression=meta.get('compression', ''), format_id=tex.get('format_id'), width=tex.get('width'), height=tex.get('height'))
                if meta.get('status') != 'header_verified':
                    row['status'] = meta.get('status', 'invalid')
                elif row['reader'] == 'Texture2DReader' and row['compression'] == 'none' and row['format_id'] == 0 and meta.get('platform') == 'w' and meta.get('version') == 5 and meta.get('shared_resources') == 0:
                    row['status'] = 'rgba8_candidate'
                    if a.convert_textures:
                        target = out / 'textures' / (rel + '.png')
                        target.parent.mkdir(parents=True, exist_ok=True)
                        if not target.resolve().is_relative_to(out):
                            raise ValueError('Unsafe output path')
                        temp = None
                        try:
                            texture = read_color_texture(f)
                            with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as s:
                                temp = Path(s.name)
                                write_png(s, *texture)
                            temp.replace(target)
                        finally:
                            if temp is not None:
                                temp.unlink(missing_ok=True)
                        row.update(status='converted', exported=target.relative_to(out).as_posix())
                else:
                    row['status'] = 'decoder_required'
        except Exception as e:
            row.update(status='error', error=str(e))
        rows.append(row)
    summary = dict(files=len(rows), bytes=sum(r['bytes'] or 0 for r in rows), readers=dict(Counter(r['reader'] or 'other' for r in rows)), statuses=dict(Counter(r['status'] for r in rows)))
    (out/'content-index.json').write_text(json.dumps({'summary':summary,'files':rows}, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    with (out/'content-index.csv').open('w', encoding='utf-8-sig', newline='') as s:
        w = csv.DictWriter(s, fieldnames=list(rows[0]) if rows else ['path','bytes','status']); w.writeheader(); w.writerows(rows)
    print(json.dumps(summary, ensure_ascii=False, indent=2))
    print('Reports:', out/'content-index.json', out/'content-index.csv')
    return int(any(r['status']=='error' for r in rows))

if __name__ == '__main__':
    sys.exit(main())
