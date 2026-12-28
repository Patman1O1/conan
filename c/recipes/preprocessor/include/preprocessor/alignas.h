#ifndef C_PREPROC_ALIGNAS_H
#define C_PREPROC_ALIGNAS_H

// Local Includes
#include <c_preproc/stdc_version.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_VERSION_C23
    #define c_preproc_alignas(expr) alignas(expr)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_VERSION_C11
    #define c_preproc_alignas(expr) _Alignas(expr)
#elif defined(__GNUC__)
    #define c_preproc_alignas(expr) __attribute__((aligned(expr)))
#elif defined(_MSC_VER)
    #define c_preproc_alignas(expr) __declspec(align(expr))
#else
    #error "c_preproc_alignas is not supported by this compiler"
#endif

#endif // #ifndef C_PREPROC_ALIGNAS_H