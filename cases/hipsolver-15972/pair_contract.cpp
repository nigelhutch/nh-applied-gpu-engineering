#include <windows.h>
#include <hip/hip_runtime_api.h>
#include <hipsolver/hipsolver.h>
#include <hipsparse/hipsparse.h>
#include <cholmod.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <cstddef>
#include <type_traits>
#include <vector>
static bool modules() {
  wchar_t root[32768]={}; if(!GetModuleFileNameW(nullptr,root,32768)) return false;
  wchar_t* sep=wcsrchr(root,L'\\'); if(!sep) return false; *(sep+1)=0;
  const wchar_t* names[]={L"hipsolver.dll",L"rocsolver.dll",L"rocblas.dll",L"rocsparse.dll",L"amdhip64_7.dll",L"hipsparse.dll",L"hipblaslt.dll",L"cholmod.dll",L"amd.dll",L"colamd.dll",L"suitesparseconfig.dll"};
  bool ok=true;
  for(auto n:names) {
    wchar_t actual[32768]={},expected[32768]={}; HMODULE h=GetModuleHandleW(n);
    wcscpy_s(expected,32768,root); wcscat_s(expected,32768,n);
    bool good=h&&GetModuleFileNameW(h,actual,32768)&&_wcsicmp(actual,expected)==0;
    std::printf("module=%ls path=%ls match=%d\n",n,actual,good); ok=ok&&good;
  } return ok;
}
#define HIPCHECK(call) do{hipError_t e=(call);if(e!=hipSuccess){std::printf("HIP_FAILURE %s=%d %s\n",#call,(int)e,hipGetErrorString(e));return 3;}}while(0)
template<typename T> int cell(int order,int kind,bool device) {
  int ptr[4]={0,1,2,3},ind[3]={0,1,2}; T val[3]={T(4),T(5),T(6)},b[3]={T(4),T(10),T(18)},x[3]={T(-987),T(-987),T(-987)};
  int nnz=3; if(kind==1) val[1]=0; if(kind==2){ptr[2]=1;ptr[3]=2;ind[1]=2;val[1]=6;nnz=2;}
  hipsolverSpHandle_t sp=nullptr; auto create=hipsolverSpCreate(&sp);
  std::printf("sparse_create=%d handle=%p\n",(int)create,(void*)sp);
  if(create!=HIPSOLVER_STATUS_SUCCESS||!sp)return 4;
  auto stream=hipsolverSpSetStream(sp,nullptr);
  hipsparseMatDescr_t desc=nullptr; auto dc=hipsparseCreateMatDescr(&desc);
  if(stream!=HIPSOLVER_STATUS_SUCCESS||dc!=HIPSPARSE_STATUS_SUCCESS||!desc)return 5;
  if(hipsparseSetMatType(desc,HIPSPARSE_MATRIX_TYPE_GENERAL)!=HIPSPARSE_STATUS_SUCCESS ||
     hipsparseSetMatIndexBase(desc,HIPSPARSE_INDEX_BASE_ZERO)!=HIPSPARSE_STATUS_SUCCESS)return 6;
  int singularity=-777; hipsolverStatus_t status;
  T *dv=nullptr,*db=nullptr,*dx=nullptr; int *dp=nullptr,*di=nullptr;
  if(device){
    HIPCHECK(hipMalloc((void**)&dv,nnz*sizeof(T))); HIPCHECK(hipMalloc((void**)&db,3*sizeof(T))); HIPCHECK(hipMalloc((void**)&dx,3*sizeof(T)));
    HIPCHECK(hipMalloc((void**)&dp,4*sizeof(int))); HIPCHECK(hipMalloc((void**)&di,nnz*sizeof(int)));
    HIPCHECK(hipMemcpy(dv,val,nnz*sizeof(T),hipMemcpyHostToDevice)); HIPCHECK(hipMemcpy(db,b,3*sizeof(T),hipMemcpyHostToDevice));
    HIPCHECK(hipMemcpy(dx,x,3*sizeof(T),hipMemcpyHostToDevice)); HIPCHECK(hipMemcpy(dp,ptr,4*sizeof(int),hipMemcpyHostToDevice)); HIPCHECK(hipMemcpy(di,ind,nnz*sizeof(int),hipMemcpyHostToDevice));
    if constexpr(std::is_same_v<T,float>)status=hipsolverSpScsrlsvchol(sp,3,nnz,desc,dv,dp,di,db,T(0),order,dx,&singularity);
    else status=hipsolverSpDcsrlsvchol(sp,3,nnz,desc,dv,dp,di,db,T(0),order,dx,&singularity);
    std::printf("solve_status=%d singularity=%d\n",(int)status,singularity); std::fflush(stdout);
    HIPCHECK(hipDeviceSynchronize()); HIPCHECK(hipMemcpy(x,dx,3*sizeof(T),hipMemcpyDeviceToHost));
    HIPCHECK(hipFree(dv)); HIPCHECK(hipFree(db)); HIPCHECK(hipFree(dx)); HIPCHECK(hipFree(dp)); HIPCHECK(hipFree(di));
  } else {
    if constexpr(std::is_same_v<T,float>)status=hipsolverSpScsrlsvcholHost(sp,3,nnz,desc,val,ptr,ind,b,T(0),order,x,&singularity);
    else status=hipsolverSpDcsrlsvcholHost(sp,3,nnz,desc,val,ptr,ind,b,T(0),order,x,&singularity);
  }
  double err=0,resid=0; bool finite=true;
  for(int i=0;i<3;i++){finite=finite&&std::isfinite(double(x[i]));err=std::fmax(err,std::fabs(double(x[i])-(i+1)));resid=std::fmax(resid,std::fabs((4.0+i)*double(x[i])-double(b[i])));}
  const double et=std::is_same_v<T,float>?1e-5:1e-12,rt=std::is_same_v<T,float>?6e-5:6e-12;
  bool ok=status==HIPSOLVER_STATUS_SUCCESS&&(kind?singularity==1:(singularity==-1&&finite&&err<=et&&resid<=rt));
  auto dd=hipsparseDestroyMatDescr(desc);auto sd=hipsolverSpDestroy(sp);
  ok=ok&&dd==HIPSPARSE_STATUS_SUCCESS&&sd==HIPSOLVER_STATUS_SUCCESS;
  std::printf("CELL dtype=%s route=%s reorder=%d kind=%d status=%d pivot=%d expected=%d x=%.17g,%.17g,%.17g err=%.17g residual=%.17g finite=%d desc_destroy=%d sparse_destroy=%d %s\n",std::is_same_v<T,float>?"FP32":"FP64",device?"GPU":"HOST",order,kind,(int)status,singularity,kind?1:-1,double(x[0]),double(x[1]),double(x[2]),err,resid,finite,(int)dd,(int)sd,ok?"PASS":"FAIL");return ok?0:1;
}
int main(int argc,char**argv){
  setvbuf(stdout,nullptr,_IONBF,0);
  if(!modules())return 2;
  std::printf("compiled CHOLMOD=%d.%d.%d sizeof_common=%zu status_offset=%zu method_offset=%zu final_ll_offset=%zu sizeof_sparse=%zu sizeof_factor=%zu sizeof_dense=%zu\n",CHOLMOD_MAIN_VERSION,CHOLMOD_SUB_VERSION,CHOLMOD_SUBSUB_VERSION,sizeof(cholmod_common),offsetof(cholmod_common,status),offsetof(cholmod_common,method),offsetof(cholmod_common,final_ll),sizeof(cholmod_sparse),sizeof(cholmod_factor),sizeof(cholmod_dense));
  int count=0;HIPCHECK(hipGetDeviceCount(&count));if(count<1)return 7;HIPCHECK(hipSetDevice(0));
  hipDeviceProp_t prop{};HIPCHECK(hipGetDeviceProperties(&prop,0));std::printf("device=%s arch=%s\n",prop.name,prop.gcnArchName);
  if(argc==2&&strcmp(argv[1],"life")==0){
    hipsolverHandle_t dense=nullptr;hipsolverSpHandle_t sp=nullptr;auto a=hipsolverCreate(&dense);auto b=dense?hipsolverDestroy(dense):HIPSOLVER_STATUS_NOT_INITIALIZED;
    auto c=hipsolverSpCreate(&sp);auto e=sp?hipsolverSpDestroy(sp):HIPSOLVER_STATUS_NOT_INITIALIZED;
    bool ok=a==0&&b==0&&c==0&&e==0&&dense&&sp;
    std::printf("LIFECYCLE dense_create=%d dense_destroy=%d sparse_create=%d sparse_destroy=%d %s\n",(int)a,(int)b,(int)c,(int)e,ok?"PASS":"FAIL");return ok?0:1;
  }
  if(argc!=5)return 8;int order=atoi(argv[2]),kind=atoi(argv[3]);bool gpu=strcmp(argv[4],"gpu")==0;
  if(order<0||order>1||kind<0||kind>2)return 8;
  if(strcmp(argv[1],"f")==0)return cell<float>(order,kind,gpu);
  if(strcmp(argv[1],"d")==0)return cell<double>(order,kind,gpu);
  return 8;
}
