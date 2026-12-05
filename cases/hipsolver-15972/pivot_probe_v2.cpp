#define NOMINMAX
#include <windows.h>
#include <hip/hip_runtime_api.h>
#include <rocsparse/rocsparse.h>
#include <cstdio>
#include <cmath>
#include <vector>
#include <type_traits>
#include <algorithm>
#define H(c) do {auto e=(c); if(e!=hipSuccess){printf("HIP %s %d\n",#c,(int)e);return 2;}}while(0)
#define S(c) do {auto e=(c); if(e!=rocsparse_status_success){printf("SPARSE %s %d\n",#c,(int)e);return 3;}}while(0)
template<class T> int run(int k,bool reverse) {
 double a[3][3]={{4,0,0},{0,5,0},{0,0,6}};
 double tol=0;
 if(k==1||k==2) a[1][1]=0;
 if(k==3){a[0][1]=a[1][0]=2;a[1][1]=1;}
 if(k==4){a[0][1]=a[1][0]=2;a[1][1]=0.5;}
 if(k==5){a[0][1]=a[1][0]=2;a[1][1]=3;}
 if(k==6){a[1][1]=0.0625;tol=0.5;}
 if(k==7){a[0][1]=a[1][0]=2;a[1][1]=1.0625;tol=0.5;}
 int q[3]={0,1,2};if(reverse)std::swap(q[0],q[2]);
 double p[3][3]={},l[3][3]={};for(int i=0;i<3;i++)for(int j=0;j<3;j++)p[i][j]=a[q[i]][q[j]];
 int oracle=-1;double diag[3]={};
 for(int i=0;i<3;i++){double d=p[i][i];for(int j=0;j<i;j++)d-=l[i][j]*l[i][j];diag[i]=d;if(d<=0||sqrt(d)<=tol){oracle=i;break;}l[i][i]=sqrt(d);for(int r=i+1;r<3;r++){double v=p[r][i];for(int j=0;j<i;j++)v-=l[r][j]*l[i][j];l[r][i]=v/l[i][i];}}
 std::vector<int> row{0},col;std::vector<T> val;
 for(int i=0;i<3;i++){for(int j=0;j<=i;j++){if(k==2&&i==1&&j==1)continue;col.push_back(j);val.push_back(T(p[i][j]));}row.push_back((int)col.size());}
 int nnz=(int)val.size();int *dr=nullptr,*dc=nullptr;T*dv=nullptr;void*work=nullptr;
 H(hipMalloc((void**)&dr,row.size()*sizeof(int)));H(hipMalloc((void**)&dc,nnz*sizeof(int)));H(hipMalloc((void**)&dv,nnz*sizeof(T)));
 H(hipMemcpy(dr,row.data(),row.size()*sizeof(int),hipMemcpyHostToDevice));H(hipMemcpy(dc,col.data(),nnz*sizeof(int),hipMemcpyHostToDevice));H(hipMemcpy(dv,val.data(),nnz*sizeof(T),hipMemcpyHostToDevice));
 rocsparse_handle h=nullptr;rocsparse_mat_descr d=nullptr;rocsparse_mat_info info=nullptr;hipStream_t stream=nullptr;
 H(hipStreamCreateWithFlags(&stream,hipStreamNonBlocking));S(rocsparse_create_handle(&h));S(rocsparse_set_stream(h,stream));S(rocsparse_create_mat_descr(&d));S(rocsparse_create_mat_info(&info));S(rocsparse_set_mat_index_base(d,rocsparse_index_base_zero));S(rocsparse_csric0_set_tolerance(h,info,tol));
 size_t bytes=0;
 if constexpr(std::is_same_v<T,float>){S(rocsparse_scsric0_buffer_size(h,3,nnz,d,dv,dr,dc,info,&bytes));}else{S(rocsparse_dcsric0_buffer_size(h,3,nnz,d,dv,dr,dc,info,&bytes));}
 H(hipMalloc(&work,bytes?bytes:1));
 if constexpr(std::is_same_v<T,float>){S(rocsparse_scsric0_analysis(h,3,nnz,d,dv,dr,dc,info,rocsparse_analysis_policy_force,rocsparse_solve_policy_auto,work));}else{S(rocsparse_dcsric0_analysis(h,3,nnz,d,dv,dr,dc,info,rocsparse_analysis_policy_force,rocsparse_solve_policy_auto,work));}
 int pre=-99,zero=-99,sing=-99;auto astatus=rocsparse_csric0_zero_pivot(h,info,&pre);
 rocsparse_status fact;
 if constexpr(std::is_same_v<T,float>)fact=rocsparse_scsric0(h,3,nnz,d,dv,dr,dc,info,rocsparse_solve_policy_auto,work);else fact=rocsparse_dcsric0(h,3,nnz,d,dv,dr,dc,info,rocsparse_solve_policy_auto,work);
 auto zstatus=rocsparse_csric0_zero_pivot(h,info,&zero);auto sstatus=rocsparse_csric0_singular_pivot(h,info,&sing);H(hipStreamSynchronize(stream));H(hipMemcpy(val.data(),dv,nnz*sizeof(T),hipMemcpyDeviceToHost));
 double ll[3][3]={};for(int i=0;i<3;i++)for(int j=row[i];j<row[i+1];j++)ll[i][col[j]]=val[j];
 double residual=0;bool finite=true;for(int i=0;i<3;i++)for(int j=0;j<3;j++){double sum=0;for(int t=0;t<3;t++)sum+=ll[i][t]*ll[j][t];finite=finite&&std::isfinite(sum);residual=std::max(residual,std::abs(sum-p[i][j]));}
 int combined=zero<0?sing:sing<0?zero:std::min(zero,sing);
 bool ok=fact==0&&(zstatus==0||zstatus==rocsparse_status_zero_pivot)&&sstatus==0&&combined==oracle&&(oracle!=-1||(finite&&residual<(std::is_same_v<T,float>?1e-5:1e-12)));
 printf("dtype=%s kind=%d perm=%d%d%d tol=%.8g oracle=%d oracle_diag=%.9g,%.9g,%.9g pre=%d/%d fact=%d zero=%d/%d singular=%d/%d combined=%d factor_diag=%.9g,%.9g,%.9g residual=%.9g finite=%d %s\n",std::is_same_v<T,float>?"f32":"f64",k,q[0],q[1],q[2],tol,oracle,diag[0],diag[1],diag[2],(int)astatus,pre,(int)fact,(int)zstatus,zero,(int)sstatus,sing,combined,ll[0][0],ll[1][1],ll[2][2],residual,finite,ok?"MATCH":"MISMATCH");
 S(rocsparse_destroy_mat_info(info));S(rocsparse_destroy_mat_descr(d));S(rocsparse_destroy_handle(h));H(hipFree(work));H(hipFree(dr));H(hipFree(dc));H(hipFree(dv));H(hipStreamDestroy(stream));return 0;
}
int main(){setvbuf(stdout,nullptr,_IONBF,0);hipDeviceProp_t prop{};H(hipGetDeviceProperties(&prop,0));printf("device=%s arch=%s\n",prop.name,prop.gcnArchName);rocsparse_handle h=nullptr;S(rocsparse_create_handle(&h));wchar_t p[32768]={};GetModuleFileNameW(GetModuleHandleW(L"rocsparse.dll"),p,32768);printf("rocsparse=%ls\n",p);S(rocsparse_destroy_handle(h));for(int k=0;k<8;k++)for(bool r:{false,true}){int e=run<float>(k,r);if(e)return e;e=run<double>(k,r);if(e)return e;}return 0;}
