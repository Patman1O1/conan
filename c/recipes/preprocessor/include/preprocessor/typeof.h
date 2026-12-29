#ifndef C_PREPROCESSOR_TYPEOF_H
#define C_PREPROCESSOR_TYPEOF_H

// Local Includes
#include <preprocessor/stdc_version.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_VERSION_C23
    #define c_pp_typeof(expr) typeof(expr)
#elif defined(__GNUC__) || (defined(_MSC_VER) && _MSC_VER >= 1939)
    #define c_pp_typeof(expr) __typeof__(expr)
#else
    #error "c_pp_typeof is not supported by this compiler"
#endif

#endif // #ifndef C_PREPROCESSOR_TYPEOF_H