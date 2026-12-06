"""Materialize byte-exact public upstream source inputs into a fresh case copy."""
import argparse,hashlib,json,subprocess
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--repo",action="append",required=True,help="owner/repo=path to local Git checkout (repeat)")
a=p.parse_args(); repos=dict(x.split("=",1) for x in a.repo)
root=Path(__file__).resolve().parent
pins=json.loads((root/"source-pins.json").read_text(encoding="utf8"))
for x in pins:
    q=root/x["path"]
    if q.exists():raise FileExistsError(q)
for x in pins:
    b=subprocess.check_output(["git","-C",repos[x["repo"]],"cat-file","blob",x["ref"]+":"+x["source"]])
    blob=hashlib.sha1(b"blob "+str(len(b)).encode()+b"\x00"+b).hexdigest()
    if blob!=x["blob"] or hashlib.sha256(b).hexdigest()!=x["sha256"] or len(b)!=x["bytes"]:raise ValueError("Source pin mismatch: "+x["source"])
    q=root/x["path"];q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(b)
print("Verified",len(pins),"pinned public source files (no upstream scripts executed).")
