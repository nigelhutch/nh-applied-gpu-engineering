import ast, json, hashlib, re, os, posixpath, tomllib, copy
from pathlib import Path
from types import SimpleNamespace as NS
from typing import Sequence
from collections import deque
R=Path(__file__).resolve().parent
def read(n):return (R/n).read_text(encoding="utf-8-sig")
def parse(n):return ast.parse(read(n))
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def exec_nodes(nodes, ns):
    # Reviewed specific AST nodes only; no module imports/main entry points.
    tree=ast.Module(body=ast.parse("from __future__ import annotations").body+nodes,type_ignores=[])
    exec(compile(ast.fix_missing_locations(tree),"<pinned reviewed definitions>","exec"),ns)
checks=[]
def ck(name,observed,expected):
    checks.append(dict(name=name,observed=observed,expected=expected,pass_=observed==expected))
def funcs(file,names):
    nodes=[n for n in parse(file).body if isinstance(n,ast.FunctionDef) and n.name in names]
    assert {n.name for n in nodes}==set(names)
    return nodes
ns={"re":re,"os":os,"Sequence":Sequence}
patterns=[n for n in parse("head/build_tools/_therock_utils/pattern_match.py").body if isinstance(n,ast.ClassDef) and n.name in {"RecursiveGlobPattern","MatchPredicate"}]
assert len(patterns)==2
exec_nodes(patterns,ns)
pred=ns["MatchPredicate"]
defaults=[n for n in parse("head/build_tools/_therock_utils/artifact_builder.py").body if isinstance(n,ast.Expr) and isinstance(n.value,ast.Call) and isinstance(n.value.func,ast.Name) and n.value.func.id=="ComponentDefaults"]
default={}
for n in defaults:
    name=ast.literal_eval(n.value.args[0]);default[name]={k.arg:ast.literal_eval(k.value) for k in n.value.keywords}
pkg="source/head/build_tools/build_python_packages.py"
# Exact reviewed classifier; detector uses only virtual fixture paths and inert fake subprocess.
class FakePath:
    def __init__(self,p,files): self.p=p;self.files=files
    def __truediv__(self,sub):return FakePath(posixpath.join(self.p,sub),self.files)
    def glob(self,pat):
        assert pat=="*/libomp.so"
        return [FakePath(s,self.files) for s in self.files if posixpath.dirname(posixpath.dirname(s))==self.p and posixpath.basename(s)=="libomp.so"]
    def is_file(self):return self.p in self.files
    def __lt__(self,o):return self.p<o.p
    @property
    def parent(self):return FakePath(posixpath.dirname(self.p),self.files)
    @property
    def name(self):return posixpath.basename(self.p)
    def __str__(self):return self.p
class FakeProcess:
    class SubprocessError(Exception):pass
    calls=[]
    @staticmethod
    def run(args,**kw):
        # No real process; explicit controlled synthetic identity.
        FakeProcess.calls.append(args)
        return NS(stdout="x86_64-unknown-linux-gnu\n")
ns.update(subprocess=FakeProcess)
exec_nodes(funcs(pkg,{"core_artifact_filter","discover_llvm_host_triple"}),ns)
core=ns["core_artifact_filter"];detect=ns["discover_llvm_host_triple"]
exclude_nodes=[n for n in ast.walk(parse(pkg)) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute) and n.func.attr=="filter_artifacts" and n.args and isinstance(n.args[0],ast.Name) and n.args[0].id=="core_artifact_filter"]
assert len(exclude_nodes)==1
core_excl=ast.literal_eval(next(k.value for k in exclude_nodes[0].keywords if k.arg=="excludes"))
llvm_desc=tomllib.loads(read("source/head/compiler/artifact-amd-llvm.toml"))["components"]
blas_desc=tomllib.loads(read("source/head/third-party/host-blas/artifact-host-OpenBLAS.toml"))["components"]
order=["lib","run","dbg","dev","sys","doc","test"]
def classify(descriptor,stage,path):
    for component in order:
        if stage not in descriptor.get(component,{}):continue
        d=descriptor[component][stage];df=default[component] if d.get("default_patterns",True) else {}
        inc=d.get("include",[])+df.get("includes",[])
        exc=d.get("exclude",[])+df.get("excludes",[])
        if pred(inc,exc,d.get("force_include",[])).matches(path,None):return component
    return "unmatched"
triple="x86_64-unknown-linux-gnu"
class_rows=[]
for descriptor,stage,artifact,paths in [
    (llvm_desc,"compiler/amd-llvm/stage","amd-llvm",[
    ("lib/llvm/lib/libomp.so","lib",True),
    ("lib/llvm/lib/"+triple+"/libomp.so","lib",True),
    ("lib/llvm/lib/"+triple+"/libomp.so.5","lib",True),
    ("lib/llvm/lib/aarch64-unknown-linux-gnu/libomp.so","lib",True),
    ("lib/llvm/lib/"+triple+"/libomp.a","dev",False),
    ("lib/llvm/lib/cmake/openmp/openmp-config.cmake","dev",False),
    ("lib/llvm/include/omp.h","dev",False),
    ("lib/llvm/bin/clang","run",True)]),
    (blas_desc,"third-party/host-blas/host-blas/stage","host-blas",[
    ("lib/host-math/lib/librocm-openblas.so.0","lib",True),
    ("lib/host-math/lib/librocm-openblas.a","dev",False),
    ("lib/host-math/lib/cmake/OpenBLAS/cblas-config.cmake","dev",False)]),
    (blas_desc,"third-party/host-blas/host-blas64/stage","host-blas",[
    ("lib/host-math/lib/librocm-openblas64.so.0","lib",True),
    ("lib/host-math/lib/librocm-openblas64.a","dev",False),
    ("lib/host-math/lib/cmake/OpenBLAS64/cblas64-config.cmake","dev",False)])]:
    for path,exp_component,exp_core in paths:
        component=classify(descriptor,stage,path)
        selected=core(NS(name=artifact,component=component)) and pred([],core_excl).matches(path,None)
        ck("classify "+path,component,exp_component);ck("core "+path,selected,exp_core)
        class_rows.append([artifact,stage,path,component,selected])
for name,c,expect in [("amd-llvm","lib",True),("amd-llvm","dev",False),("amd-llvm","run",True),("host-blas","dbg",False),("host-blas","lib",True),("host-suite-sparse","lib",True),("host-blas64","lib",False),("unknown","lib",False)]:
    ck("core exact name/component "+name+"/"+c,core(NS(name=name,component=c)),expect)
def detection(label,entries,exp):
    FakeProcess.calls=[]; catalog=NS(artifact_basedirs=[(NS(name=n,component=c),FakePath("root",set(files))) for n,c,files in entries])
    ck("triple "+label,detect(catalog),exp)
    ck("triple "+label+" no subprocess fallback",len(FakeProcess.calls),0)
libroot="root/lib/llvm/lib/"
detection("unversioned", [("amd-llvm","lib",[libroot+triple+"/libomp.so"])],triple)
detection("versioned-only", [("amd-llvm","lib",[libroot+triple+"/libomp.so.5"])],None)
detection("flat-only", [("amd-llvm","lib",[libroot+"libomp.so"])],None)
detection("wrong component", [("amd-llvm","dev",[libroot+triple+"/libomp.so"])],None)
detection("wrong artifact", [("host-blas","lib",[libroot+triple+"/libomp.so"])],None)
detection("multiple", [("amd-llvm","lib",[libroot+triple+"/libomp.so",libroot+"aarch64-unknown-linux-gnu/libomp.so"])],"aarch64-unknown-linux-gnu")
# Real source anchors and POSIX relative path arithmetic; not ELF inspection.
compiler=read("source/head/compiler/CMakeLists.txt");wrapper=read("source/head/third-party/host-blas/CMakeLists.txt")
subproj=read("source/head/cmake/therock_subproject.cmake")
suite=read("source/head/third-party/SuiteSparse/CMakeLists.txt")
llvmconf=read("llvm/openmp/runtime/openmp-config.cmake.in")
llvmrt=read("llvm/openmp/runtime/src/CMakeLists.txt")
patch=read("head/patches/third-party/host-blas/0001-Remove-hardcoded-Zi-and-DEBUG-flags-from-CMake.patch")
for label,src,needle in [
    ("LLVM per-target",compiler,"-DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=${THEROCK_CONDITION_IS_NON_WINDOWS}"),
    ("LLVM runtime path",compiler,'set(THEROCK_LLVM_RPATH_WITH_TRIPLE "lib/llvm/lib/${THEROCK_LLVM_HOST_TRIPLE}")'),
    ("both interfaces",compiler,"INTERFACE_INSTALL_RPATH_DIRS"),
    ("Linux only",wrapper,"if(NOT WIN32)"),
    ("runtime dependency",wrapper,"set(_host_blas_runtime_deps RUNTIME_DEPS amd-llvm)"),
    ("link inheritance",subproj,"set(_interface_link_dirs ${_private_link_dirs} ${_declared_link_dirs})"),
    ("rpath inheritance",subproj,"set(_private_install_rpath_dirs ${ARG_INSTALL_RPATH_DIRS} ${_interface_install_rpath_dirs})"),
    ("linker path",subproj,"-Wl,-rpath-link"),
    ("OpenMP target",llvmconf,"INTERFACE_LINK_LIBRARIES OpenMP::omp"),
    ("LLVM install config",llvmrt,"../openmp-config.cmake.in"),
    ("patch unrelated",patch,'-  set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} /Zi")'),
    ("patch unrelated linker",patch,'-  set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} /DEBUG /OPT:REF /OPT:ICF")'),
    ("wheel core per-target",read(pkg),'core.rpath_dep(core, f"lib/llvm/lib/{host_triple}")'),
    ("wheel libs per-target",read(pkg),'lib.rpath_dep(core, f"lib/llvm/lib/{host_triple}")')]:
    ck("source "+label,needle in src,True)
ck("LP/IL runtime declaration count",wrapper.count("${_host_blas_runtime_deps}"),2)
ck("LP/IL rpath declaration count",wrapper.count("${_host_blas_rpath_dirs}"),2)
ck("SuiteSparse runtime host-blas mention",bool(re.search(r"RUNTIME_DEPS\s+therock-host-blas",suite)),True)
rpath_rows=[]
for variant in ["LP64","ILP64"]:
    for libdir,expect in [("lib/llvm/lib","$ORIGIN/../../llvm/lib"),("lib/llvm/lib/"+triple,"$ORIGIN/../../llvm/lib/"+triple)]:
        path="$ORIGIN/"+posixpath.relpath(libdir,"lib/host-math/lib")
        ck(variant+" expected relative RPATH "+libdir,path,expect)
        ck(variant+" normalized closure "+libdir,posixpath.normpath(posixpath.join("lib/host-math/lib",path.replace("$ORIGIN/",""))),libdir)
        rpath_rows.append([variant,libdir,path])
# Full topology stage regression with exact reviewed methods and independent graph algorithm.
topfile="source/head/build_tools/_therock_utils/build_topology.py"
methods={"get_artifacts_in_group","get_inbound_artifacts","_collect_transitive_artifact_deps","get_produced_artifacts","is_artifact_disabled_on_platform","is_artifact_disabled_on_processor","get_artifact_feature_name","get_build_order","get_source_sets_for_stage"}
cl=next(n for n in parse(topfile).body if isinstance(n,ast.ClassDef) and n.name=="BuildTopology")
selected=[n for n in cl.body if isinstance(n,ast.FunctionDef) and n.name in methods]
assert {n.name for n in selected}==methods
cl=ast.ClassDef(name="ReviewedTopologyMethods",bases=[],keywords=[],body=selected,decorator_list=[])
tns={};exec_nodes([cl,*funcs("source/head/build_tools/configure_stage.py",{"get_stage_features"})],tns)
T=tns["ReviewedTopologyMethods"];features=tns["get_stage_features"]
head_text=read("source/head/BUILD_TOPOLOGY.toml")
old='[artifacts.amd-llvm]\nartifact_group = "compiler"\ntype = "target-neutral"\nartifact_deps = ["sysdeps"]'
new=old[:-1]+', "base"]'
assert head_text.count(old)==1
candidate=head_text.replace(old,new)
head=tomllib.loads(head_text);cand=tomllib.loads(candidate)
base=tomllib.loads(read("source/base/BUILD_TOPOLOGY.toml"))
def objmap(records,defaults):
    return {k:NS(**(defaults|v|{"name":k})) for k,v in records.items()}
def make(data):
    t=T()
    t.artifacts=objmap(data["artifacts"],{"artifact_deps":[],"feature_name":None,"disable_platforms":[],"disable_platforms_if_flags_not_set":{},"disable_processors":[]})
    t.artifact_groups=objmap(data["artifact_groups"],{"artifact_group_deps":[],"source_sets":[]})
    t.build_stages=objmap(data["build_stages"],{})
    t.source_sets=objmap(data["source_sets"],{"disable_platforms":[]})
    return t
def closure(g,seeds):
    found=set(seeds);q=deque(seeds)
    while q:
        for d in g[q.popleft()]:
            if d not in found:found.add(d);q.append(d)
    return found
def independent(data,stage):
    arts=data["artifacts"];groups=data["artifact_groups"];sg=set(data["build_stages"][stage]["artifact_groups"])
    prod={n for n,a in arts.items() if a["artifact_group"] in sg}
    depgroups={d for g in sg for d in groups[g].get("artifact_group_deps",[])}
    seed=prod|{n for n,a in arts.items() if a["artifact_group"] in depgroups}
    graph={n:a.get("artifact_deps",[]) for n,a in arts.items()}
    return prod,closure(graph,seed)-prod
def setlist(x):return sorted(x)
th,tc,tb=make(head),make(cand),make(base)
ck("narrow candidate supported single existing artifact_deps edit",[n for n in head["artifacts"] if head["artifacts"][n]!=cand["artifacts"][n]],["amd-llvm"])
ck("bootstrap compiler stage produces base","base" in th.get_produced_artifacts("compiler-runtime"),True)
ck("compiler stage produces amd-llvm","amd-llvm" in th.get_produced_artifacts("compiler-runtime"),True)
ck("candidate source stage includes base rocm-cmake",any("rocm-cmake" in getattr(x,"submodules",[]) for x in tc.get_source_sets_for_stage("compiler-runtime","linux")),True)
ck("stage order preserved",tc.get_build_order(),th.get_build_order())
stage_rows=[]
for stage in head["build_stages"]:
    hp,hi=independent(head,stage);cp,ci=independent(cand,stage)
    ck(stage+" current independent inbound",setlist(th.get_inbound_artifacts(stage)),setlist(hi))
    ck(stage+" candidate independent inbound",setlist(tc.get_inbound_artifacts(stage)),setlist(ci))
    ck(stage+" produced unchanged",setlist(tc.get_produced_artifacts(stage)),setlist(hp))
    ck(stage+" no removed inbound",setlist(hi-ci),[])
    ck(stage+" only possible added inbound base",setlist((ci-hi)-{"base"}),[])
    stage_rec={"stage":stage,"produced":len(hp),"head_inbound":len(hi),"candidate_inbound":len(ci),"added":setlist(ci-hi),"removed":setlist(hi-ci),"feature_changes":{}}
    for plat in ["linux","windows"]:
        hf=features(th,stage,plat,set(),"x86_64");cf=features(tc,stage,plat,set(),"x86_64")
        ck(stage+" "+plat+" feature removals",setlist(hf-cf),[])
        ck(stage+" "+plat+" only BASE may be added",setlist((cf-hf)-{"BASE"}),[])
        ck(stage+" "+plat+" stage sources unchanged",setlist(x.name for x in tc.get_source_sets_for_stage(stage,plat)),setlist(x.name for x in th.get_source_sets_for_stage(stage,plat)))
        stage_rec["feature_changes"][plat]=setlist(cf-hf)
    stage_rows.append(stage_rec)
ck("compiler-runtime bootstrap inbound unchanged",setlist(tc.get_inbound_artifacts("compiler-runtime")),setlist(th.get_inbound_artifacts("compiler-runtime")))
for plat in ["linux","windows"]:
    ck("compiler-runtime stage defaults unchanged "+plat,setlist(features(tc,"compiler-runtime",plat,set(),"x86_64")),setlist(features(th,"compiler-runtime",plat,set(),"x86_64")))
# Separate actual supported schema vs ideal Linux-only edge: no unsupported key introduced.
ck("current compiler direct deps",head["artifacts"]["amd-llvm"]["artifact_deps"],["sysdeps"])
ck("candidate compiler direct deps",cand["artifacts"]["amd-llvm"]["artifact_deps"],["sysdeps","base"])
ck("host-blas edge remains global",cand["artifacts"]["host-blas"]["artifact_deps"],["amd-llvm"])
ck("Windows still has host-blas feature",tc.is_artifact_disabled_on_platform(tc.artifacts["host-blas"],"windows",set()),False)
(R/"CANDIDATE_TOPOLOGY.toml").write_text(candidate,encoding="utf-8",newline="\n")
out=dict(scope="Source-extracted exact pure functions with synthetic path/record data; independent stage closure, no upstream import or package/build/runtime/ELF replay. Candidate supported schema single edge model, not integrated TheRock repair.",passed=sum(c["pass_"] for c in checks),total=len(checks),checks=checks,classifier_rows=class_rows,stage_rows=stage_rows,rpath_rows=rpath_rows)
(R/"RESULT.json").write_text(json.dumps(out,indent=2)+"\n",encoding="utf-8")
print(out["passed"],"/",out["total"])
if out["passed"]!=out["total"]:raise SystemExit(1)
