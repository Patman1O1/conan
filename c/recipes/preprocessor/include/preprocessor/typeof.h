#ifndef C_PREPROCESSOR_TYPEOF_H
#define C_PREPROCESSOR_TYPEOF_H

// Local Includes
#include <preprocessor/stdc_version.h>

#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_typeof(expr) typeof(expr)
#elif defined(__GNUC__) || (defined(_MSC_VER) && _MSC_VER >= 1939)
    #define c_pp_typeof(expr) __typeof__(expr)
#else
    #error "c_pp_typeof is not supported by this compiler"
#endif

#endif // C_PREPROCESSOR_TYPEOF_H