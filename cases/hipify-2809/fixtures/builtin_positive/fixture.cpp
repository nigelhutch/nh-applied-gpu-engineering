#if !__has_builtin(__builtin_elementwise_maximumnum) || !__has_builtin(__builtin_elementwise_minimumnum)
#error missing required builtin
#endif
#if __has_builtin(__builtin_nh_applied_never_defined)
#error false positive
#endif
static_assert(sizeof(__bf16)==2);
__bf16 maximum(__bf16 a,__bf16 b){return __builtin_elementwise_maximumnum(a,b);}
__bf16 minimum(__bf16 a,__bf16 b){return __builtin_elementwise_minimumnum(a,b);}
