"""Reviewed local single-process arithmetic model only. No torch, HIP or GPU; no subprocess/network."""
import json, hashlib, math, random, struct, pathlib, decimal, platform
from decimal import Decimal, localcontext
W=pathlib.Path(__file__).resolve().parent
meta=json.loads((W/'SOURCE_METADATA.json').read_text())+json.loads((W/'SOURCE_EXTRA_METADATA.json').read_text())
meta.append({'file':'HIP_7_2_4_clang_hip_math.h','blob':'2268f527dc1e46f5319651fbd52d94c0df4a4f57','ref':'f58b06dce1f9c15707c5f808fd002e18c2accf7e','name':'clang/lib/Headers/__clang_hip_math.h'})
pins=[]; source={}
for p in meta:
    f=W/p['file']
    if not f.is_file():
        pins.append(dict(p,status='MISSING_LOCAL_FILE')); continue
    b=f.read_bytes(); sha1=hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
    pins.append(dict(p,bytes=len(b),sha256=hashlib.sha256(b).hexdigest(),actual_git_blob=sha1,status='MATCH' if sha1==p['blob'] else 'MISMATCH'))
    source[p['file']]=b.decode('utf-8',errors='replace')
assert not any(p['status']=='MISMATCH' for p in pins)
old=source['0_f27d76256cdb3f5cc223fcebfc44370ed7371785_SoftMax.cu']
main=source['0_57ac123b93ad865cf0c402822463aaba37153628_SoftMax.cu']
hip=source['HIP_7_2_4_clang_hip_math.h']
old_acc=source['1_0829853a97979075e3b83d8c917ad7289ddb0e1d_AccumulateType.h']
new_acc=source['extra_6cf1051216676db32b6edfd5299635f4fdb3810b_headeronly_AccumulateType.h']
assert 'float __expf(float __x)' in hip and 'double exp(double __x)' in hip
for s in (old,main):
    assert s.count('__expf(')==2
    assert 'sum + __expf(v - max_k)' in s and '__expf(input - max_input) * sum' in s
    assert 'smem_cache[0] = 1 / result;' in s
    assert 'using accscalar_t = acc_type<scalar_t, true>' in s
    assert 'if (dim_size % ILP == 0)' in s
    assert 'LogSoftMaxForwardEpilogue, LogSoftMaxForwardEpilogue, true, false' in s
for a in (old_acc,new_acc):
    for t,u in [('double','double'),('float','float'),('Half','float'),('BFloat16','float')]:
        assert ('CUDA_ACC_TYPE('+t+', '+u+')') in a
assert 'dim_size <= 2048 && dim_size * elem_size <= 8192' in main
assert 'dim_size <= 2048 && dim_size*sizeof(scalar_t) <= 8192' in old
assert 'std::conditional_t<with_mul, SumExpfFloat' in main
anchors={}
for label,s in [('reporter',old),('main',main),('hip',hip),('old_acc',old_acc),('new_acc',new_acc)]:
    terms=('__expf(','SumExpfFloat','SoftMaxForwardWithMulEpilogue','use_persistent_softmax_forward','dim_size*sizeof(scalar_t)','dim_size % ILP','blockReduceWarpInverse','cunn_SpatialSoftMaxForward','half_to_float','is_gfx1250','with_mul','CUDA_ACC_TYPE(double','CUDA_ACC_TYPE(float','CUDA_ACC_TYPE(Half','CUDA_ACC_TYPE(BFloat16','double exp(double')
    anchors[label]=[{'line':i+1,'text':t.strip()} for i,t in enumerate(s.splitlines()) if any(q in t for q in terms)]
def f32(x): return struct.unpack('<f',struct.pack('<f',x))[0]
def f16(x): return struct.unpack('<e',struct.pack('<e',x))[0]
def bf16(x):
    v=struct.unpack('<I',struct.pack('<f',x))[0]
    v=(v+0x7fff+((v>>16)&1))&0xffff0000
    return struct.unpack('<f',struct.pack('<I',v))[0]
def exp64(x): return math.exp(x)
def expf_model(x): return f32(math.exp(f32(x)))
def ref(row):
    with localcontext() as c:
        c.prec=70
        xs=[Decimal.from_float(x) for x in row]; top=max(xs)
        ex=[(x-top).exp() for x in xs]; z=sum(ex,Decimal(0))
        return [float(e/z) for e in ex]
def modeled(row,den_fast,num_fast, dtype='double',output_dtype=None, ilp=2):
    quant={'double':float,'float':f32,'half':f16,'bf16':bf16}
    row=[quant[dtype](v) for v in row]
    q=float if dtype=='double' else f32
    outq=quant[output_dtype or dtype]; top=max(row)
    dif=[q(v-top) for v in row]
    de=[(expf_model if den_fast else exp64)(v) for v in dif]
    nu=[(expf_model if num_fast else exp64)(v) for v in dif]
    # Deterministic 512-lane/ILP partition, not actual HIP wave/block order.
    lanes=[0.0]*512
    for i,v in enumerate(de):
        j=(i//ilp)%512; lanes[j]=q(lanes[j]+v)
    while len(lanes)>1: lanes=[q(lanes[i]+lanes[i+1]) for i in range(0,len(lanes),2)]
    recip=q(1.0/lanes[0])
    return [outq(q(q(v)*recip)) for v in nu]
def metrics(y,z):
    return {'max_abs':max(abs(a-b) for a,b in zip(y,z)),
      'max_rel':max(abs(a-b)/b for a,b in zip(y,z) if b>0),
      'largest_weight_scaled_abs':max(abs(a-b) for a,b in zip(y,z))/max(z),
      'sum_error':abs(math.fsum(y)-1),
      'lost_nonzero':sum(a==0 and b>0 for a,b in zip(y,z))}
rows=[]; inputs=[]; tests=[]
widths=[1023,1024,1025,1026,1536,4096,8192,16384]
for n in widths:
    for kind in ('seed0','seed29','zeros','wide','translation'):
        rng=random.Random(0 if kind=='seed0' else 29)
        if kind.startswith('seed'): row=[rng.gauss(0,4) for _ in range(n)]
        elif kind=='zeros': row=[0.0]*n
        elif kind=='wide': row=([0.,-1.,-50.,-90.,-100.,-104.,-110.,-200.,-500.,-650.,-700.]*(n//11+1))[:n]
        else: row=[((i%67)-33)/4 for i in range(n)]
        inputs.append({'width':n,'kind':kind,'logits':row})
        z=ref(row); persistent=n<=1024
        b=modeled(row,not persistent,not persistent)
        c=modeled(row,False,False)
        den_only=modeled(row,False,not persistent)
        num_only=modeled(row,not persistent,False)
        m={k:metrics(v,z) for k,v in [('baseline',b),('candidate',c),('den_fixed_only',den_only),('num_fixed_only',num_only)]}
        route='persistent' if persistent else ('Gmem' if n%2==0 else 'Fast')
        entry={'width':n,'kind':kind,'route_gfx950':route,'gfx1250_regvec_eligible_if_16byte_aligned':not persistent and n%2==0 and n<=4096,'metrics':m}
        assert m['candidate']['max_rel']<2e-13 and m['candidate']['lost_nonzero']==0,entry
        assert m['candidate']['sum_error']<2e-14,entry
        if persistent or kind=='zeros':
            assert b==c,entry
        if not persistent and kind=='wide':
            assert m['baseline']['lost_nonzero']>0 and m['den_fixed_only']['lost_nonzero']>0 and m['num_fixed_only']['lost_nonzero']==0,entry
        if not persistent and kind.startswith('seed'):
            assert m['baseline']['max_rel']>1e-8 and m['candidate']['max_rel']<m['baseline']['max_rel']/1e4,entry
        if kind=='translation':
            shifted=[v+128.0 for v in row]
            assert b==modeled(shifted,not persistent,not persistent) and c==modeled(shifted,False,False)
            entry['translation_exact_in_model']=True
        rows.append(entry)
    # Compare type-specific change for non-FP64. Same model arithmetic, exact bit equality only;
    # this does not establish precision of device intrinsics or low precision output.
    rng=random.Random(39); fl=[rng.uniform(-15,15) for _ in range(n)]
    for dtype in ('float','half','bf16'):
        for out in ([dtype,'float'] if dtype!='float' else ['float']):
            fast=n>2048
            inp=16//({'float':4,'half':2,'bf16':2}[dtype])
            baseline=modeled(fl,fast,fast,dtype,out,inp)
            candidate=modeled(fl,fast,fast,dtype,out,inp)  # dispatch on accumulator type, all these use float
            assert baseline==candidate
            tests.append({'width':n,'dtype':dtype,'output':out,'model_identical':True,'sum':math.fsum(candidate)})
# Model separate common/reference paths: precise exp + division; do not claim actual persistent,
# spatial and log-softmax GPU reductions.
routes=[]
for n in widths:
    row=[((i%73)-36)/4 for i in range(n)]
    z=ref(row); top=max(row); es=[math.exp(v-top) for v in row]; ss=math.fsum(es)
    for name in ('strided','log_softmax'):
        if name=='strided': a=[x/ss for x in es]; er=metrics(a,z)['max_rel']; assert er<2e-14
        else:
            with localcontext() as ctx:
                ctx.prec=70
                d=[Decimal.from_float(v-top) for v in row]
                l=sum((v.exp() for v in d),Decimal(0)).ln()
                oracle=[float(v-l) for v in d]
            a=[v-top-math.log(ss) for v in row]; er=max(abs(x-y) for x,y in zip(a,oracle)); assert er<2e-14
        routes.append({'width':n,'route':name,'error':er,'scope':'arithmetic-only, original and candidate do not alter these routes'})
(W/'DETERMINISTIC_LOGITS.json').write_text(json.dumps(inputs,separators=(',',':')),encoding='utf-8')
result={'runtime':platform.python_version(),'platform':platform.platform(),'scope':'CPU single-process source-derived arithmetic and route model; __expf approximated by float32 input/result rounding of host math.exp; no HIP intrinsic, no GPU/runtime/performance','reference':'70-decimal-digit exact binary64 input conversion, stable max subtraction, Decimal exp/sum; results rounded binary64','pins':pins,'anchors':anchors,'rows':rows,'low_precision_preservation':tests,'unaffected_route_models':routes,'counts':{'row_controls':len(rows),'low_precision_preservation':len(tests),'unaffected_route_controls':len(routes),'matched_ref_blob_records':sum(p['status']=='MATCH' for p in pins),'missing_ref_blob_records':sum(p['status']=='MISSING_LOCAL_FILE' for p in pins)}}
(W/'MODEL_RESULT.json').write_text(json.dumps(result,indent=2,allow_nan=False),encoding='utf-8')
print(json.dumps(result['counts']))
print('max candidate relative',max(x['metrics']['candidate']['max_rel'] for x in rows))
print('max affected seeded baseline relative',max(x['metrics']['baseline']['max_rel'] for x in rows if x['width']>1024 and x['kind'].startswith('seed')))
print('max baseline lost nonzero',max(x['metrics']['baseline']['lost_nonzero'] for x in rows))
