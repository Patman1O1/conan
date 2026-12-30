#ifndef C_PREPROCESSOR_STDDEF_H
#define C_PREPROCESSOR_STDDEF_H

// ISO Includes
#include <stddef.h>

// Local Includes
#include <preprocessor/stdc_version.h>
#include "preprocessor/private/stddef.h"


// ── `C_PP_TRUE`/`C_PP_FALSE` ────────────────────────────────────────────────
#if C_PP_STDC_VERSION_HAS_C23
    #define C_PP_TRUE true
    #define C_PP_FALSE false
#else
    #define C_PP_TRUE 1
    #define C_PP_FALSE 0
#endif


// ── `c_pp_alignas()` ────────────────────────────────────────────────────────
/**
 * Groups the various different keywords and expressions for the alignas in C
 * under one single macro. Depending on the ISO C standard and the compiler
 * toolchain used.
 *
 * ISO C23+ -> alignas(alignment)
 * ISO C11 & C17 -> _Alignas(alignment)
 * Clang/GNU -> __attribute__((aligned(alignment)))
 * MSVC -> __declspec(align(alignment))
 *
 * For all other implementations of C, the preprocessor halts with an error.
 */
// ────────────────────────────────────────────────────────────────────────────
#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_alignas(alignment) alignas(alignment)
#elif C_PP_STDC_VERSION_HAS_C11
    #define c_pp_alignas(alignment) _Alignas(alignment)
#elif defined(__GNUC__)
    #define c_pp_alignas(alignment) __attribute__((aligned(alignment)))
#elif defined(_MSC_VER)
    #define c_pp_alignas(alignment) __declspec(align(alignment))
#else
    #error "c_pp_alignas is not supported by this compiler."
#endif


// ── `c_pp_alignof()` ────────────────────────────────────────────────────────
/**
 * Groups the various different keywords for the alignof in C under one single
 * macro.
 *
 * ISO C23+ -> alignof(type)
 * ISO C11 & C17 -> _Alignof(type)
 * ISO C89 & C99 -> offsetof(struct { char c; type t; }, t)
 */
// ────────────────────────────────────────────────────────────────────────────
#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_alignof(type) alignof(type)
#elif C_PP_STDC_VERSION_HAS_C11
    #define c_pp_alignof(type) _Alignof(type)
#else
    #define c_pp_alignof(type) offsetof(struct { char c; type t; }, t)
#endif


// ── `c_pp_static_assert()` ──────────────────────────────────────────────────
/**
 * Groups the various different keywords for the static_assert in C under one
 * single macro.
 *
 * ISO C23+ -> static_assert(expr, msg)
 * ISO C11 & C17 -> _Static_assert(expr, msg)
 * ISO C89 & C99 -> extern char (
 *                      *c_pp_static_assert_check(void)
 *                  )[(expr) ? 1 : -1]
 */
// ────────────────────────────────────────────────────────────────────────────
#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_static_assert(expr, msg) static_assert(expr, msg)
#elif C_PP_STDC_VERSION_HAS_C11
    #define c_pp_static_assert(expr, msg) _Static_assert(expr, msg)
#else
    #define c_pp_static_assert(expr, msg) \
        extern char (*c_pp_static_assert_check(void))[(expr) ? 1 : -1]
#endif


// ── `c_pp_typeof()` ─────────────────────────────────────────────────────────
/**
 * Groups the various different keywords for the typeof in C under one single
 * macro.
 *
 * ISO C23+ -> typeof(expr)
 * GNU/Clang and MSVC 14.39+ -> __typeof__(expr)
 *
 * For all other implementations of C, the preprocessor halts with an error.
 */
#if C_PP_STDC_VERSION_HAS_C23
    #define c_pp_typeof(expr) typeof(expr)
#elif defined(__GNUC__) || (defined(_MSC_VER) && _MSC_VER >= 1939)
    #define c_pp_typeof(expr) __typeof__(expr)
#else
    #error "c_pp_typeof is not supported by this compiler"
#endif
// ────────────────────────────────────────────────────────────────────────────


// ── `C_PP_NULL` ─────────────────────────────────────────────────────────────
/**
 * Unifies the C23 `nullptr` keyword and `((void*)0)` (`NULL`) for all other
 * implementations of C.
 */
#if C_PP_STDC_VERSION_HAS_C23
    #define C_PP_NULL nullptr
#else
    #define C_PP_NULL ((void*)0)
#endif


// ── `c_pp_concat()` ─────────────────────────────────────────────────────────
/**
 * @a: The first token.
 * @b: The second token that will be concatenated to @a.
 *
 * Concatenates two tokens into one single token.
 */
#define c_pp_concat(a, b) c_pp_concat_(a, b)


// ── `c_pp_struct_group()` ───────────────────────────────────────────────────
/**
 * c_pp_struct_group() - Wrap a set of declarations in a mirrored struct.
 *
 * @name: The name of the struct group.
 * @...: The member declarations for the mirrored structs.
 *
 * Used to create an anonymous union of two structs with identical
 * layout and size: one anonymous and one named. The former can be
 * used normally without sub-struct naming, and the latter can be
 * used to reason about the start, end, and size of the group of
 * struct members.
 */
// ────────────────────────────────────────────────────────────────────────────
#define c_pp_struct_group(name, ...) \
    c_pp_struct_group_(/* no tag */, name, /* no attrs */, __VA_ARGS__)


// ── `c_pp_struct_group_attr()` ──────────────────────────────────────────────
/**
 * c_pp_struct_group_attr() - Create a struct_group() with trailing attributes
 *
 * @name: The identifier name of the mirrored sub-struct
 * @attrs: Any struct attributes to apply
 * @...: The member declarations for the mirrored structs
 *
 * Used to create an anonymous union of two structs with identical
 * layout and size: one anonymous and one named. The former can be
 * used normally without sub-struct naming, and the latter can be
 * used to reason about the start, end, and size of the group of
 * struct members. Includes structure attributes argument.
 */
// ────────────────────────────────────────────────────────────────────────────
#define c_pp_struct_group_attr(name, attrs, ...) \
    c_pp_struct_group_(/* no tag */, name, attrs, __VA_ARGS__)


// ── `c_pp_struct_group_tagged()` ────────────────────────────────────────────
/**
 * c_pp_struct_group_tagged() - Create a struct_group with a reusable tag
 *
 * @tag: The tag name for the named sub-struct
 * @name: The identifier name of the mirrored sub-struct
 * @...: The member declarations for the mirrored structs
 *
 * Used to create an anonymous union of two structs with identical
 * layout and size: one anonymous and one named. The former can be
 * used normally without sub-struct naming, and the latter can be
 * used to reason about the start, end, and size of the group of
 * struct members. Includes struct tag argument for the named copy,
 * so the specified layout can be reused later.
 */
// ────────────────────────────────────────────────────────────────────────────
#define struct_group_tagged(tag, name, ...) \
    c_pp_struct_group_(tag, name, /* no attrs */, __VA_ARGS__)


// ── `c_pp_sizeof_field()` ───────────────────────────────────────────────────
/**
 * c_pp_sizeof_field() - Report the size of a struct field in bytes.
 *
 * @type: The structure containing the field of interest.
 * @field: The field to return the size of.
 */
// ────────────────────────────────────────────────────────────────────────────
#define c_pp_sizeof_field(type, field) sizeof((((type*)0)->field))


// ── `c_pp_offsetof_end()` ───────────────────────────────────────────────────
/**
 * c_pp_offsetof_end() - Report the offset of a struct field within the struct.
 *
 * @type: The type of the structure.
 * @member: The member within the structure to get the end offset of.
 */
// ────────────────────────────────────────────────────────────────────────────
#define c_pp_offsetof_end(type, member) \
    (offsetof(type, member) + c_pp_sizeof_field(type, member))


#endif // C_PREPROCESSOR_STDDEF_H