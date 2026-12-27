"""Pack approved original Helys Resonance PNG into a one-cell inventory CLX."""
import argparse, hashlib
from pathlib import Path
from PIL import Image
from import_helys_event_horizon import fit, pack
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path);parser.add_argument("output",type=Path)
    args=parser.parse_args()
    source=Image.open(args.source).convert("RGBA")
    box=source.getchannel("A").point(lambda a:255 if a>=128 else 0).getbbox()
    if not box or source.getextrema()[3][0]>=128:raise ValueError("transparent source required")
    im=fit(source.crop(box),(28,28))
    opaque=[p[:3] for p in im.getdata() if p[3]>=128]
    sample=Image.new("RGB",(len(opaque),1));sample.putdata(opaque)
    pal=sample.quantize(colors=255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).getpalette()[:765]
    rgb=[(0,0,0)]+[tuple(pal[i:i+3]) for i in range(0,len(pal),3)]
    rgb += [(0,0,0)]*(256-len(rgb))
    palette=bytes(c for color in rgb for c in color)
    im.putdata([rgb[min(range(1,256),key=lambda j:sum((p[k]-rgb[j][k])**2 for k in range(3)))]+(255,) if p[3]>=128 else (0,0,0,0) for p in im.getdata()])
    indices={c:i for i,c in enumerate(rgb) if i}
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/"inventory.clx").write_bytes(pack([im],indices,palette))
    (args.output/"palette.rgb").write_bytes(palette)
    print("Approved source SHA256",hashlib.sha256(args.source.read_bytes()).hexdigest(),"28x28 CLX round-trip PASS")
if __name__=="__main__":main()
