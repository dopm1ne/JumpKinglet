#!/usr/bin/env python3
import csv, argparse, pathlib
p=argparse.ArgumentParser();p.add_argument('csv',type=pathlib.Path);a=p.parse_args()
with a.csv.open(newline='') as f: d={r['metric']:r['value'] for r in csv.DictReader(f)}
def n(k):return int(d.get(k,0))
frames=n('frames');elapsed=n('frame_total_us')
print('Version:',d.get('version'),'Campaign:',d.get('campaign'),'Profile:',d.get('profile'),'Practice:',d.get('practice'))
print('Gameplay samples:',frames,'Measured time:',round(elapsed/1e6,2),'s','FPS:',round(frames*1e6/elapsed,3) if elapsed else 'N/A')
for k in ['frame','cpu_submit','ge_wait','present_wait','room_load','demand_stall']:
    count=n(k+'_count')
    if not count:continue
    def percentile(q):
        acc=0
        for i in range(65):
            acc+=n(f'{k}_bin_{i}_ms')
            if acc*100>=count*q:return '>=64' if i==64 else f'[{i},{i+1})'
        return 'unknown'
    print(k,'mean_us',round(n(k+'_total_us')/count,1),'max_us',n(k+'_max_us'),'p95_ms',percentile(95),'p99_ms',percentile(99))
for k in ['missed_vblanks','dropped_ticks','transitions','cache_hits','cache_misses','prefetches','room_load_count','demand_miss_count','free_min_kib','largest_min_kib','cpu_min_mhz','cpu_max_mhz','battery_start_pct','battery_end_pct','battery_temp_max_c','battery_start_mv','battery_end_mv','external_power_start','external_power_end','save_error_frames','power_event_batches','gu_max_bytes']:print(k,d.get(k,'N/A'))
print('Histogram estimates are millisecond buckets; CPU submit is render submission only. Battery temperature is not SoC temperature.')
