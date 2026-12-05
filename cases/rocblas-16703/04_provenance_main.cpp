#include <windows.h>
#include <cstdio>
#include <gtest/gtest.h>
int main(int argc,char** argv){
 wchar_t path[32768]; auto h=GetModuleHandleW(L"rocblas.dll");
 if(!h || !GetModuleFileNameW(h,path,32768)){std::fputs("rocblas module unavailable\n",stderr);return 90;}
 std::wprintf(L"loaded_rocblas=%ls\n",path); std::fflush(stdout);
 ::testing::InitGoogleTest(&argc,argv); return RUN_ALL_TESTS();
}
