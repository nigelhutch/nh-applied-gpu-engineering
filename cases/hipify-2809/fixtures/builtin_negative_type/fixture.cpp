struct invalid{};
invalid bad(invalid a,invalid b){return __builtin_elementwise_maximumnum(a,b);}
