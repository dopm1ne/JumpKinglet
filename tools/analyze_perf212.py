#!/usr/bin/env python3
"""Summarize the on-device A/B test; never promote a mode based on incomplete data."""
import argparse,csv,collections,json
from pathlib import Path

def summarize(path,rooms=43):
    rows=list(csv.DictReader(Path(path).open(newline='',encoding='utf-8')))
    out={}; baseline={int(r['screen']):r for r in rows if r['mode']=='0' and r['status']=='ok' and int(r['frames'])==120}
    for mode in (0,1,3,7):
        rr=[r for r in rows if int(r['mode'])==mode]
        good=[r for r in rr if r['status']=='ok' and int(r['frames'])==120 and r['hash_match']=='1']
        screens={int(r['screen']) for r in good}; frames=sum(int(r['frames']) for r in good); us=sum(int(r['frame_total_us']) for r in good)
        missed=sum(int(r['missed_vblanks']) for r in good)
        pairs=[r for r in good if int(r['screen']) in baseline]
        out[str(mode)]={'processed':len(rr),'verified_screens':len(screens),'expected_screens':rooms,'frames':frames,'fps_measured':round(frames*1e6/us,3) if us else None,'missed_vblanks':missed,'worst_room_p99_us':max((int(r['frame_p99_us']) for r in good),default=None),'worst_frame_us':max((int(r['frame_max_us']) for r in good),default=None),'status_counts':dict(collections.Counter(r['status'] for r in rr)),'slowest_rooms':[{k:r[k] for k in ('screen','frame_p99_us','ge_p95_us','missed_vblanks','load_us','upload_us')} for r in sorted(good,key=lambda r:int(r['frame_p99_us']),reverse=True)[:5]],'ge_p95_improved_rooms':sum(int(r['ge_p95_us'])<int(baseline[int(r['screen'])]['ge_p95_us']) for r in pairs),'complete_zero_missed':len(rr)==rooms and screens==set(range(1,rooms+1)) and missed==0}
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('csv');p.add_argument('--rooms',type=int,default=43);a=p.parse_args();print(json.dumps(summarize(a.csv,a.rooms),indent=2))
