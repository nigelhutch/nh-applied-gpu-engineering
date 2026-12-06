#include <hip/hip_bf16.h>
#include <type_traits>
static_assert(std::is_same_v<hip_bfloat16_t,__hip_bfloat16>);
static_assert(std::is_same_v<hip_bfloat162_t,__hip_bfloat162>);
static_assert(sizeof(hip_bfloat16_t)==2 && alignof(hip_bfloat16_t)==2);
static_assert(sizeof(hip_bfloat162_t)==4 && alignof(hip_bfloat162_t)==4);
hip_bfloat16_t scalar(float x){return __float2bfloat16(x);}
hip_bfloat162_t pair(hip_bfloat16_t a){return __halves2bfloat162(a,a);}
float extract(hip_bfloat162_t p){return __bfloat162float(__low2bfloat16(p))+__bfloat162float(__high2bfloat16(p));}

static_assert(sizeof(__hip_bfloat16_raw)==2 && alignof(__hip_bfloat16_raw)==2); static_assert(sizeof(__hip_bfloat162_raw)==4 && alignof(__hip_bfloat162_raw)==4); __hip_bfloat16 maxmin(__hip_bfloat16 a, __hip_bfloat16 b){return __hmax(__hmin(a,b),b);}
