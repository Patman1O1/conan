/* Derived from STC 5.0 (https://github.com/stclib/STC), include/stc/common.h.
 *
 * Copyright (c) 2025 Tyge Løvset
 * Copyright (c) 2026 Patman1O1
 * SPDX-License-Identifier: MIT
 *
 * The full license text is in the LICENSE file. */
#ifndef CTMPL_COMMON_H
#define CTMPL_COMMON_H

// Helpers that don't depend on a template's parameters. <ctmpl/begin.h>
// includes this file, so include it directly only for the helpers alone.

// ISO Includes
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
    #define CT_INLINE static inline __attribute__((unused))
#else
    #define CT_INLINE static inline
#endif

// ── Preprocessor ────────────────────────────────────────────────────────────
#define ct_join0(a, b) a##b
#define ct_join(a, b) ct_join0(a, b)
#define ct_expand(...) __VA_ARGS__ // Extra expansion, needed by MSVC

// Pick one argument: with `#define i_type A, B`, ct_select(ct_arg_2, i_type)
// is B.
#define ct_select(arg, ...) ct_expand(arg(__VA_ARGS__, , ))
#define ct_arg_1(a, ...) a
#define ct_arg_2(a, b, ...) b
#define ct_arg_3(a, b, c, ...) c

// Overload a macro on its number of arguments (1 to 8): ct_overload(f, x, y)
// calls f_2(x, y).
#define ct_overload(name, ...) \
    ct_join(ct_join0(name, _), ct_numargs(__VA_ARGS__))(__VA_ARGS__)
#define ct_numargs(...) ct_numargs_((__VA_ARGS__, 8, 7, 6, 5, 4, 3, 2, 1, 0))
#define ct_numargs_(args) ct_expand(ct_arg_n_ args)
#define ct_arg_n_(_1, _2, _3, _4, _5, _6, _7, _8, n, ...) n

// ── Types and sizes ─────────────────────────────────────────────────────────
// Sizes are signed (ptrdiff_t), as in STC.
#define ct_sizeof (ptrdiff_t)sizeof

// The container that holds member `m`, from a pointer to that member
#define ct_container_of(p, C, m) \
    ((C *)((char *)(1 ? (p) : &((C *)0)->m) - offsetof(C, m)))

#ifndef __cplusplus
    #define ct_literal(T) (T)
    #define ct_make_array(T, ...) ((T[])__VA_ARGS__)
#else
    #define ct_literal(T) T
    template <typename T, size_t N> struct ct_array_ { T data[N]; };
    #define ct_make_array(T, ...)                                 \
        (ct_array_<T, sizeof((T[])__VA_ARGS__) / sizeof(T)>{__VA_ARGS__} \
             .data)
#endif

// Replaced by <ctmpl/begin.h> when a container has i_aux. Empty here so that
// types can be declared before any template.
#ifndef ct_aux_struct
    #define ct_aux_struct
#endif

// ── Default allocator ───────────────────────────────────────────────────────
// Define all four before the first include to replace them everywhere, or use
// i_allocator to replace them for one container.
#ifndef ct_malloc
    #define ct_malloc(size) malloc((size_t)(size))
    #define ct_calloc(n, size) calloc((size_t)(n), (size_t)(size))
    #define ct_realloc(ptr, old_size, size) \
        ((void)(old_size), realloc(ptr, (size_t)(size)))
    #define ct_free(ptr, size) ((void)(size), free(ptr))
#endif

// ── Default element operations ──────────────────────────────────────────────
#define ct_default_eq(x, y) (*(x) == *(y))
#define ct_default_less(x, y) (*(x) < *(y))
#define ct_default_hash(p) ct_hash_n(p, ct_sizeof *(p))
#define ct_default_clone(v) (v)
#define ct_default_toraw(vp) (*(vp))
#define ct_default_drop(vp) ((void)(vp))

// ── Hashing ─────────────────────────────────────────────────────────────────
CT_INLINE size_t ct_hash_bytes(const void *key, ptrdiff_t len) {
    uint64_t block = 0, hash = 0x811c9dc5;
    const unsigned char *bytes = (const unsigned char *)key;
    for (; len >= 8; bytes += 8, len -= 8) {
        memcpy(&block, bytes, 8);
        hash = (hash ^ block) * 0x89bb179901000193u;
    }
    memcpy(&block, bytes, (size_t)len);
    hash = (hash ^ block) * 0xb0340f4501000193u;
    return (size_t)(hash ^ (hash >> 3));
}

CT_INLINE size_t ct_hash_n(const void *key, ptrdiff_t len) {
    uint64_t b8;
    uint32_t b4;
    switch (len) {
    case 8:
        memcpy(&b8, key, 8);
        return (size_t)(b8 * 0xc6a4a7935bd1e99du);
    case 4:
        memcpy(&b4, key, 4);
        return (size_t)(b4 * 0xa2ffeb2f01000193u);
    default:
        return ct_hash_bytes(key, len);
    }
}

CT_INLINE size_t ct_hash_str(const char *str) {
    return ct_hash_bytes(str, (ptrdiff_t)strlen(str));
}

// ── `ct_str` ────────────────────────────────────────────────────────────────
// Non-owning C string "class". `#define i_rawclass ct_str` makes elements
// that compare and hash by their text instead of their address.
typedef const char *ct_str;
#define ct_str_cmp(xp, yp) strcmp(*(xp), *(yp))
#define ct_str_eq(xp, yp) (ct_str_cmp(xp, yp) == 0)
#define ct_str_hash(p) ct_hash_str(*(p))
#define ct_str_clone(s) (s)
#define ct_str_drop(p) ((void)(p))

// ── Using containers ────────────────────────────────────────────────────────
// These work with any container that follows the naming convention they use.

// Needs C_iter (a struct with a `ref` member that is NULL at the end),
// C_value, C_begin and C_next.
//   ct_foreach(it, C, container)
//   ct_foreach(it, C, first_iter, end_iter)
#define ct_foreach(...) ct_expand(ct_overload(ct_foreach, __VA_ARGS__))
#define ct_foreach_3(it, C, cnt) \
    for (C##_iter it = C##_begin(&cnt); it.ref; C##_next(&it))
#define ct_foreach_4(it, C, start, end)                                  \
    for (C##_iter it = (start), *ct_end_ = (C##_iter *)(void *)(end).ref; \
         it.ref != (C##_value *)(void *)ct_end_; C##_next(&it))

// Needs C_raw and C_with_n: C c = ct_make(C, {1, 2, 3});
#define ct_make(C, ...)                           \
    C##_with_n(ct_make_array(C##_raw, __VA_ARGS__), \
               ct_sizeof((C##_raw[])__VA_ARGS__) / ct_sizeof(C##_raw))

// Needs C_raw and C_put_n: ct_push(C, &c, {4, 5});
#define ct_push(C, cnt, ...)                         \
    C##_put_n(cnt, ct_make_array(C##_raw, __VA_ARGS__), \
              ct_sizeof((C##_raw[])__VA_ARGS__) / ct_sizeof(C##_raw))

// Needs C_drop: ct_drop(C, &a, &b);
#define ct_drop(C, ...)                                                \
    do {                                                               \
        C *ct_list_[] = {__VA_ARGS__};                                 \
        for (size_t ct_i_ = 0; ct_i_ < sizeof ct_list_ / sizeof(C *); \
             ++ct_i_)                                                  \
            C##_drop(ct_list_[ct_i_]);                                 \
    } while (0)

#endif // CTMPL_COMMON_H
