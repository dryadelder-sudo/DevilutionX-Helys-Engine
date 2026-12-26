#!/usr/bin/env python3
"""Rehydrate the exact reviewed overlay from the immutable, licensed 0.8 source release."""
import hashlib,json,shutil,stat,sys,zipfile
from pathlib import Path,PurePosixPath

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
manifest,archive,public,out=map(Path,sys.argv[1:])
m=json.loads(manifest.read_text())
if digest(archive)!=m['baseline_archive_sha256']:
    raise SystemExit('Baseline source archive digest mismatch')
if out.exists():raise SystemExit('Output directory must not exist')
out.mkdir(parents=True)
try:
    with zipfile.ZipFile(archive) as z:
        names=z.namelist()
        if len(set(names))!=len(names):raise ValueError('duplicate archive entries')
        for path,h in m['base'].items():
            rel=PurePosixPath(path)
            if rel.is_absolute() or '..' in rel.parts or '\\' in path:raise ValueError(path)
            info=z.getinfo('diablo-first-person/'+path)
            if info.is_dir() or stat.S_ISLNK(info.external_attr>>16):raise ValueError(path)
            data=z.read(info)
            if hashlib.sha256(data).hexdigest()!=h:raise ValueError('Baseline mismatch: '+path)
            dest=out.joinpath(*rel.parts);dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
    shutil.copytree(public/'overlay',out,dirs_exist_ok=True)
    shutil.copy2(public/'LICENSE.md',out/'LICENSE.md')
    shutil.copytree(public/'notices',out/'HELYS-NOTICES',dirs_exist_ok=True)
    files={p.relative_to(out).as_posix():digest(p) for p in out.rglob('*') if p.is_file()}
    actual=hashlib.sha256(json.dumps(files,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    if len(files)!=m['prepared_files'] or actual!=m['prepared_tree_sha256']:raise ValueError('Prepared tree mismatch')
    if any(p.lower().endswith(('.pfx','.jks','.keystore','.p12','.mpq','.glb')) for p in files):raise ValueError('Forbidden file type')
    print(f"Verified {len(files)} source files; exact public snapshot {m['public_commit']}, manifest {actual}")
except Exception:
    shutil.rmtree(out)
    raise
