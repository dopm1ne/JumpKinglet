#!/usr/bin/env python3
"""Export Windows XNB SpriteFont textures and glyph metrics; supports common XNA formats."""
import argparse,json,pathlib,struct,math
from PIL import Image
class Reader:
    def __init__(self,b):self.b=b;self.p=0
    def take(self,n):
        if n<0 or self.p+n>len(self.b):raise ValueError('Truncated XNB')
        p=self.p;self.p+=n;return self.b[p:self.p]
    def unpack(self,f):return struct.unpack('<'+f,self.take(struct.calcsize('<'+f)))
    def var(self):
        n=0
        for s in range(0,35,7):
            b=self.take(1)[0];n|=(b&127)<<s
            if b<128:return n
        raise ValueError('Invalid variable integer')
    def char(self):
        a=self.take(1);n=1 if a[0]<128 else 2 if a[0]&224==192 else 3 if a[0]&240==224 else 0
        if not n:raise ValueError('Unsupported UTF-8 char')
        return (a+self.take(n-1)).decode('utf8')
def texture_bytes(fmt,w,h):
    if fmt==0:return w*h*4
    if fmt in (1,2,3):return w*h*2
    if fmt==12:return w*h
    if fmt in (4,5,6):return ((w+3)//4)*((h+3)//4)*(8 if fmt==4 else 16)
    raise ValueError(f'Unsupported texture format id {fmt}')
def pixels_rgba(fmt,w,h,b):
    if len(b)!=texture_bytes(fmt,w,h):raise ValueError('Bad texture length')
    if fmt==0:return Image.frombytes('RGBA',(w,h),b)
    if fmt==12:
        im=Image.new('RGBA',(w,h),'white');im.putalpha(Image.frombytes('L',(w,h),b));return im
    if fmt in (4,5,6):
        # Pillow's BCn decoder implements BC1/DXT1, BC2/DXT3 and BC3/DXT5.
        return Image.frombytes('RGBA',(w,h),b,'bcn', {4:1,5:2,6:3}[fmt])
    out=bytearray()
    for (v,) in struct.iter_unpack('<H',b):
        if fmt==1:r,g,bl,a=(v>>11)&31,(v>>5)&63,v&31,255;out.extend((r*255//31,g*255//63,bl*255//31,a))
        elif fmt==2:out.extend((((v>>10)&31)*255//31,((v>>5)&31)*255//31,(v&31)*255//31,255 if v&32768 else 0))
        else:out.extend((((v>>8)&15)*17,((v>>4)&15)*17,(v&15)*17,((v>>12)&15)*17))
    return Image.frombytes('RGBA',(w,h),bytes(out))
def decode(path):
    b=path.read_bytes();r=Reader(b);head=r.take(10)
    if head[:5]!=b'XNBw\x05' or head[5]&192 or struct.unpack_from('<I',head,6)[0]!=len(b):raise ValueError('Requires uncompressed Windows XNB v5')
    count=r.var()
    if not 1<=count<=128:raise ValueError('Invalid reader table')
    names=[]
    for _ in range(count):names.append(r.take(r.var()).decode('utf8'));r.take(4)
    if r.var():raise ValueError('Shared resources unsupported')
    def obj(name):
        i=r.var()
        if not 1<=i<=len(names) or name not in names[i-1]:raise ValueError(f'Expected {name}, got index {i}')
    obj('SpriteFontReader');obj('Texture2DReader');fmt,w,h,mips=r.unpack('4I')
    if not 1<=w<=8192 or not 1<=h<=8192 or not 1<=mips<=14:raise ValueError(f'Invalid texture {fmt} {w}x{h} mips={mips}')
    for i in range(mips):
        size=r.unpack('I')[0]
        if size!=texture_bytes(fmt,max(1,w>>i),max(1,h>>i)):raise ValueError('Invalid mipmap size')
        pixels=r.take(size)
        if i==0:img=pixels_rgba(fmt,w,h,pixels)
    def array(name,read):
        obj('ListReader');n=r.unpack('I')[0]
        if n>65536:raise ValueError('Invalid list size')
        return [read() for _ in range(n)]
    rect=array('Rectangle',lambda:r.unpack('4i'));crop=array('Rectangle',lambda:r.unpack('4i'));chars=array('Char',r.char);line,spacing=r.unpack('if');kerning=array('Vector3',lambda:r.unpack('3f'));has=r.take(1)[0];default=r.char() if has else None
    if len({len(rect),len(crop),len(chars),len(kerning)})!=1 or r.p!=len(b) or has>1:raise ValueError('Invalid glyph tables')
    for x,y,gw,gh in rect:
        if min(x,y,gw,gh)<0 or x+gw>w or y+gh>h:raise ValueError('Invalid glyph bounds')
    return img,{'surfaceFormat':fmt,'width':w,'height':h,'lineSpacing':line,'spacing':spacing,'default':default,'glyphs':[{'char':ch,'rect':rc,'crop':cr,'kerning':k} for ch,rc,cr,k in zip(chars,rect,crop,kerning)]}
def main():
    p=argparse.ArgumentParser();p.add_argument('source',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    sources=sorted(a.source.glob('*.xnb')) if a.source.is_dir() else [a.source];ok=0
    for source in sources:
        try:
            im,meta=decode(source);im.save(a.output/(source.stem+'.png'));(a.output/(source.stem+'.json')).write_text(json.dumps(meta,ensure_ascii=False,indent=2));ok+=1;print(source.name,'format',meta['surfaceFormat'],len(meta['glyphs']),'glyphs')
        except (ValueError,OSError,struct.error,UnicodeError) as e:print(source.name,'ERROR',e)
    print(f'{ok}/{len(sources)} exported');raise SystemExit(0 if ok==len(sources) else 1)
if __name__=='__main__':main()
