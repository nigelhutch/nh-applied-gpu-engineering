"""Validate captured or newly produced host-fixture results against an independent oracle."""
import csv, itertools, sys
from pathlib import Path
p=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name("historical-result.txt")
lines=p.read_text(encoding="utf-8-sig").splitlines()
assert lines[-1]=="TOTAL 84 OBSERVATION_ERRORS 0 ORIGINAL_CONTRACT 0 PROPOSED_CONTRACT 28 FILE_GATE_CONTRACT 28"
rows=list(csv.DictReader(lines[:-1]))
cases=("matched","stale","missing_pt","missing_other","extra","failed_callback","unsupported_callback")
keys=set(itertools.product(("2.16.0","2.17.0"),cases,("0","1"),("original","proposed","file_gate")))
seed="opA:existing:seed:1.250000;"
union="opA:disjoint:newA:2.500000;opA:existing:seed:1.250000;opB:different_op:newB:3.750000;"
invalid_merges=0
for r in rows:
    key=tuple(r[k] for k in ("version","case","payload","gate"))
    keys.remove(key)
    _,case,payload,gate=key
    valid=case=="matched"
    nonempty=payload=="1"
    accept=not valid if gate=="original" else valid
    expected={"validation":int(not valid),"accepted":int(accept),"exception":int(gate!="file_gate" and not accept),"returned_ok":int(accept),"manager_gets":int(gate!="file_gate" and accept),"contract":int(gate!="original"),"observation":1}
    assert all(r[k]==str(v) for k,v in expected.items()),(key,r,expected)
    assert r["actual_state"]==(union if accept and nonempty else seed),key
    assert r["expected_state"]==(union if valid and nonempty else seed),key
    invalid_merges+=int(gate=="original" and not valid and nonempty and r["actual_state"]!=seed)
assert not keys and len(rows)==84 and invalid_merges==12
print("84/84 observations; original 0/28 contracts, candidate 28/28, file-gate model 28/28; 12 original invalid nonempty merges.")
