#include <hip/hip_bf16.h>
#include <hip/hip_bfloat16.h>
#include <type_traits>
static_assert(sizeof(hip_bfloat16)==2);
static_assert(!std::is_same_v<hip_bfloat16,__hip_bfloat16>);
static_assert(!std::is_same_v<hip_bfloat16,__hip_bfloat162>);
void overload(hip_bfloat16*){}
void overload(__hip_bfloat16*){}
