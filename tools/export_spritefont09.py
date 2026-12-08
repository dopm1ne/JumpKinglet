#!/usr/bin/env python3
"""Export uncompressed RGBA8 SpriteFont XNB texture and glyph metrics; no resampling."""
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
    if fmt or not 1<=w<=8192 or not 1<=h<=8192 or not 1<=mips<=14:raise ValueError('Unsupported texture format')
    for i in range(mips):
        size=r.unpack('I')[0]
        if size!=max(1,w>>i)*max(1,h>>i)*4:raise ValueError('Invalid mipmap size')
        pixels=r.take(size)
        if i==0:img=Image.frombytes('RGBA',(w,h),pixels)
    def array(name,read):
        obj('ListReader');n=r.unpack('I')[0]
        if n>65536:raise ValueError('Invalid list size')
        return [read() for _ in range(n)]
    rect=array('Rectangle',lambda:r.unpack('4i'));crop=array('Rectangle',lambda:r.unpack('4i'));chars=array('Char',r.char);line,spacing=r.unpack('if');kerning=array('Vector3',lambda:r.unpack('3f'));has=r.take(1)[0];default=r.char() if has else None
    if len({len(rect),len(crop),len(chars),len(kerning)})!=1 or r.p!=len(b) or has>1:raise ValueError('Invalid glyph tables')
    for x,y,gw,gh in rect:
        if min(x,y,gw,gh)<0 or x+gw>w or y+gh>h:raise ValueError('Invalid glyph bounds')
    return img,{'lineSpacing':line,'spacing':spacing,'default':default,'glyphs':[{'char':ch,'rect':rc,'crop':cr,'kerning':k} for ch,rc,cr,k in zip(chars,rect,crop,kerning)]}
def main():
    p=argparse.ArgumentParser();p.add_argument('source',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    sources=sorted(a.source.glob('*.xnb')) if a.source.is_dir() else [a.source];ok=0
    for source in sources:
        try:
            im,meta=decode(source);im.save(a.output/(source.stem+'.png'));(a.output/(source.stem+'.json')).write_text(json.dumps(meta,ensure_ascii=False,indent=2));ok+=1;print(source.name,len(meta['glyphs']),'glyphs')
        except (ValueError,OSError,struct.error,UnicodeError) as e:print(source.name,'ERROR',e)
    print(f'{ok}/{len(sources)} exported');raise SystemExit(0 if ok==len(sources) else 1)
if __name__=='__main__':main()
