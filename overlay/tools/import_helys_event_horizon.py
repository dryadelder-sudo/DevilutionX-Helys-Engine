"""Pack original generated Event Horizon art into an inventory sprite,
two 2D effect sizes, and one RGBA field texture for future 3D rendering.
This is asset staging only: native CLX has binary transparency; the
renderer must blend the shield field and synchronize the actual block state.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from PIL import Image

def frame(im, indices):
    stream=bytearray(struct.pack("<HHH",6,im.width,im.height))
    for y in range(im.height-1,-1,-1):
        row=[indices[p[:3]] if p[3] else -1 for p in (im.getpixel((x,y)) for x in range(im.width))]
        x=0
        while x<im.width:
            v=row[x];j=x+1;limit=127 if v<0 else 63
            while j<im.width and row[j]==v and j-x<limit:j+=1
            stream.append(j-x if v<0 else 191-(j-x))
            if v>=0:stream.append(v)
            x=j
    return stream

def pack(images,indices,palette):
    data=[frame(im,indices) for im in images]; offsets=[4*(len(data)+2)]
    for s in data:offsets.append(offsets[-1]+len(s))
    packed=struct.pack("<"+"I"*(len(offsets)+1),len(data),*offsets)+b"".join(data)
    for im,start,stop in zip(images,offsets,offsets[1:]):
        assert struct.unpack_from("<HHH",packed,start)==(6,im.width,im.height)
        decoded=[];i=start+6
        while i<stop:
            c=packed[i];i+=1
            if c<128:decoded.extend([(0,0,0,0)]*c)
            elif c<191:
                k=packed[i]*3;i+=1
                decoded.extend([tuple(palette[k:k+3])+(255,)]*(191-c))
            else:raise ValueError("unexpected run opcode")
        expected=[p if p[3] else (0,0,0,0) for y in range(im.height-1,-1,-1) for p in (im.getpixel((x,y)) for x in range(im.width))]
        assert decoded==expected
    return packed

def fit(im,size):
    ratio=min((size[0]-2)/im.width,(size[1]-2)/im.height)
    sprite=im.resize((round(im.width*ratio),round(im.height*ratio)),Image.Resampling.LANCZOS)
    canvas=Image.new("RGBA",size)
    canvas.paste(sprite,((size[0]-sprite.width)//2,(size[1]-sprite.height)//2))
    return canvas

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path);parser.add_argument("output",type=Path)
    args=parser.parse_args()
    source=Image.open(args.source).convert("RGBA")
    if source.getextrema()[3][0]>=128:raise ValueError("source needs transparent surroundings")
    # Keep the actual shield rather than the very faint exterior glow.
    box=source.getchannel("A").point(lambda a:255 if a>=128 else 0).getbbox()
    if box is None:raise ValueError("empty source")
    source=source.crop(box)
    # RGBA field for true-alpha rendering; dark cyan interior is less opaque than
    # metal caps and luminous perimeter. Keep the existing source silhouette.
    texture=fit(source,(128,192))
    pixels=[]
    for r,g,b,a in texture.getdata():
        if a==0:pixels.append((0,0,0,0));continue
        cyan=max(g,b)-r>=22 and min(g,b)>=30
        if cyan:
            strength=min(1,max(0,(max(g,b)-75)/180))
            a=round(a*(0.25+0.65*strength))
        pixels.append((r,g,b,a))
    texture.putdata(pixels)
    inventory=fit(source,(56,84))
    standby=fit(source,(28,42))
    block=fit(source,(96,144))
    images=[inventory,standby,block]
    # One common sprite palette, transparency as native CLX skips.
    opaque=[p[:3] for im in images for p in im.getdata() if p[3]>=128]
    sample=Image.new("RGB",(len(opaque),1));sample.putdata(opaque)
    pal=sample.quantize(colors=255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).getpalette()[:765]
    rgb=[(0,0,0)]+[tuple(pal[i:i+3]) for i in range(0,len(pal),3)]
    rgb += [(0,0,0)]*(256-len(rgb))
    palette=bytes(c for color in rgb for c in color)
    color_cache={}
    def closest(c):
        if c not in color_cache:color_cache[c]=min(range(1,256),key=lambda j:sum((c[k]-rgb[j][k])**2 for k in range(3)))
        return rgb[color_cache[c]]
    for im in images:
        im.putdata([closest(p[:3])+(255,) if p[3]>=128 else (0,0,0,0) for p in im.getdata()])
    indices={c:i for i,c in enumerate(rgb) if i}
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/"inventory.clx").write_bytes(pack([inventory],indices,palette))
    (args.output/"field.clx").write_bytes(pack([standby,block],indices,palette))
    (args.output/"palette.rgb").write_bytes(palette)
    texture.save(args.output/"field.png",optimize=True)
    print(f"Source SHA256 {hashlib.sha256(args.source.read_bytes()).hexdigest()}; inventory 56x84, standby 28x42, block 96x144, RGBA 128x192; exact CLX round-trip after palette quantization PASS")
if __name__=="__main__":main()
