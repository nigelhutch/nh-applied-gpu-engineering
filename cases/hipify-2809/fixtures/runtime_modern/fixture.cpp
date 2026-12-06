#include <hip/hip_runtime.h>
#include <hip/hip_bfloat16.h>
#include <hip/hip_bf16.h>
#include <type_traits>
static_assert(std::is_same_v<hip_bfloat16_t,__hip_bfloat16>);
static_assert(std::is_same_v<hip_bfloat162_t,__hip_bfloat162>);
static_assert(!std::is_same_v<hip_bfloat16,hip_bfloat16_t>);
static_assert(sizeof(hip_bfloat16)==2);
static_assert(sizeof(hip_bfloat16_t)==2 && alignof(hip_bfloat16_t)==2);
static_assert(sizeof(hip_bfloat162_t)==4 && alignof(hip_bfloat162_t)==4);
void overload(hip_bfloat16*){}
void overload(hip_bfloat16_t*){}
hip_bfloat16_t scalar(float x){return __float2bfloat16(x);}
hip_bfloat162_t pair(hip_bfloat16_t a){return __halves2bfloat162(a,a);}
float extract(hip_bfloat162_t p){return __bfloat162float(__low2bfloat16(p))+__bfloat162float(__high2bfloat16(p));}
hipError_t status=hipSuccess;
unsigned control(dim3 d){return d.x+d.y+d.z;}
