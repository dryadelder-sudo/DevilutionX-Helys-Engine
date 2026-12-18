#!/usr/bin/env python3
"""Convert authorized, untextured standalone GLB meshes to ARC1.
No level positions, game data, images, or scene geometry are emitted.
CLI input is a ZIP containing a GLB, and explicit node:kind selections.
For a combined wall mesh, --wall-module extracts one connected generic
elongated mesh module (not the scene's distribution of walls).
Requires numpy; scipy only for the optional wall-module selection.
"""
import argparse, json, struct, zipfile
from pathlib import Path
import numpy as np

def load_zip(path):
    with zipfile.ZipFile(path) as z:
        names=[n for n in z.namelist() if n.lower().endswith('.glb')]
        assert len(names)==1 and z.getinfo(names[0]).file_size<128*1024*1024
        raw=z.read(names[0])
    magic,version,length,jlen,jtype=struct.unpack_from('<5I',raw)
    assert magic==0x46546c67 and version==2 and length==len(raw) and jtype==0x4e4f534a
    doc=json.loads(raw[20:20+jlen])
    blen,btype=struct.unpack_from('<2I',raw,20+jlen)
    assert btype==0x004e4942 and 28+jlen+blen==len(raw)
    assert not doc.get('images') and not doc.get('textures')
    return doc, memoryview(raw)[28+jlen:]

def extract(doc,buf,node):
    def get_accessor(i,typ):
        a=doc['accessors'][i];v=doc['bufferViews'][a['bufferView']]
        n={'VEC3':3,'SCALAR':1}[typ];dtype={5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']]
        assert a['type']==typ and not a.get('sparse') and v.get('buffer',0)==0
        assert v.get('byteStride',np.dtype(dtype).itemsize*n)==np.dtype(dtype).itemsize*n
        off=v.get('byteOffset',0)+a.get('byteOffset',0)
        return np.frombuffer(buf,dtype=dtype,count=a['count']*n,offset=off).reshape(-1,n)
    def walk(i):
        n=doc['nodes'][i]
        assert not any(k in n for k in ('matrix','translation','rotation','scale','skin'))
        if 'mesh' in n:
            for p in doc['meshes'][n['mesh']]['primitives']:
                assert p.get('mode',4)==4
                # Door and gate panels are not part of the static shell.
                if any(s in n.get('name','').lower() for s in ('door','gate')) and p.get('material')==3:
                    continue
                xyz=get_accessor(p['attributes']['POSITION'],'VEC3')
                faces=get_accessor(p['indices'],'SCALAR').ravel() if 'indices'in p else np.arange(len(xyz))
                assert len(faces)%3==0 and faces.max()<len(xyz) and np.isfinite(xyz).all()
                mat=p.get('material',0)
                # Independent physical categories. No copied source textures.
                yield xyz[faces].reshape(-1,3,3), min(mat,4)
        for j in n.get('children',[]): yield from walk(j)
    parts=list(walk(node))
    return np.concatenate([p[0] for p in parts]),np.concatenate([np.full(len(p[0]),p[1],dtype=np.uint8) for p in parts])

def wall_module(tris,mats):
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    verts,inv=np.unique(np.rint(tris.reshape(-1,3)*1000).astype(np.int32),axis=0,return_inverse=True)
    f=inv.reshape(-1,3);rows=f.ravel();cols=f[:,[1,2,0]].ravel()
    n,labels=connected_components(coo_matrix((np.ones(len(rows)),(rows,cols)),shape=(len(verts),len(verts))).tocsr(),directed=False)
    counts=np.bincount(labels[f[:,0]]);picks=[]
    for i in range(n):
        v=verts[labels==i]/1000
        if not (96<=counts[i]<=320) or len(v)<4:continue
        xz=v[:,[0,2]]
        _,axes=np.linalg.eigh(np.cov(xz.T))
        s=np.ptp(xz@axes,axis=0);h=np.ptp(v[:,1])
        if .6<s[1]<2 and .16<s[0]<.5 and .45<h<1.4 and 2.5<s[1]/s[0]<7:
            picks.append((abs(s[1]-1.5)+abs(h-.9),i,axes))
    assert picks
    _,i,axes=min(picks,key=lambda q:(q[0],q[1]));m=labels[f[:,0]]==i
    v=tris[m].copy()
    # Long axis X, width Y, height Z; discard all source placement.
    xz=v[:,:,[0,2]]@axes[:,::-1]
    result=np.stack((xz[:,:,0],xz[:,:,1],v[:,:,1]),axis=-1)
    return result,np.zeros(len(result),dtype=np.uint8)

def encode(tris,mats,kind,already_local=False):
    if not already_local:
        p=tris[:,:,[0,2]]
        # Choose the tighter of two independent orthogonal frames.
        r=np.sqrt(.5);rot=p@np.array([[r,r],[-r,r]])
        if np.prod(np.ptp(rot.reshape(-1,2),axis=0)) < np.prod(np.ptp(p.reshape(-1,2),axis=0)):
            p=rot
        tris=np.stack((p[:,:,0],p[:,:,1],tris[:,:,1]),axis=-1)
    flat=tris.reshape(-1,3)
    lo=flat.min(axis=0);hi=flat.max(axis=0)
    center=(lo+hi)*.5;center[2]=lo[2]
    q=np.rint((tris-center)*1000).astype(np.int32)
    assert np.abs(q).max()<32768
    verts,inv=np.unique(q.reshape(-1,3),axis=0,return_inverse=True)
    faces=inv.reshape(-1,3)
    v=verts[faces].astype(np.int64)
    keep=np.any(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])!=0,axis=1)
    faces=faces[keep];mats=mats[keep]
    assert len(verts)<=65535 and 0<len(faces)<=20000
    # Remove unused vertices, retaining only this model's local geometry.
    used, remap=np.unique(faces.ravel(),return_inverse=True)
    verts=verts[used];faces=remap.reshape(-1,3)
    dims=np.ptp(verts,axis=0)
    assert np.all(dims>0) and np.all(dims<=32767)
    fb=np.empty((len(faces),7),dtype=np.uint8)
    fb[:,:6]=faces.astype('<u2').view('u1').reshape(-1,6);fb[:,6]=mats
    print('kind',kind,'vertices',len(verts),'triangles',len(faces),'size m',dims/1000)
    return struct.pack('<B3x3HII',kind,*dims,len(verts),len(faces))+verts.astype('<i2').tobytes()+fb.tobytes()

def main():
    p=argparse.ArgumentParser()
    p.add_argument('source');p.add_argument('output')
    p.add_argument('--node',action='append',default=[],help='node number:kind (1 building, 2 hall, 3 wall)')
    p.add_argument('--wall-module',type=int)
    args=p.parse_args()
    doc,buf=load_zip(args.source)
    parts=[]
    for s in args.node:
        n,k=map(int,s.split(':'));assert 1<=k<=3
        v,mat=extract(doc,buf,n);parts.append(encode(v,mat,k))
    if args.wall_module is not None:
        v,mat=wall_module(*extract(doc,buf,args.wall_module));parts.append(encode(v,mat,3,True))
    assert 0<len(parts)<=32
    Path(args.output).write_bytes(b'ARC1'+struct.pack('<I',len(parts))+b''.join(parts))
if __name__=='__main__': main()
