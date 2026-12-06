#include <hip/hip_runtime.h>
#include <type_traits>
static_assert(HIP_VERSION_MAJOR==7 && HIP_VERSION_MINOR==18 && HIP_VERSION_PATCH==0);
static_assert(std::is_enum_v<hipError_t>);
hipError_t status = hipSuccess;
unsigned control(dim3 d){return d.x+d.y+d.z;}
