#ifndef C_PREPROCESSOR_ALIGNOF_H
#define C_PREPROCESSOR_ALIGNOF_H

// Standard Library Includes
#include <stddef.h>

// Local Includes
#include <preprocessor/stdc_version.h>

#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_alignof(type) alignof(type)
#elif C_PP_STDC_VERSION_HAS_C11
    #define c_pp_alignof(type) _Alignof(type)
#else
    #define c_pp_alignof(type) offsetof(struct { char c; type t; }, t)
#endif

#endif // C_PREPROCESSOR_ALIGNOF_H