"""Independent CPU/static audit of retained native C++ source-derived fixture.
No GPU, project imports, subprocess, writes except case-local audit JSON.
"""
from pathlib import Path
from decimal import Decimal, localcontext
import hashlib, json, re, math
p=Path(".")
checks=[]
def ck(cond,label):
    checks.append({"label":label,"pass":bool(cond)})
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def blob(path):
    b=path.read_bytes()
    return hashlib.sha1(b"blob "+str(len(b)).encode()+b"\0"+b).hexdigest()
fixture=(p/"fixture.cpp").read_text(encoding="utf-8")
main=(p/"main_SoftMax.cu").read_text(encoding="utf-8")
old=(p/"reporter_SoftMax.cu").read_text(encoding="utf-8")
hip=(p/"hip_math.h").read_text(encoding="utf-8")
for name,b in [("main_SoftMax.cu","57ac123b93ad865cf0c402822463aaba37153628"),("reporter_SoftMax.cu","f27d76256cdb3f5cc223fcebfc44370ed7371785"),("hip_math.h","2268f527dc1e46f5319651fbd52d94c0df4a4f57")]:
    ck(blob(p/name)==b,"actual Git blob SHA1 "+name)
def extract(s,lo,hi):
    return "\n".join(s.splitlines()[lo-1:hi])
me,ms=extract(main,95,107),extract(main,427,438)
oe,os=extract(old,92,104),extract(old,397,408)
ck(me==oe and ms==os,"both pinned revisions have exact equal helper bodies")
for namespace,epi,su in [("reporter",oe,os),("mainline",me,ms)]:
    ck(("namespace "+namespace+" {\nusing host_signature::__expf;\n"+su+"\n"+epi+"\n}") in fixture,namespace+" exact normalized source bodies")
ck("float __expf(float __x)" in hip and "double exp(double __x)" in hip,"inert version-tagged HIP signature types")
for name,anchor in [
("old htf half-only",'TORCH_CHECK(input_.scalar_type() == ScalarType::Half, "conversion is supported for Half type only")'),
("old htf persistent","if (dim_size <= 1024 && dim_size*sizeof(scalar_t) <= 4096)"),
("old persistent","if (dim_size <= 2048 && dim_size*sizeof(scalar_t) <= 8192)"),
("old typed reciprocal","smem_cache[0] = 1 / result;")]:
    ck(anchor in old,name)
for name,anchor in [
("current htf BF16","input_.scalar_type() == ScalarType::Half || input_.scalar_type() == ScalarType::BFloat16"),
("current persistent","return dim_size <= 2048 && dim_size * elem_size <= 8192;"),
("current htf no regvec","if (!half_to_float && at::cuda::detail::is_gfx1250"),
("vector at least two elements","vec_bytes / elem_size >= 2 && alignment >= vec_bytes"),
("vector bound","dim_size / (vec_bytes / elem_size) <= max_threads_per_row * kSoftmaxForwardRegVecMaxVecsPerThread"),
("alignment three quantities","get_alignment(output.const_data_ptr()), get_alignment(static_cast<size_t>(dim_size * elem_size))"),
("typed reciprocal","smem_cache[0] = 1 / result;"),
("regvec max four","kSoftmaxForwardRegVecMaxVecsPerThread = 4"),
("fast threads","kSoftmaxForwardGmemThreads = 512")]:
    ck(anchor in main,name)
ck("can_use_softmax_forward_reg_vec" not in old,"old version no RegVec route")
oracle=json.loads((p/"oracle.json").read_text())
details=[]
with localcontext() as ctx:
    ctx.prec=100
    for x,s in zip(oracle["xs"], oracle["vals"]):
        x=Decimal(x); d=(-x).exp(); supplied=Decimal(s)
        err=abs(d-supplied)/d
        ck(err<=Decimal("2e-39") and float(d)==float(supplied) and Decimal.from_float(float(x))==x,"Decimal reference and exact dyadic "+str(x))
        details.append({"x":str(x),"local_decimal":str(d),"supplied":s,"rel":str(err),"binary64":float(d).hex()})
ck("static const double refexp[]={"+",".join(oracle["vals"])+"};" in fixture,"compiled reference literal binding")
ck("static const double logits[]={"+",".join("-"+x for x in oracle["xs"])+"};" in fixture,"compiled exact input literal binding")
for name in ("build","test"):
    f=json.loads((p/(name+"_final.json")).read_text())
    ck(f["status"]=="COMPLETED_SUCCESS" and f["exit_code"]==0 and f["job_final"]["active"]==0 and f["inputs_unchanged"] and not f["timed_out"],"settled "+name)
r=(p/"native_result.txt").read_text(encoding="utf-8")
tf=json.loads((p/"test_final.json").read_text())
ck(sha(p/"native_result.txt")==tf["outputs"]["result.txt"]["sha256"] and (p/"native_result.txt").stat().st_size==tf["outputs"]["result.txt"]["bytes"],"native result pin independently matches receipt")
pattern=r"n=(\d+) motif=(\d+) baseline (\S+) sum (\S+) lost (\d+) denom-only (\S+) lost (\d+) numerator-only (\S+) lost (\d+) both (\S+) sum (\S+) lost (\d+) calls (\d+),(\d+),(\d+),(\d+)"
rows=[]
for line in r.splitlines():
    m=re.fullmatch(pattern,line)
    if not m: continue
    n,motif,b,bs,bl,d,dl,u,ul,c,cs,cl,bc,dc,uc,cc=m.groups()
    n,motif=int(n),int(motif); b,bs,d,u,c,cs=map(float,(b,bs,d,u,c,cs)); bl,dl,ul,cl,bc,dc,uc,cc=map(int,(bl,dl,ul,cl,bc,dc,uc,cc))
    ck(all(math.isfinite(i) for i in (b,bs,d,u,c,cs)) and c<=2e-14 and cs<=2e-14 and cl==0 and (bc,dc,uc,cc)==(2*n,n,n,0),"corrected row "+str((n,motif)))
    ck((b>1e-8 and d>1e-8 and u>1e-10) if motif!=2 else (b<=2e-14 and bs<=2e-14),"negative/equal row "+str((n,motif)))
    if motif==1:
        ck(bl>0 and dl==bl and ul==0,"tail negative "+str(n))
    rows.append({"n":n,"motif":motif,"baseline_rel":b,"baseline_sum_error":bs,"baseline_lost":bl,"denom_only_rel":d,"num_only_rel":u,"both_rel":c,"both_sum_error":cs})
ck({(x["n"],x["motif"]) for x in rows}=={(n,m) for n in (1025,1026,1536,4096,4097,16384,131072) for m in range(3)} and len(rows)==21,"exact row coverage")
ck("TOTAL checks PASS=159 FAIL=0" in r and "FAIL " not in r,"native assertion total")
out={"scope":"independent CPU/static evidence audit; not GPU validation","checks":checks,"pass":sum(c["pass"] for c in checks),"fail":sum(not c["pass"] for c in checks),"oracle":details,"rows":rows,"max_both_relative":max(x["both_rel"] for x in rows),"max_both_sum_error":max(x["both_sum_error"] for x in rows),"max_baseline_moderate_relative":max(x["baseline_rel"] for x in rows if x["motif"]==0),"max_lost":max(x["baseline_lost"] for x in rows)}
(p/"AUDIT_RESULT.json").write_text(json.dumps(out, indent=2),encoding="utf-8")
print("Independent audit",out["pass"],"PASS",out["fail"],"FAIL")
for c in checks:
    if not c["pass"]: print(c["label"])
raise SystemExit(0 if not out["fail"] else 17)
