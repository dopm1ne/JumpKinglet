#!/usr/bin/env python3
"""Classify recorded seeds against the exact integer AABB and reference terrain.
Diagnostic only: never adjust or silently drop a recorded starting position."""
import argparse, collections, csv, hashlib, json, pathlib, struct
UNIT=256
TILE=8*UNIT
ROWS=43*45
ORIGIN=42*360*UNIT
NAMES=("solid","floor_rise","floor_fall","roof_rise","roof_fall","ice","snow")
def trunc(n,d):
    return n//d if n>=0 else -((-n)//d)
def load(p):
    data=p.read_bytes()
    magic,n,cases,blocks=struct.unpack_from("<4sIII",data)
    if magic!=b"JK53" or n!=ROWS or not 0<cases<=200 or len(data)<16+7*n*8+43:
        raise ValueError("invalid reference header")
    return [struct.unpack_from(f"<{n}Q",data,16+k*n*8) for k in range(7)]
def contacts(rows,x,y):
    x=trunc(x,UNIT)*UNIT
    y=trunc(y-ORIGIN,UNIT)*UNIT+ORIGIN
    w,h=18*UNIT,26*UNIT
    if x<0 or y<0 or x+w>480*UNIT or y+h>43*360*UNIT:return [("boundary",-1,-1)]
    result=[]
    for r in range(y//TILE,(y+h-1)//TILE+1):
        for c in range(x//TILE,(x+w-1)//TILE+1):
            bit=1<<c
            l,rr=max(0,x-c*TILE),min(TILE,x+w-c*TILE)
            top,b=max(0,y-r*TILE),min(TILE,y+h-r*TILE)
            for k,hit in enumerate((True,b>TILE-rr,b>l,top<TILE-l,top<rr)):
                if hit and rows[k][r]&bit:result.append((NAMES[k],r,c))
    return result
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("reference",type=pathlib.Path)
    p.add_argument("input",type=pathlib.Path)
    p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    rows=load(a.reference);cases={};total=collections.Counter();cells=collections.Counter()
    with a.input.open(newline="") as f:
        for line in csv.reader(f):
            name=line[0];idx,bx,by,bvx,bvy,bflags,ax,ay,avx,avy,aflags,keys,wind,tick=map(int,line[1:])
            case=cases.setdefault(name,{"ticks":0,"invalid_before":0,"invalid_after":0,"first_invalid":None,"first_valid":None,"contacts":collections.Counter()})
            case["ticks"]+=1;total["ticks"]+=1
            before=contacts(rows,bx,by);after=contacts(rows,ax,ay)
            for label,hits in (("before",before),("after",after)):
                if hits:
                    total["invalid_"+label]+=1
                    case["invalid_"+label]+=1
            if before:
                if case["first_invalid"] is None:
                    case["first_invalid"]={"index":idx,"tick":tick,"x_q8":bx,"y_q8":by,"contacts":before}
                for material,r,c in before:
                    case["contacts"][material]+=1;cells[(material,r,c)]+=1
            elif case["first_valid"] is None:case["first_valid"]=idx
    result={"reference_sha256":hashlib.sha256(a.reference.read_bytes()).hexdigest(),
            "summary":dict(total),"cases":cases,
            "most_common_cells":[{"material":k,"row":r,"column":c,"screen":43-r//45 if r>=0 else None,"count":n} for (k,r,c),n in cells.most_common(50)],
            "note":"Independent geometry classification; invalid recorded seeds are not a physics divergence and were not shifted."}
    with a.output.open("x",encoding="utf-8") as f:json.dump(result,f,indent=2)
    print("Seed audit:",dict(total))
if __name__=="__main__":main()
