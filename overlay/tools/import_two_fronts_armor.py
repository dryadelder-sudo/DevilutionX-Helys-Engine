"""Reproduce the two additional Marine armor motion sets from maintainer-supplied
TwoFronts_0.94_prerelease.zip. The existing Light CLX is not modified.
The source-index layout and direction order follow the original P7a/P7c MK1
assembler. Heavy uses only the first 283 (ground walking) PCK entries.
"""
import argparse
import io
import itertools
import struct
import zipfile
from pathlib import Path
from PIL import Image

SIZE = (32, 40)
DIRS = (3, 4, 5, 6, 7, 0, 1, 2)
ORDER = ((0,2,3,1),)*3 + ((0,1,2,3),) + ((1,2,3,0),)*3 + ((0,1,2,3),)
VISUALS = ("unarmed", "pistol", "sniper", "gatling", "shield", "pistol_shield")
STATES = {"idle":1, "walk":8, "attack":6, "hit":6, "block":6, "cast":6, "death":3}

def read_png(z, name):
    return Image.open(io.BytesIO(z.read("TwoFronts/Resources/" + name))).convert("RGBA")

def layers(z, tier):
    return [read_png(z, f"Armor/Amphibious/battle_{tier}/{i:03}.png") for i in range(275 if tier == 1 else 283)]

def heavy_layers(z, palette):
    tab = z.read("TwoFronts/UNITS/XTF_FLIGHT_ARMOR.TAB")
    pck = z.read("TwoFronts/UNITS/XTF_FLIGHT_ARMOR.PCK")
    offsets = struct.unpack("<" + "I" * (len(tab)//4), tab)
    if len(offsets) != 9*283 or offsets[0] != 0:
        raise ValueError("unexpected ground/flight sprite layout")
    result = []
    for i in range(283):
        s = pck[offsets[i]:offsets[i+1]]
        pixels = bytearray(s[0]*32)
        j = 1
        while j < len(s):
            c = s[j]; j += 1
            if c == 255:
                break
            if c == 254:
                pixels.extend(bytes(s[j])); j += 1
            else:
                pixels.append(c)
        if c != 255 or len(pixels)>1280:
            raise ValueError(f"invalid PCK frame {i}")
        pixels.extend(bytes(1280-len(pixels)))
        im = Image.frombytes("P", SIZE, bytes(pixels))
        im.putpalette(palette); im.info["transparency"] = 0
        result.append(im.convert("RGBA"))
    return result

def compose(parts, order, torso_y=0):
    im = Image.new("RGBA", SIZE)
    for k in order:
        im.alpha_composite(parts[k], (0,torso_y if k==3 else 0))
    return im

def shift(im, dy):
    out = Image.new("RGBA", SIZE); out.alpha_composite(im,(0,dy));return out

def decode_sheet(path, rgb):
    b = path.read_bytes(); result = []
    for d in range(8):
        off = struct.unpack_from("<I",b,d*4)[0]
        n = struct.unpack_from("<I",b,off)[0]; frames = []
        for f in range(n):
            a,e = struct.unpack_from("<II",b,off+4+4*f)
            s = b[off+a+6:off+e]; q=[]; i=0
            while i<len(s):
                c=s[i];i+=1
                if c<128:q.extend([(0,0,0,0)]*c)
                elif c<191:
                    q.extend([tuple(rgb[s[i]*3:s[i]*3+3])+(255,)]*(191-c));i+=1
                else:
                    n=256-c;q.extend([tuple(rgb[x*3:x*3+3])+(255,) for x in s[i:i+n]]);i+=n
            if len(q)!=1280:raise ValueError("invalid existing CLX")
            im=Image.new("RGBA",SIZE);im.putdata(q);frames.append(im.transpose(Image.Transpose.FLIP_TOP_BOTTOM))
        result.append(frames)
    return result

def same(a,b):
    return all(x==y or not(x[3] or y[3]) for x,y in zip(a.getdata(),b.getdata()))

def shield_overlay(a,b):
    # Existing procedural shield colors, not copied/recolored armor.
    im=Image.new("RGBA",SIZE)
    colors={(35,90,151),(16,36,72),(95,192,226),(179,229,245)}
    im.putdata([y if x!=y and y[3] and y[:3] in colors else (0,0,0,0)
                for x,y in zip(a.getdata(),b.getdata())])
    return im

def encode(frames, root):
    rgb = [(0,0,0)] + sorted({p[:3] for sheet in frames.values() for ls in sheet for im in ls for p in im.getdata() if p[3]})
    if len(rgb)>256:raise ValueError("more than 255 opaque colors")
    indices={c:i for i,c in enumerate(rgb)}
    rgb.extend([(0,0,0)]*(256-len(rgb)))
    def frame(im):
        out=bytearray(struct.pack("<HHH",6,*SIZE))
        for y in range(39,-1,-1):
            values=[indices[p[:3]] if p[3] else -1 for p in (im.getpixel((x,y)) for x in range(32))]
            for v,group in itertools.groupby(values):
                n=len(list(group));out.append(n if v<0 else 191-n)
                if v>=0:out.append(v)
        return out
    def lst(images):
        data=[frame(im) for im in images];offsets=[4*(len(data)+2)]
        for b in data:offsets.append(offsets[-1]+len(b))
        return struct.pack("<"+"I"*(len(offsets)+1),len(data),*offsets)+b"".join(data)
    root.mkdir(parents=True,exist_ok=True)
    (root/"palette.rgb").write_bytes(bytes(c for p in rgb for c in p))
    for name,sheet in frames.items():
        data=[lst(ls) for ls in sheet]; offsets=[32]
        for b in data[:-1]:offsets.append(offsets[-1]+len(b))
        (root/(name+".clx")).write_bytes(struct.pack("<8I",*offsets)+b"".join(data))
    for name,sheet in frames.items():
        decoded=decode_sheet(root/(name+".clx"),(root/"palette.rgb").read_bytes())
        assert all(same(a,b) for l,m in zip(sheet,decoded) for a,b in zip(l,m))
    return sum(len(ls) for sh in frames.values() for ls in sh)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path);parser.add_argument("assets",type=Path)
    args=parser.parse_args()
    base=args.assets/"mk1"/"motion"
    with zipfile.ZipFile(args.archive) as z:
        a,mid=layers(z,1),layers(z,2)
        pal=Image.open(io.BytesIO(z.read("TwoFronts/Resources/Armor/Amphibious/battle_2/032.png"))).getpalette()
        heavy=heavy_layers(z,pal)
        rgb=(base/"palette.rgb").read_bytes()
        idle=decode_sheet(base/"unarmed_idle.clx",rgb);walk=decode_sheet(base/"unarmed_walk.clx",rgb)
        for nd,d in enumerate(DIRS):
            assert same(compose([a[d],a[8+d],a[16+d],a[32+d]],ORDER[d]), idle[nd][0])
            for f in range(8):
                q=40+24*d
                assert same(compose([a[q+f],a[q+8+f],a[q+16+f],a[32+d]],ORDER[d],(1,0,-1,0)[f%4]),walk[nd][f])
        shield=decode_sheet(base/"shield_idle.clx",rgb)
        shields=[shield_overlay(idle[n][0],shield[n][0]) for n in range(8)]
        hands={}
        for typ in ("pistol","sniper","gatling"):
            for d in range(8):
                idx=(d+(typ=="gatling"))%8
                hands[typ,d]=read_png(z,f"Weapons/SonoLaser/{typ.title()}/"+("weapon_" if typ=="gatling" else "")+f"hand_{idx}.png")
        for name,src in (("mk2",mid),("mk3",heavy)):
            all_frames={}
            for visual in VISUALS:
                typ=visual.split("_")[0]; armed=typ in ("pistol","sniper","gatling")
                for state,default_count in STATES.items():
                    count=2 if armed and state=="attack" else default_count
                    sheet=[]
                    for nd,d in enumerate(DIRS):
                        seq=[]
                        for f in range(count):
                            if state=="death":
                                seq.append(src[264+f]);continue
                            dy=0
                            if state=="walk":
                                q=40+24*d
                                parts=[src[q+f],src[q+8+f],src[q+16+f],src[32+d]]
                                # MK2 hips differ from MK1. MK3 is the same body with
                                # thrusters fused into multiple layers; use MK2 hips.
                                dy=mid[q+16+f].getbbox()[1]-mid[16+d].getbbox()[1]
                            else:
                                parts=[src[d],src[8+d],src[16+d],src[32+d]]
                            if armed:
                                a0,a1=(232,240) if typ=="pistol" else (248,256)
                                parts[0]=shift(src[a0+d],dy);parts[1]=shift(src[a1+d],dy)
                                hand=shift(hands[typ,d],dy)
                                parts.append(hand)
                                # Held sprite behind the nearer arm, matching standard layer order.
                                order=ORDER[d];order=order+(4,) if d==3 else order[:-1]+(4,order[-1])
                            else:
                                order=ORDER[d]
                                if state in ("cast","attack") and f in (2,3):
                                    parts[0]=src[232+d];parts[1]=src[240+d]
                            im=compose(parts,order,dy)
                            if "shield" in visual: im.alpha_composite(shields[nd],(0,dy))
                            # As in MK1, non-walk poses are derived from the source
                            # body and equipment, not extra hand-drawn animations.
                            bob={"hit":(0,1,1,1,0,0),"block":(0,0,1,0,0,0),"attack":(0,0,0,1,0,0)}.get(state)
                            if bob: im=shift(im,bob[f])
                            seq.append(im)
                        sheet.append(seq)
                    all_frames[f"{visual}_{state}"]=sheet
            print(name,encode(all_frames,args.assets/name/"motion"),"frames, verified lossless CLX roundtrip")
    print("MK1 idle/walk matched all 72 frames exactly; MK3 ground sprites only")
if __name__=="__main__":main()
