#ifndef C_PREPROCESSOR_GNU_ATTRIBUTES_H
#define C_PREPROCESSOR_GNU_ATTRIBUTES_H

#ifdef __GNUC__
    #define c_pp_gnu_attr(...) __attribute__((__VA_ARGS__))
#else
    #define c_pp_gnu_attr(...)
#endif

#endif // C_PREPROCESSOR_GNU_ATTRIBUTES_H