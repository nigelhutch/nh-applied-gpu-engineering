#include <hip/hip_bf16.h>
#include <type_traits>
static_assert(sizeof(__hip_bfloat16)==2 && alignof(__hip_bfloat16)==2);
static_assert(sizeof(__hip_bfloat162)==4 && alignof(__hip_bfloat162)==4);
static_assert(!std::is_same_v<__hip_bfloat16,__hip_bfloat162>);
float control(float x){auto a=__float2bfloat16(x); auto b=__halves2bfloat162(a,a);return __bfloat162float(__low2bfloat16(b))+__bfloat162float(__high2bfloat16(b));}

static_assert(sizeof(__hip_bfloat16_raw)==2 && alignof(__hip_bfloat16_raw)==2); static_assert(sizeof(__hip_bfloat162_raw)==4 && alignof(__hip_bfloat162_raw)==4); __hip_bfloat16 maxmin(__hip_bfloat16 a, __hip_bfloat16 b){return __hmax(__hmin(a,b),b);}
