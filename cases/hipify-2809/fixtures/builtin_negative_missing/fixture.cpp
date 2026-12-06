#if __has_builtin(__builtin_nh_applied_never_defined)
#error false positive
#endif
__bf16 bad(__bf16 a,__bf16 b){return __builtin_nh_applied_never_defined(a,b);}
