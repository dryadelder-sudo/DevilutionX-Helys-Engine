#!/usr/bin/env python3
"""Collect actual fetched sources and notices, without private repository data."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import tarfile

ROOT = Path(__file__).resolve().parents[1]
STATIC = ROOT / "android-project/app/src/main/static-assets"
REQUIRED = {"libsmackerdec", "sdl_audiolib", "libzt", "sdl2", "sdl_image",
            "libpng", "libsodium", "mpqfs", "sol2", "sheenbidi", "unordered_dense",
            "magic_enum", "asio", "lua", "bzip2"}
def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def is_notice(p):
    n = p.name.lower()
    return (n.startswith(("license", "licence", "copying", "copyright", "notice", "authors", "attribution"))
            or n in {"patents", "credits", "readme.license", "dr_mp3.h", "dr_wav.h", "function_ref.hpp"})

def copy_notices(src, dst):
    count = 0
    for p in sorted(src.rglob("*")):
        rel = p.relative_to(src)
        if any(part.startswith(".") for part in rel.parts) or not p.is_file() or p.is_symlink() or not is_notice(p):
            continue
        target = dst.joinpath(*(f"dir{part}" if part.startswith("_") else part for part in rel.parts))
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, target)
        count += 1
    return count

def metadata_filter(info):
    if ".git" in Path(info.name).parts:
        return None
    return info

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--deps", type=Path, required=True)
    parser.add_argument("--gradle-report", type=Path, required=True)
    parser.add_argument("--ndk", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--source-sha", required=True)
    parser.add_argument("--source-zip", type=Path, required=True)
    args = parser.parse_args()
    roots = {p.name[:-4].lower(): p for p in args.deps.glob("*-src") if p.is_dir()}
    if not REQUIRED <= roots.keys():
        raise SystemExit(f"Missing fetched sources: {sorted(REQUIRED-roots.keys())}; found {sorted(roots)}")
    legal = STATIC / "redistribution"
    if legal.exists():
        shutil.rmtree(legal)
    legal.mkdir(parents=True)
    for name in ("LICENSE.md", "MODIFICATION-NOTICE.txt", "REDISTRIBUTION.md", "HELYS-NOTICE.txt"):
        shutil.copyfile(ROOT / name, legal / name)
    shutil.copytree(ROOT / "THIRD-PARTY-NOTICES", legal / "inherited-notices")
    inherited_deps = legal / "inherited-notices/_deps"
    inherited_deps.rename(inherited_deps.with_name("deps"))
    for name in ("architecture", "town-volume-notices"):
        for p in (STATIC / name).glob("*"):
            if p.is_file() and (is_notice(p) or p.name.lower().startswith("readme")):
                target = legal / "credits" / name / p.name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(p, target)
    counts = {name: copy_notices(path, legal / "native" / name) for name, path in sorted(roots.items())}
    for name in ("libsmackerdec", "sdl_audiolib", "libzt"):
        if not counts[name]:
            raise SystemExit(f"No notices in {name}")
    assert (roots["sdl_audiolib"] / "src/aulib_log.h").read_bytes() == (ROOT / "3rdParty/SDL_audiolib/aulib_log.h").read_bytes(), "audio patch mismatch"
    # Preserve NDK redistributable toolchain notices, not SDK binaries.
    ndk_count = 0
    for p in args.ndk.glob("NOTICE*"):
        if p.is_file():
            target = legal / "ndk" / p.name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(p, target)
            ndk_count += 1
    llvm = args.ndk / "toolchains/llvm/prebuilt"
    if llvm.is_dir():
        ndk_count += copy_notices(llvm, legal / "ndk/toolchain")
    if not ndk_count:
        raise SystemExit("No NDK notice found")
    if not (args.gradle_report / "resolved.json").is_file():
        raise SystemExit("Missing Gradle resolution report")
    shutil.copytree(args.gradle_report, legal / "android")
    report = {"source_commit": args.source_sha, "source_zip_sha256": digest(args.source_zip),
              "native_fetched_sources": counts, "ndk_notice_files": ndk_count,
              "status": "Private build evidence; not public release authorization",
              "gradle": json.loads((args.gradle_report / "resolved.json").read_text())}
    (legal / "DEPENDENCIES.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tarfile.open(args.output, "w:gz", compresslevel=5) as tar:
        for name, path in sorted(roots.items()):
            tar.add(path, arcname=f"fetchcontent/{path.name}", filter=metadata_filter)
        tar.add(legal, arcname="notices", filter=metadata_filter)
        tar.add(ROOT / "3rdParty/SDL_audiolib/aulib_log.h", arcname="patches/aulib_log.h")
        tar.add(args.source_zip, arcname="engine-source.zip")
    print(f"Collected {len(roots)} fetched source trees; {sum(counts.values())} native notice files; {ndk_count} NDK notices")
    print(f"Archive SHA256: {digest(args.output)}")

if __name__ == "__main__":
    main()
