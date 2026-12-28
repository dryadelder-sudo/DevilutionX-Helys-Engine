#!/usr/bin/env python3
"""Reproduce the generic surface/sky assets from the reviewed local upstream files.
No mesh, level, source-game palette or BTSX sky data is included in the output.
"""
import argparse
import hashlib
import math
from pathlib import Path
import struct
import zlib

def git_blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode()+data).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dungeontex",type=Path)
    parser.add_argument("hellsky",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    textures=args.dungeontex.read_bytes()
    sky=args.hellsky.read_bytes()
    if git_blob(textures)!="740bb39cb1df17005f8603c0e03ce916b30908b3" or git_blob(sky)!="bc149616fe61d916cfb8268a91078cfb28a02686":
        raise SystemExit("Unexpected upstream revision; review provenance first")
    args.output.mkdir(parents=True,exist_ok=True)
    if textures[:4]!=b"FPT1":raise ValueError("FPT1")
    count=struct.unpack_from("<I",textures,4)[0]
    pos=8
    groups={}
    for _ in range(count):
        start=pos
        length=textures[pos];pos+=1
        name=textures[pos:pos+length].decode();pos+=length
        width,height,_,_=struct.unpack_from("<HHff",textures,pos)
        pos+=12+width*height*3
        if pos>len(textures):raise ValueError("truncation")
        groups.setdefault(name.split("/")[0],[]).append(textures[start:pos])
    if pos!=len(textures) or count!=33:raise ValueError("texture count")
    for group,records in groups.items():
        chunk=[];size=8;index=0
        def emit():
            (args.output/f"{group}-{index}.fpt").write_bytes(b"FPT1"+struct.pack("<I",len(chunk))+b"".join(chunk))
        for entry in records:
            if chunk and size+len(entry)>800000:
                emit();index+=1;chunk=[];size=8
            chunk.append(entry);size+=len(entry)
        if chunk:emit()
    if sky[:4]!=b"FPS1":raise ValueError("sky")
    size,rows=struct.unpack_from("<HH",sky,4)
    packed_len=struct.unpack_from("<I",sky,776)[0]
    cube=zlib.decompress(sky[780:780+packed_len])
    if len(cube)!=size*(4*rows+size):raise ValueError("sky size")
    # Same generic cube directions as upstream fp_sky.cpp Lookup. Reproject
    # the generated indices to a panorama and discard the source palette.
    w,h=1024,256;lo=-math.pi/16;hi=math.pi/2
    result=bytearray(w*h)
    for y in range(h):
        elev=hi-(hi-lo)*(y+.5)/h;z=math.sin(elev);r=math.cos(elev)
        for x in range(w):
            a=2*math.pi*(x+.5)/w;dx=r*math.cos(a);dy=r*math.sin(a);ax=abs(dx);ay=abs(dy)
            if z>=ax and z>=ay: face=4;u=dx/z;v=dy/z
            elif ax>=ay: face=0 if dx>0 else 2;u=dy/dx;v=-z/dx if dx>0 else z/dx
            else: face=1 if dy>0 else 3;u=-dx/dy;v=-z/dy if dy>0 else z/dy
            col=max(0,min(size-1,int((u+1)*size*.5)))
            row=max(0,min((size if face==4 else rows)-1,int((v+1)*size*.5)))
            result[y*w+x]=cube[face*size*rows+row*size+col]
    (args.output/"hellsky.khs").write_bytes(b"KHS1"+struct.pack("<HH",w,h)+result)

if __name__=="__main__":
    main()
