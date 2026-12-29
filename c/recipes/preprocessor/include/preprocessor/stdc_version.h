#ifndef C_PREPROCESSOR_STDC_VERSION_H
#define C_PREPROCESSOR_STDC_VERSION_H

#define C_PP_STDC_VERSION_C94 199409L
#define C_PP_STDC_VERSION_C99 199901L
#define C_PP_STDC_VERSION_C11 201112L
#define C_PP_STDC_VERSION_C17 201710L
#define C_PP_STDC_VERSION_C2X 202000L // For experimental versions of C23
#define C_PP_STDC_VERSION_C23 202311L

/* Each HAS macro is 1 if the compiler is in that C standard or a later one. */
#ifndef __cplusplus
    #define C_PP_STDC_VERSION_HAS_C89 1
#else
    #define C_PP_STDC_VERSION_HAS_C89 0
#endif

#if !defined(__cplusplus) && defined(__STDC_VERSION__)
    #define C_PP_STDC_VERSION_VALUE __STDC_VERSION__
#else
    #define C_PP_STDC_VERSION_VALUE 0L
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C94
    #define C_PP_STDC_VERSION_HAS_C94 1
#else
    #define C_PP_STDC_VERSION_HAS_C94 0
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C99
    #define C_PP_STDC_VERSION_HAS_C99 1
#else
    #define C_PP_STDC_VERSION_HAS_C99 0
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C11
    #define C_PP_STDC_VERSION_HAS_C11 1
#else
    #define C_PP_STDC_VERSION_HAS_C11 0
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C17
    #define C_PP_STDC_VERSION_HAS_C17 1
#else
    #define C_PP_STDC_VERSION_HAS_C17 0
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C2X
    #define C_PP_STDC_VERSION_HAS_C2X 1
#else
    #define C_PP_STDC_VERSION_HAS_C2X 0
#endif

#if C_PP_STDC_VERSION_VALUE >= C_PP_STDC_VERSION_C23
    #define C_PP_STDC_VERSION_HAS_C23 1
#else
    #define C_PP_STDC_VERSION_HAS_C23 0
#endif

#endif /* C_PREPROCESSOR_STDC_VERSION_H */