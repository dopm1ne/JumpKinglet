#!/usr/bin/env python3
"""Convert replay failures into a local recapture plan; never alter reference samples."""
import argparse
import csv
import io
import json
from pathlib import Path
import zipfile


def build(read):
    seeds = json.loads(read('jk-diag265-seeds.json'))
    parity = list(csv.DictReader(io.StringIO(read('jk-diag253-parity.csv'))))
    continuous = list(csv.DictReader(io.StringIO(read('jk-diag257-long-results.csv'))))
    independent = []
    for row in parity:
        if row['arm'] != 'candidate' or row['classification'] == 'within_tolerance':
            continue
        independent.append({'case': row['case'], 'classification': row['classification'],
                            'expected_ticks': int(row['expected_ticks']),
                            'compared_ticks': int(row['compared_ticks']),
                            'invalid_seeds': int(row.get('invalid_seeds') or
                                                 (int(row['expected_ticks']) - int(row['compared_ticks']))),
                            'action': 'investigate divergence' if row['classification'] == 'different'
                            else 'capture fresh valid original states with material and collision metadata'})
    trajectories = []
    for row in continuous:
        if row['classification'] == 'within_tolerance' and row.get('independent_classification', 'within_tolerance') == 'within_tolerance':
            continue
        evidence = seeds['cases'].get(row['case'], {})
        first = evidence.get('first_invalid')
        screens = sorted({43 - int(r)//45 for _, r, _ in (first or {}).get('contacts', []) if 0 <= int(r) < 43*45})
        trajectories.append({'case': row['case'], 'classification': row['classification'],
                             'independent_classification': row.get('independent_classification'),
                             'ticks': int(row['ticks']), 'compared': int(row['compared']),
                             'invalid_before': evidence.get('invalid_before'),
                             'first_invalid': first, 'first_valid_index': evidence.get('first_valid'),
                             'contact_screens': screens,
                             'action': 'investigate divergence' if 'different' in (row['classification'], row.get('independent_classification'))
                             else 'recapture from a nonintersecting original start; retain exact coordinates'})
    return {'reference_sha256': seeds['reference_sha256'], 'source_summary': seeds['summary'],
            'independent_cases': independent, 'continuous_cases': trajectories,
            'note': 'Contact screens describe the recorded invalid state, not a recommended spawn. Do not move old samples or count blocked cases as passing.'}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('reports', type=Path, help='Benchmark ZIP or report directory')
    p.add_argument('output', type=Path)
    a = p.parse_args()
    if a.reports.is_dir():
        result = build(lambda name: (a.reports/name).read_text(encoding='utf-8-sig'))
    else:
        with zipfile.ZipFile(a.reports) as archive:
            result = build(lambda name: archive.read(name).decode('utf-8-sig'))
    with a.output.open('x', encoding='utf-8') as f:
        json.dump(result, f, indent=2, ensure_ascii=False)
    print(f"Independent: {len(result['independent_cases'])}; continuous: {len(result['continuous_cases'])}")


if __name__ == '__main__':
    main()
