#!/usr/bin/env python3
import argparse,csv
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('csv',type=Path);a=p.parse_args()
r=[{k:int(v) for k,v in d.items()} for d in csv.DictReader(a.csv.open())]
for i in range(1,len(r)):
 old,new=r[i-1],r[i]
 if not(old['grounded'] and not new['grounded'] and new['vy256']<0 and old['charge']):continue
 j=i
 while j<len(r) and not r[j]['grounded']:j+=1
 if j==len(r):print('Incomplete jump at',i);continue
 apex=min(range(i,j),key=lambda k:r[k]['y256'])
 print(f"tick={i} charge={old['charge']} apex={(old['y256']-r[apex]['y256'])/256:.3f}px apex_frame={apex-i+1} airborne={j-i} landing_tick={j-i+1} dx={(r[j]['x256']-old['x256'])/256:.3f}px recovery={r[j]['recovery']}")
if r:print('Maximum downward speed:',max(d['vy256'] for d in r)/256,'px/tick')
