#ifndef C_PREPROCESSOR_GNU_TYPE_TRAITS_H
#define C_PREPROCESSOR_GNU_TYPE_TRAITS_H

#ifndef __GNUC__
#error "A compiler toolchain with GNU extensions is required."
#endif

#define C_PP_GNU_VOID_TYPE_CLS 0

#define C_PP_GNU_INT_TYPE_CLS 1

#define c_pp_gnu_typeof(expr) __typeof__(expr)

#define c_pp_gnu_typeof_unqual(expr) __typeof_unqual__(expr)



#endif // C_PREPROCESSOR_GNU_TYPE_TRAITS_H