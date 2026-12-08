#!/usr/bin/env python3
"""Build isolated ending candidate pages, and export only targeted scene evidence."""
import argparse, hashlib, io, json, pathlib, re, sys, zipfile

SCREENS=range(42,48)
TARGETS={
 'JumpKing.JumpGame':{'Draw','DrawBG'},
 'JumpKing.Camera':{'Offset','TransformVector2','TransformRectangle','UpdateCameraWithVelocity','get_CurrentScreen'},
 'JumpKing.Level.LevelManager':{'LoadScreens','get_CurrentScreen','GetScreen','GetScreenRect','get_TotalScreens'},
 'JumpKing.Level.LevelScreen':{'Draw','DrawForeground','.ctor'},
 'JumpKing.GameManager.MultiEnding.NormalEnding.NormalEnding':{'.ctor','.cctor','GetEndingScreen0','MakeBT'},
 'JumpKing.GameManager.MultiEnding.GameEnding':{'MakeBT','DrawBG'},
 'JumpKing.GameManager.MultiEnding.NormalEnding.EndingScroll':{'CreateStartPanCamera','CreateFromReps','CreateFrom30FPS','.ctor','MyRun'},
}
SYMBOL=re.compile(r'^[A-Za-z_][A-Za-z0-9_.+/\x60<>]{2,180}::[A-Za-z_.$<>][A-Za-z0-9_.$<>\x60]{0,100}$')
NUM=re.compile(r'^[-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?$')
def scalar(v):
    if isinstance(v,(int,float)) and not isinstance(v,bool): return v
    if isinstance(v,str) and NUM.fullmatch(v) and len(v)<40: return v
    return None
def selected(v):
    """Keep numeric constants and method/field identifiers, never raw IL bytes."""
    if isinstance(v,dict):
        out={}
        for k,x in v.items():
            if k.lower() in ('raw_il_base64','instructions','il_bytes','locals','signature','text'):continue
            if k.lower() in ('opcode','op_code','op','offset') and isinstance(x,(str,int)):out[k]=x
            else:
                item=selected(x)
                if item is not None:out[k]=item
        return out or None
    if isinstance(v,list):
        out=[x for item in v if (x:=selected(item)) is not None]
        return out or None
    n=scalar(v)
    if n is not None:return n
    if isinstance(v,str) and SYMBOL.fullmatch(v):return v
    return None
def evidence(capture):
    result=[]
    with zipfile.ZipFile(capture) as z,z.open('full_il.jsonl') as f:
        for raw in f:
            r=json.loads(raw)
            t,n=r.get('type'),r.get('name')
            if n not in TARGETS.get(t,()):continue
            instructions=r.get('instructions',[])
            if not isinstance(instructions,list): instructions=[]
            result.append({'type':t,'name':n,'instruction_count':len(instructions),
                           'numeric_and_symbol_metadata':[x for ins in instructions if (x:=selected(ins)) is not None]})
    return result

def page_bytes(im, alpha, swizzled):
    assert im.size==(480,360)
    tex=(480,360,4,0x28,im.tobytes('raw','BGRA'))
    return b''.join(bytes(swizzled(tex,y,h,512,alpha)) for y,h in ((0,256),(256,128)))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture',required=True,type=pathlib.Path)
    p.add_argument('--content',required=True,type=pathlib.Path)
    p.add_argument('--tools',required=True,type=pathlib.Path)
    p.add_argument('--output',required=True,type=pathlib.Path,help='Report ZIP; private local candidate pages kept separately')
    a=p.parse_args()
    from PIL import Image,ImageDraw
    sys.path.insert(0,str(a.tools.resolve()))
    from convert_xnb_texture import read_color_texture
    from pack_assets import swizzled
    root=a.content.resolve()
    if a.output.resolve().is_relative_to(root):p.error('Output must be outside original content')
    if a.output.exists():p.error('Report already exists')
    stage=a.output.with_suffix('.local-pages')
    stage.mkdir()
    report={'scope':'candidate screens only; no assumed scene layout; original untouched',
            'screens':[],'method_metadata':evidence(a.capture)}
    sheet=Image.new('RGB',(720,594),(28,28,28))
    draw=ImageDraw.Draw(sheet)
    for i,s in enumerate(SCREENS):
        base=Image.new('RGBA',(480,360),(0,0,0,255))
        front=None
        info={'screen':s,'layers':[],'pages':[]}
        for layer,path in [('background',f'screens/background/bg{s}.xnb'),
                           ('midground',f'screens/midground/{s}.xnb'),
                           ('foreground',f'screens/foreground/fg{s}.xnb')]:
            src=root/path
            entry={'layer':layer,'path':path,'status':'missing'}
            info['layers'].append(entry)
            if not src.is_file():continue
            try:
                w,h,pixels=read_color_texture(src)
                entry['size']=[w,h]
                if (w,h)!=(480,360):
                    entry['status']='nonstandard_dimensions_not_scaled';continue
                im=Image.frombytes('RGBA',(w,h),pixels)
                if layer=='foreground':front=im
                else:base.alpha_composite(im)
                entry['status']='converted'
            except (ValueError,OSError,IndexError) as e:
                entry['status']='error';entry['error']=str(e)
        # Never silently publish a missing or placeholder midground as a real scene.
        mid=info['layers'][1]['status']=='converted'
        if mid and all(x['status'] in ('missing','converted') for x in info['layers']):
            for name,im,alpha in [('base',base,False),('front',front,True)]:
                if im is None:continue
                payload=page_bytes(im,alpha,swizzled)
                if len(payload)!=512*384*2:raise ValueError('Unexpected PSP page size')
                path=stage/f'{s}-{name}.bin'
                with path.open('xb') as f:f.write(payload)
                info['pages'].append({'name':path.name,'bytes':len(payload),'sha256':hashlib.sha256(payload).hexdigest(),'format':'4444' if alpha else '5650'})
        composite=base.copy()
        if front is not None:composite.alpha_composite(front)
        x,y=(i%3)*240,(i//3)*198
        sheet.paste(composite.convert('RGB').resize((240,180),Image.Resampling.NEAREST),(x,y+18))
        draw.text((x+4,y+3),f'Screen {s} '+('candidate' if mid else 'missing/placeholder'),fill='white')
        report['screens'].append(info)
    report['local_page_bytes']=sum(p['bytes'] for s in report['screens'] for p in s['pages'])
    report['layout_status']='unverified'
    buf=io.BytesIO();sheet.crop((0,0,720,396)).save(buf,format='PNG')
    with zipfile.ZipFile(a.output,'x',compression=zipfile.ZIP_DEFLATED) as out:
        out.writestr('scene-report.json',json.dumps(report,indent=2,ensure_ascii=True))
        out.writestr('candidate-preview.png',buf.getvalue())
    print('LOCAL_PAGES='+str(stage))
    print('REPORTS='+str(a.output))
    print('Layout unverified; no runtime data changed.')
if __name__=='__main__':main()
