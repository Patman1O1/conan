#ifndef C_PREPROCESSOR_ALIGNAS_H
#define C_PREPROCESSOR_ALIGNAS_H

// Local Includes
#include <preprocessor/stdc_version.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PP_STDC_VERSION_C23
    #define c_pp_alignas(expr) alignas(expr)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PP_STDC_VERSION_C11
    #define c_pp_alignas(expr) _Alignas(expr)
#elif defined(__GNUC__)
    #define c_pp_alignas(expr) __attribute__((aligned(expr)))
#elif defined(_MSC_VER)
    #define c_pp_alignas(expr) __declspec(align(expr))
#else
    #error "c_pp_alignas is not supported by this compiler"
#endif

#endif // #ifndef C_PREPROCESSOR_ALIGNAS_H