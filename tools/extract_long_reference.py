"""Extract contiguous body-only observations from a private PC reference capture."""
import argparse,collections,csv,hashlib,json,pathlib,zipfile

def state(s):
    return (round(s['position']['X']*256),round((s['position']['Y']+15120)*256),round(s['velocity']['X']*256),round(s['velocity']['Y']*256),int(s['ground'])|2*int(s['knocked']))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture',type=pathlib.Path)
    parser.add_argument('output',type=pathlib.Path)
    parser.add_argument('--report',type=pathlib.Path)
    args=parser.parse_args()
    by=collections.defaultdict(list)
    with zipfile.ZipFile(args.capture) as z:
        for line in z.open('runtime/physics_ticks.jsonl'):
            r=json.loads(line);p=r['phase']
            if p.startswith(('matrix_fall_','matrix_surface_')) or p in ('ice_slide','slope_slide'):by[p].append(r)
    count=0
    coverage=collections.defaultdict(collections.Counter)
    with args.output.open('w',newline='') as f:
        out=csv.writer(f)
        for phase,rs in by.items():
            segments=[];seg=[]
            for r in rs:
                a,b=state(r['before']),state(r['after'])
                # Body-only replay: exclude launches and hidden knockdown recovery state.
                eligible=not(a[4]&2 or b[4]&2) and 32 not in r['keys'] and (not a[4]&1 or (a[2]!=0 and (r['after']['collision']['ice'] or r['after']['collision']['slope_type'] not in (None,'None'))))
                stats=coverage[phase]
                stats['recorded']+=1
                stats['eligible']+=int(eligible)
                discontinuous=bool(seg and (state(seg[-1]['after'])!=a or r['tick']!=seg[-1]['tick']+1))
                if discontinuous:stats['discontinuities']+=1
                if not eligible or discontinuous:
                    if len(seg)>=8:segments.append(seg)
                    else:stats['short_segment_ticks']+=len(seg)
                    seg=[]
                if eligible:seg.append(r)
            if len(seg)>=8:segments.append(seg)
            else:coverage[phase]['short_segment_ticks']+=len(seg)
            for j,seg in enumerate(segments):
                residual=0.0
                for i,r in enumerate(seg):
                    keys=r['keys']
                    before=r['before']
                    # Recorded collision state may survive a diagnostic teleport for one tick.
                    # Suppress the recorded wind when either collision state reports snow.
                    force=0.0 if (before['collision']['snow'] or before['collision_start']['snow']) else before['wind_velocity']*256
                    wind=round(force+residual)
                    residual+=force-wind
                    out.writerow([f'{phase}_{j}',i,*state(before),*state(r['after']),int(37 in keys)|2*int(39 in keys),wind,r['tick']])
                count+=1
                coverage[phase]['emitted_ticks']+=len(seg)
                coverage[phase]['segments']+=1
    if args.report:
        with args.capture.open('rb') as source:
            digest=hashlib.file_digest(source,'sha256').hexdigest()
        args.report.write_text(json.dumps({'capture_sha256':digest,'phases':coverage,'segments':count,
            'note':'No geometry-dependent filtering or position shifts; short and discontinuous observations explicitly accounted for.'},indent=2),encoding='utf-8')
    print('continuous body-only segments:',count)
if __name__=='__main__':main()
