// CPU-only fixture, no HIP includes or device code. Extracted helper token bodies from two pinned SoftMax.cu files.
// __device__/__forceinline__ stripped by macros; namespace separation and float host stub only.
// The four candidate combinations are diagnostic controls of the reporter's proposed double-only change, not upstream patches.
#include <cmath>
#include <cstdio>
#include <type_traits>
#include <cstdint>
#include <array>
#include <algorithm>
#include <limits>
#define __device__
#define __forceinline__ inline
namespace host_signature {
static unsigned long long calls=0;
static float __expf(float x) { ++calls; return static_cast<float>(std::exp(static_cast<double>(x))); }
}
static_assert(std::is_same_v<decltype(host_signature::__expf(0.0)),float>);
static_assert(std::is_same_v<decltype(1 / double{2}),double>);
static_assert(std::is_same_v<decltype(1 / float{2}),float>);
namespace reporter {
using host_signature::__expf;
template<typename T, typename AccumT>
struct SumExpfFloat
{
  __device__ __forceinline__ SumExpfFloat(AccumT v)
    : max_k(v) {}

  __device__ __forceinline__ AccumT operator()(AccumT sum, T v) const {
    return sum + __expf(v - max_k);
  }

  const AccumT max_k;
};
template<typename T, typename AccumT, typename OutT>
 struct SoftMaxForwardWithMulEpilogue {
   __device__ __forceinline__ SoftMaxForwardWithMulEpilogue(AccumT max_input, AccumT sum)
     : max_input(max_input)
     , sum(sum) {}

   __device__ __forceinline__ OutT operator()(T input) const {
     return static_cast<OutT>(__expf(input - max_input) * sum);
   }

   const AccumT max_input;
   const AccumT sum;
 };
}

namespace mainline {
using host_signature::__expf;
template<typename T, typename AccumT>
struct SumExpfFloat
{
  __device__ __forceinline__ SumExpfFloat(AccumT v)
    : max_k(v) {}

  __device__ __forceinline__ AccumT operator()(AccumT sum, T v) const {
    return sum + __expf(v - max_k);
  }

  const AccumT max_k;
};
template<typename T, typename AccumT, typename OutT>
 struct SoftMaxForwardWithMulEpilogue {
   __device__ __forceinline__ SoftMaxForwardWithMulEpilogue(AccumT max_input, AccumT sum)
     : max_input(max_input)
     , sum(sum) {}

   __device__ __forceinline__ OutT operator()(T input) const {
     return static_cast<OutT>(__expf(input - max_input) * sum);
   }

   const AccumT max_input;
   const AccumT sum;
 };
}

namespace denom_only {
using host_signature::__expf;
template<typename T, typename AccumT>
struct SumExpfFloat
{
  __device__ __forceinline__ SumExpfFloat(AccumT v)
    : max_k(v) {}

  __device__ __forceinline__ AccumT operator()(AccumT sum, T v) const {
    if constexpr (std::is_same_v<AccumT, double>) { return sum + std::exp(v - max_k); }
    else { return sum + __expf(v - max_k); }
  }

  const AccumT max_k;
};
template<typename T, typename AccumT, typename OutT>
 struct SoftMaxForwardWithMulEpilogue {
   __device__ __forceinline__ SoftMaxForwardWithMulEpilogue(AccumT max_input, AccumT sum)
     : max_input(max_input)
     , sum(sum) {}

   __device__ __forceinline__ OutT operator()(T input) const {
     return static_cast<OutT>(__expf(input - max_input) * sum);
   }

   const AccumT max_input;
   const AccumT sum;
 };
}

namespace num_only {
using host_signature::__expf;
template<typename T, typename AccumT>
struct SumExpfFloat
{
  __device__ __forceinline__ SumExpfFloat(AccumT v)
    : max_k(v) {}

  __device__ __forceinline__ AccumT operator()(AccumT sum, T v) const {
    return sum + __expf(v - max_k);
  }

  const AccumT max_k;
};
template<typename T, typename AccumT, typename OutT>
 struct SoftMaxForwardWithMulEpilogue {
   __device__ __forceinline__ SoftMaxForwardWithMulEpilogue(AccumT max_input, AccumT sum)
     : max_input(max_input)
     , sum(sum) {}

   __device__ __forceinline__ OutT operator()(T input) const {
     if constexpr (std::is_same_v<AccumT, double>) { return static_cast<OutT>(std::exp(input - max_input) * sum); }
     else { return static_cast<OutT>(__expf(input - max_input) * sum); }
   }

   const AccumT max_input;
   const AccumT sum;
 };
}

namespace both {
using host_signature::__expf;
template<typename T, typename AccumT>
struct SumExpfFloat
{
  __device__ __forceinline__ SumExpfFloat(AccumT v)
    : max_k(v) {}

  __device__ __forceinline__ AccumT operator()(AccumT sum, T v) const {
    if constexpr (std::is_same_v<AccumT, double>) { return sum + std::exp(v - max_k); }
    else { return sum + __expf(v - max_k); }
  }

  const AccumT max_k;
};
template<typename T, typename AccumT, typename OutT>
 struct SoftMaxForwardWithMulEpilogue {
   __device__ __forceinline__ SoftMaxForwardWithMulEpilogue(AccumT max_input, AccumT sum)
     : max_input(max_input)
     , sum(sum) {}

   __device__ __forceinline__ OutT operator()(T input) const {
     if constexpr (std::is_same_v<AccumT, double>) { return static_cast<OutT>(std::exp(input - max_input) * sum); }
     else { return static_cast<OutT>(__expf(input - max_input) * sum); }
   }

   const AccumT max_input;
   const AccumT sum;
 };
}

#undef __device__
#undef __forceinline__
static FILE* f;
static int pass=0, fail=0;
void ck(bool yes,const char* desc) { if(yes) ++pass; else {++fail; std::fprintf(f,"FAIL %s\n",desc);} }
static const double logits[]={-0,-1.000000059604644775390625,-3.2500000298023223876953125,-20.000000476837158203125,-120,-700};
static const double refexp[]={1.0000000000000000000000000000000000000000e0,3.6787941924411956388763982640157379370490e-1,3.8774206676160584977627207365694014332659e-2,2.0611526396041562102873148936039003391596e-9,7.6676480737219996324342083752758276823398e-53,9.8596765437597708567053729478494651051156e-305};
struct Metrics { double relative, row_error; int lost; unsigned long long calls; };
static double kadd(double sum,double x,double& c) { double y=x-c; double t=sum+y; c=(t-sum)-y; return t; }
static int idx(int i,int motif) { return motif==0?i%4:motif==1?i%6:0; }
template<template<class,class> class Sum,template<class,class,class> class Epi>
Metrics row(int width,int motif) {
  host_signature::calls=0;
  std::array<double,512> lane{};
  std::array<int,6> counts{};
  Sum<double,double> s(0.0);
  for(int i=0;i<width;i++){int j=idx(i,motif);++counts[j];lane[i%512]=s(lane[i%512],logits[j]);}
  for(int step=256;step>0;step/=2)for(int i=0;i<step;i++) lane[i]+=lane[i+step];
  // Source reciprocal: smem_cache[0] = 1 / result; result is AccumT.
  double result=lane[0]; double inv=1/result;
  Epi<double,double,double> out(0.0,inv);
  double z=0,zc=0;for(int i=0;i<6;i++)z=kadd(z,counts[i]*refexp[i],zc);
  double rel=0, total=0,c=0;int lost=0;
  for(int i=0;i<width;i++){int j=idx(i,motif);double v=out(logits[j]); double r=refexp[j]/z;
     if(v==0 && r!=0) ++lost;
     rel=std::max(rel,std::abs(v-r)/r);
     total=kadd(total,v,c);
     if(!std::isfinite(v)||v<0) ++fail;
  }
  return {rel,std::abs(total-1.0),lost,host_signature::calls};
}
// Host stand-ins only: float conversion matches source expression's types; no actual Half/BFloat16 encoding or GPU semantics.
template<int Tag> struct Low { float x; explicit Low(float v):x(v){} operator float() const {return x;} };
template<class T,class Out> void low(const char* label) {
  const T input=T(-1.25f); const float max=0.125f, initial=0.75f, inv=0.137f;
  host_signature::calls=0;
  float o=mainline::SumExpfFloat<T,float>(max)(initial,input);
  float q=static_cast<float>(mainline::SoftMaxForwardWithMulEpilogue<T,float,Out>(max,inv)(input));
  float p=both::SumExpfFloat<T,float>(max)(initial,input);
  float r=static_cast<float>(both::SoftMaxForwardWithMulEpilogue<T,float,Out>(max,inv)(input));
  ck(p==o&&q==r&&host_signature::calls==4,label);
  std::fprintf(f,"low %s sum %.9g %.9g out %.9g %.9g calls %llu\n",label,o,p,q,r,host_signature::calls);
}
enum Route { Reject, Spatial, Persistent, Fast, Gmem, RegVec };
enum DType { F64,F32,Half,BF16 };
int bytes(DType t){return t==F64?8:t==F32?4:2;}
Route route(bool current,DType type,bool htf,bool gfx1250,int inner,int n,int in_align,int out_align) {
  if(htf && !(type==Half || (current&&type==BF16)))return Reject;
  if(inner!=1)return Spatial;
  int elem=bytes(type),ilp=16/elem;
  bool persistent= current||!htf ? n<=2048 && n*elem<=8192 : n<=1024 && n*elem<=4096;
  if(current&&!htf&&gfx1250&&!persistent) {
    int rowalign= n*elem%16==0?16:n*elem%8==0?8:0;
    int align=std::min({in_align,out_align,rowalign});
    int v=0; for(int vb:{16,8})if(vb/elem>=2 && align>=vb){v=vb;break;}
    if(v && n/(v/elem)<=512*4) return RegVec;
  }
  if(persistent)return Persistent;
  return n%ilp==0?Gmem:Fast;
}
void gates(){
  ck(route(false,F64,false,false,1,1024,16,16)==Persistent,"old 1024");
  ck(route(false,F64,false,false,1,1025,16,16)==Fast,"old odd");
  ck(route(false,F64,false,true,1,1026,16,16)==Gmem,"old no regvec");
  ck(route(true,F64,false,false,1,1024,16,16)==Persistent,"main 1024");
  ck(route(true,F64,false,false,1,1025,16,16)==Fast,"main odd");
  ck(route(true,F64,false,false,1,1026,16,16)==Gmem,"main even");
  ck(route(true,F64,false,true,1,1024,16,16)==Persistent,"gfx persistent");
  ck(route(true,F64,false,true,1,1025,16,16)==Fast,"gfx odd");
  ck(route(true,F64,false,true,1,1026,16,16)==RegVec,"gfx aligned even");
  ck(route(true,F64,false,true,1,1026,8,16)==Gmem,"gfx input 8");
  ck(route(true,F64,false,true,1,1026,16,8)==Gmem,"gfx output 8");
  ck(route(true,F64,false,true,1,4096,16,16)==RegVec,"gfx max");
  ck(route(true,F64,false,true,1,4098,16,16)==Gmem,"gfx over max");
  ck(route(true,F64,false,true,2,1026,16,16)==Spatial,"gfx spatial");
  for(bool cur:{false,true}) {
    ck(route(cur,F64,true,true,1,1024,16,16)==Reject,"FP64 half_to_float invalid");
    ck(route(cur,F32,true,true,1,1024,16,16)==Reject,"FP32 half_to_float invalid");
    ck(route(cur,Half,true,true,1,1024,16,16)==Persistent,"Half 1024");
  }
  ck(route(false,Half,true,true,1,1025,16,16)==Fast,"old Half 1025");
  ck(route(false,Half,true,true,1,1032,16,16)==Gmem,"old Half even ILP");
  ck(route(true,Half,true,true,1,1025,16,16)==Persistent,"main Half 1025");
  ck(route(true,Half,true,true,1,2048,16,16)==Persistent,"main Half 2048");
  ck(route(true,Half,true,true,1,2049,16,16)==Fast,"main Half 2049");
  ck(route(true,Half,true,true,1,2056,16,16)==Gmem,"main Half no regvec");
  ck(route(false,BF16,true,true,1,1024,16,16)==Reject,"old BF16 invalid");
  ck(route(true,BF16,true,true,1,2048,16,16)==Persistent,"main BF16 2048");
  ck(route(true,BF16,true,true,1,2056,16,16)==Gmem,"main BF16 no regvec");
  ck(route(true,F32,false,true,1,2050,8,8)==RegVec,"main F32 8B vector");
  ck(route(true,F64,false,true,1,2050,8,8)==Gmem,"FP64 8B vector only one element");
}
int main(){
  f=std::fopen("result.txt","wb");if(!f)return 91;
  ck(sizeof(double)==8&&sizeof(float)==4&&std::numeric_limits<double>::is_iec559,"binary64 and float sizes");
  ck(static_cast<double>(static_cast<float>(logits[1]))!=logits[1],"source arg narrowing");
  ck(static_cast<double>(host_signature::__expf(-1.0f))!=std::exp(-1.0),"source exp return narrowing");
  ck(1.0/3.0!=static_cast<double>(1.0f/3.0f),"double reciprocal distinct from float");
  for(int n:{1025,1026,1536,4096,4097,16384,131072}){
    for(int motif=0;motif<3;motif++){
      auto a=row<reporter::SumExpfFloat,reporter::SoftMaxForwardWithMulEpilogue>(n,motif);
      auto b=row<mainline::SumExpfFloat,mainline::SoftMaxForwardWithMulEpilogue>(n,motif);
      auto d=row<denom_only::SumExpfFloat,denom_only::SoftMaxForwardWithMulEpilogue>(n,motif);
      auto u=row<num_only::SumExpfFloat,num_only::SoftMaxForwardWithMulEpilogue>(n,motif);
      auto c=row<both::SumExpfFloat,both::SoftMaxForwardWithMulEpilogue>(n,motif);
      ck(a.relative==b.relative&&a.row_error==b.row_error&&a.lost==b.lost,"reporter/main extracted equality");
      ck(a.calls==2ULL*n&&b.calls==2ULL*n&&d.calls==(unsigned)n&&u.calls==(unsigned)n&&c.calls==0,"branch call counts");
      ck(c.relative<=2e-14&&c.row_error<=2e-14&&c.lost==0,"both-site reference and normalization");
      if(motif!=2) {
        ck(b.relative>1e-8,"baseline discrimination");
        ck(d.relative>1e-8,"denominator-only insufficient");
        ck(u.relative>1e-10,"numerator-only insufficient");
      } else ck(b.relative<=2e-14&&b.row_error<=2e-14,"equal rows baseline correct");
      if(motif==1) ck(b.lost>0&&d.lost==b.lost&&u.lost==0,"tail losses discriminate");
      std::fprintf(f,"n=%d motif=%d baseline %.17g sum %.17g lost %d denom-only %.17g lost %d numerator-only %.17g lost %d both %.17g sum %.17g lost %d calls %llu,%llu,%llu,%llu\n",
      n,motif,b.relative,b.row_error,b.lost,d.relative,d.lost,u.relative,u.lost,c.relative,c.row_error,c.lost,b.calls,d.calls,u.calls,c.calls);
    }
  }
  low<float,float>("FP32");low<Low<16>,Low<16>>("Half stand-in");low<Low<17>,Low<17>>("BF16 stand-in");
  low<Low<16>,float>("Half to float stand-in");low<Low<17>,float>("BF16 to float stand-in");
  gates();
  std::fprintf(f,"TOTAL checks PASS=%d FAIL=%d\n",pass,fail);
  std::fclose(f);std::printf("TOTAL checks PASS=%d FAIL=%d\n",pass,fail);return fail?17:0;
}
