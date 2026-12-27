"""Pack the maintainer-supplied Two Fronts Psi Amp inventory art as one 1x1 CLX.

Uses only the selected source PNG; the visible pixels retain their RGB values
and position relative to each other. No palette approximation or resampling
is needed before the engine's normal native palette mapping.
"""
import argparse
import hashlib
import io
import struct
import zipfile
from pathlib import Path
from PIL import Image

SOURCE = "TwoFronts/Resources/Equipment/Combat/STR_PSI_AMP_inv.png"
SIZE = 28

def import_amulet(raw, output):
    image = Image.open(io.BytesIO(raw)).convert("RGBA")
    if image.size != (32, 48) or image.getbbox() is None:
        raise ValueError("unexpected Psi Amp source dimensions")
    sprite = image.crop(image.getbbox())
    if sprite.width > SIZE or sprite.height > SIZE:
        raise ValueError("source cannot fit the 1x1 inventory slot losslessly")
    canvas = Image.new("RGBA", (SIZE, SIZE))
    canvas.paste(sprite, ((SIZE-sprite.width)//2, (SIZE-sprite.height)//2))
    if any(p[3] not in (0,255) for p in canvas.getdata()):
        raise ValueError("CLX requires binary transparency")
    colors = sorted({p[:3] for p in canvas.getdata() if p[3]})
    if len(colors)>255:
        raise ValueError("too many colors for lossless CLX")
    rgb = [(0,0,0)] + colors
    indices = {c:i+1 for i,c in enumerate(colors)}
    rgb += [(0,0,0)] * (256-len(rgb))
    stream = bytearray(struct.pack("<HHH", 6, SIZE, SIZE))
    for y in range(SIZE-1,-1,-1):
        row = [indices[p[:3]] if p[3] else -1 for p in (canvas.getpixel((x,y)) for x in range(SIZE))]
        x=0
        while x<SIZE:
            v=row[x];j=x+1
            while j<SIZE and row[j]==v:j+=1
            stream.append(j-x if v<0 else 191-(j-x))
            if v>=0:stream.append(v)
            x=j
    data = struct.pack("<III",1,12,12+len(stream))+stream
    palette=bytes(c for color in rgb for c in color)
    # Independent decoder verifies each source pixel, dimensions and transparency.
    decoded=[];i=18
    while i<len(data):
        c=data[i];i+=1
        if c<128:decoded.extend([(0,0,0,0)]*c)
        elif c<191:
            k=data[i]*3;i+=1
            decoded.extend([tuple(palette[k:k+3])+(255,)]*(191-c))
        else:
            raise ValueError("unexpected run opcode")
    expected=[canvas.getpixel((x,y)) if canvas.getpixel((x,y))[3] else (0,0,0,0) for y in range(SIZE-1,-1,-1) for x in range(SIZE)]
    assert decoded==expected
    output.mkdir(parents=True,exist_ok=True)
    (output/"inventory.clx").write_bytes(data)
    (output/"palette.rgb").write_bytes(palette)
    print(f"Psi Amp source {hashlib.sha256(raw).hexdigest()}, {sprite.width}x{sprite.height} opaque bounds, {len(colors)} colors; 28x28 lossless CLX PASS")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    with zipfile.ZipFile(args.archive) as z:
        import_amulet(z.read(SOURCE),args.output)
if __name__=="__main__":
    main()
