"""Pack the maintainer-supplied MK2/MK3 inventory art as 2x3 CLX sprites.

Frame 0 = MK2 ion, frame 1 = MK3 grounded flight suit. The two MK3
uniques intentionally use the exact same frame. Both receive the same
scale factor, preserving their relative source proportions and colors.
"""
import argparse
import hashlib
import io
import struct
import zipfile
from pathlib import Path
from PIL import Image

SIZE = (56, 84)
SOURCES = tuple(f"TwoFronts/Resources/Armor/Amphibious/inventory_{t}.png" for t in (2,3))

def import_armor(archive, output):
    originals=[]
    for source in SOURCES:
        raw = archive.read(source)
        im = Image.open(io.BytesIO(raw)).convert("RGBA")
        if im.size != (320,200) or im.getbbox() is None:
            raise ValueError(f"unexpected armor source: {source}")
        im=im.crop(im.getbbox())
        originals.append(im)
        print(f"{source}: {hashlib.sha256(raw).hexdigest()}, visible {im.size}")
    scale=min((SIZE[0]-2)/max(i.width for i in originals),
              (SIZE[1]-2)/max(i.height for i in originals))
    frames=[]
    for im in originals:
        im=im.resize((round(im.width*scale),round(im.height*scale)),Image.Resampling.NEAREST)
        canvas=Image.new("RGBA",SIZE)
        canvas.paste(im,((SIZE[0]-im.width)//2,SIZE[1]-1-im.height))
        if any(p[3] not in (0,255) for p in canvas.getdata()):
            raise ValueError("CLX requires binary transparency")
        frames.append(canvas)
    colors=sorted({p[:3] for im in frames for p in im.getdata() if p[3]})
    if len(colors)>255:raise ValueError("more than 255 opaque colors")
    indices={c:i+1 for i,c in enumerate(colors)}
    palette=bytes(c for color in [(0,0,0)]+colors+[(0,0,0)]*(255-len(colors)) for c in color)
    data=[]
    for im in frames:
        stream=bytearray(struct.pack("<HHH",6,*SIZE))
        for y in range(SIZE[1]-1,-1,-1):
            row=[indices[p[:3]] if p[3] else -1 for p in (im.getpixel((x,y)) for x in range(SIZE[0]))]
            x=0
            while x<SIZE[0]:
                v=row[x];j=x+1
                while j<SIZE[0] and row[j]==v:j+=1
                stream.append(j-x if v<0 else 191-(j-x))
                if v>=0:stream.append(v)
                x=j
        data.append(stream)
    offsets=[4*(len(data)+2)]
    for s in data:offsets.append(offsets[-1]+len(s))
    packed=struct.pack("<"+"I"*(len(offsets)+1),len(data),*offsets)+b"".join(data)
    # Decode both CLX frames independently and validate exact resampled RGB/alpha.
    count,first,second,end=struct.unpack_from("<IIII",packed)
    assert count==2 and end==len(packed)
    for im,start,stop in zip(frames,(first,second),(second,end)):
        assert struct.unpack_from("<HHH",packed,start)==(6,*SIZE)
        decoded=[];i=start+6
        while i<stop:
            c=packed[i];i+=1
            if c<128:decoded.extend([(0,0,0,0)]*c)
            elif c<191:
                k=packed[i]*3;i+=1
                decoded.extend([tuple(palette[k:k+3])+(255,)]*(191-c))
            else:raise ValueError("unexpected run opcode")
        expected=[p if p[3] else (0,0,0,0) for y in range(SIZE[1]-1,-1,-1) for p in (im.getpixel((x,y)) for x in range(SIZE[0]))]
        assert decoded==expected
    output.mkdir(parents=True,exist_ok=True)
    (output/"inventory.clx").write_bytes(packed)
    (output/"palette.rgb").write_bytes(palette)
    print(f"2 armor sprites, 56x84, {len(colors)} colors, shared scale {scale:.5f}; lossless CLX round-trip PASS")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path);parser.add_argument("output",type=Path)
    args=parser.parse_args()
    with zipfile.ZipFile(args.archive) as z:import_armor(z,args.output)
if __name__=="__main__":main()
