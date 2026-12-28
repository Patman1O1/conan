#ifndef C_PREPROC_ALIGNOF_H
#define C_PREPROC_ALIGNOF_H

// Standard Library Includes
#include <stddef.h>

// Local Includes
#include <c_preproc/stdc_version.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_VERSION_C23
    #define c_preproc_alignof(type) alignof(type)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= C_PREPROC_VERSION_C11
    #define c_preproc_alignof(type) _Alignof(type)
#else
    #define c_preproc_alignof(type) offsetof(struct { char c; type t; }, t)
#endif

#endif // #ifndef C_PREPROC_ALIGNOF_H