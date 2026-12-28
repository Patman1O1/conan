#ifndef C_PREPROC_STATIC_ASSERT_H
#define C_PREPROC_STATIC_ASSERT_H

// Local Includes
#include <c_preproc/stdc_version.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_STDC_VERSION_C23
    #define c_preproc_static_assert(expr, msg) static_assert(expr, msg)
#elif defined(__STDC_VERSION__) && \
      __STDC_VERSION__ >= C_PREPROC_STDC_VERSION_C11
    #define c_preproc_static_assert(expr, msg) _Static_assert(expr, msg)
#else
    #define c_preproc_static_assert(expr, msg) \
        extern char (*c_preproc_static_assert_check(void))[(expr) ? 1 : -1]
#endif

#endif // #ifndef C_PREPROC_STATIC_ASSERT_H