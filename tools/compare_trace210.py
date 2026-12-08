#!/usr/bin/env python3
"""Compare two aligned integer Q8 Ledge traces. Does not align PC floats automatically."""
import argparse,csv,json
from pathlib import Path
SIGNALS=('x256','y256','vx256','vy256','charge','recovery','grounded','buttons','room','anim_state','sprite','anim_tick','facing_left')
def read(path):
    with path.open(newline='') as f:
        reader=csv.DictReader(f)
        if not reader.fieldnames or 'tick' not in reader.fieldnames: raise ValueError('missing tick column')
        fields=[s for s in SIGNALS if s in reader.fieldnames]
        if not fields: raise ValueError('no recognized Q8 trace signals')
        rows={}
        for row in reader:
            tick=int(row['tick'])
            if tick in rows: raise ValueError(f'duplicate tick {tick}')
            rows[tick]={s:int(row[s]) for s in fields}
        return fields,rows

def compare(a,b,tolerance=0):
    fa,ra=read(a);fb,rb=read(b); common=sorted(ra.keys()&rb.keys()); signals=[s for s in fa if s in fb]
    if not common or not signals: raise ValueError('no aligned ticks/signals')
    result={}
    for s in signals:
        tol=tolerance if s.endswith('256') else 0
        first=next(({'tick':t,'a':ra[t][s],'b':rb[t][s],'delta':rb[t][s]-ra[t][s]} for t in common if abs(ra[t][s]-rb[t][s])>tol),None)
        result[s]=first
    return dict(aligned_ticks=len(common),a_only=len(ra.keys()-rb.keys()),b_only=len(rb.keys()-ra.keys()),tolerance_q8=tolerance,first_divergence=result)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('a',type=Path);p.add_argument('b',type=Path);p.add_argument('--tolerance-q8',type=int,default=0);a=p.parse_args()
    if a.tolerance_q8<0:p.error('negative tolerance')
    print(json.dumps(compare(a.a,a.b,a.tolerance_q8),indent=2))
