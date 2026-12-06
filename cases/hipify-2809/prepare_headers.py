"""Create six isolated header overlays from a local pinned ROCm Git repository."""
import argparse, hashlib, json, subprocess
from pathlib import Path
HERE=Path(__file__).resolve().parent
m=json.loads((HERE/"header_sources.json").read_text(encoding="utf-8"))
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("upstream",type=Path,help="Local rocm-systems Git checkout containing the pinned commit")
p.add_argument("output",type=Path,help="New directory; must not exist")
a=p.parse_args()
def verify(b,r):
    if len(b)!=r["bytes"] or hashlib.sha256(b).hexdigest()!=r["sha256"]:
        raise ValueError("Content does not match pin: "+str(r))
    return b
def source(r):
    ref=r["ref"]+":"+r["source"]
    b=subprocess.check_output(["git","-C",str(a.upstream),"cat-file","blob",ref])
    obj=hashlib.sha1(b"blob "+str(len(b)).encode()+b"\x00"+b).hexdigest()
    if obj!=r["blob"]: raise ValueError("Git blob mismatch: "+ref)
    return verify(b,r)
def aliases(b,collision):
    marker=b"#include <hip/amd_detail/amd_hip_bf16.h>"
    if b.count(marker)!=1: raise ValueError("Unexpected header")
    pos=b.index(marker)+len(marker)
    nl=b"\r\n" if b[pos:pos+2]==b"\r\n" else b"\n"
    if b[pos:pos+len(nl)]!=nl: raise ValueError("Unexpected line ending")
    names=("hip_bfloat16","hip_bfloat162") if collision else ("hip_bfloat16_t","hip_bfloat162_t")
    lines=[b"#if defined(__cplusplus)",f"typedef __hip_bfloat16 {names[0]};".encode(),f"typedef __hip_bfloat162 {names[1]};".encode(),b"#endif"]
    return b[:pos+len(nl)]+nl.join(lines)+nl+b[pos+len(nl):]
if a.output.exists(): raise FileExistsError(a.output)
exact={r["relative"]:source(r) for r in m["exact"]}
runtime={r["relative"]:source(r) for r in m["runtime"]}
for r in m["generation_sources"]: source(r)
generated=(HERE/"generated/hip_version.h").read_bytes()
for name,orig,mode,gen in [
    ("exact_base",exact,"base",False),("exact_candidate",exact,"candidate",False),
    ("exact_collision",exact,"collision",False),("runtime_base",runtime,"base",False),
    ("configured_base",runtime,"base",True),("configured_candidate",runtime,"candidate",True)]:
    files=dict(orig)
    if mode!="base": files["hip/hip_bf16.h"]=aliases(files["hip/hip_bf16.h"],mode=="collision")
    if gen: files["hip/hip_version.h"]=generated
    pins={r["relative"]:r for r in m["overlay_pins"][name]}
    if set(files)!=set(pins): raise ValueError("Overlay file set mismatch: "+name)
    for path,b in files.items(): verify(b,pins[path])
    for path,b in files.items():
        dst=a.output/name/path
        dst.parent.mkdir(parents=True,exist_ok=True)
        dst.write_bytes(b)
print("Prepared six source-verified overlays; no upstream build or script executed.")
