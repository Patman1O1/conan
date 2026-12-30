/* Derived from STC 5.0 (https://github.com/stclib/STC), include/stc/priv/linkage.h and template.h.
 *
 * Copyright (c) 2025 Tyge Løvset
 * Copyright (c) 2026 Patman1O1
 * SPDX-License-Identifier: MIT
 *
 * The full license text is in the LICENSE file. */

// Starts a template. A container header includes this file, writes its types
// and functions with the macros below, then includes <ctmpl/end.h>.
//
// There is no include guard on purpose: every include makes a new type.

#ifdef ct_active_
    #error "ctmpl: the previous template is missing #include <ctmpl/end.h>"
#endif
#define ct_active_

#include <ctmpl/common.h>

// ── Names for the container's author ────────────────────────────────────────
#ifndef CTMPL_BEGIN_H
#define CTMPL_BEGIN_H
    // ct_memb(_push) is Name_push
    #define ct_memb(name) ct_join(Self, name)

    #define ct_value ct_memb(_value)
    #define ct_key ct_memb(_key)
    #define ct_mapped ct_memb(_mapped)
    #define ct_raw ct_memb(_raw)
    #define ct_keyraw ct_memb(_keyraw)
    #define ct_rmapped ct_memb(_rmapped)
    #define ct_iter ct_memb(_iter)
    #define ct_result ct_memb(_result)
    #define ct_node ct_memb(_node)

    // Calls a macro that defines types, with its arguments expanded first, so
    // that the macro can paste onto them. Needs at least one extra argument.
    #define ct_deftypes(macro, self, ...) ct_expand(macro(self, __VA_ARGS__))

    // Typed allocation through the container's allocator
    #define ct_new(T, n) ((T *)i_malloc((n) * ct_sizeof(T)))
    #define ct_new_zeroed(T, n) ((T *)i_calloc((n), ct_sizeof(T)))

    // Flags for i_opt, a short way to define the i_ macros of the same name
    #define ct_declared (1 << 0)
    #define ct_no_clone (1 << 2)
    #define ct_no_hash (1 << 4)
    #define ct_use_cmp (1 << 5)
    #define ct_use_eq (1 << 6)
#endif // CTMPL_BEGIN_H

// ── Linkage ─────────────────────────────────────────────────────────────────
// CT_API goes on declarations and CT_DEF on definitions. Definitions go inside
// `#ifdef i_implement`. By default everything is static. With i_header only
// declarations are made, and one source file defines i_implement.
#undef CT_API
#undef CT_DEF
#if !defined(i_static) && !defined(CT_STATIC) &&     \
    (defined(i_header) || defined(CT_HEADER) ||      \
     defined(i_implement) || defined(CT_IMPLEMENT))
    #define CT_API extern
    #define CT_DEF
    #if defined(CT_IMPLEMENT) && !defined(i_implement)
        #define i_implement
    #endif
#else
    #ifndef i_implement
        #define i_implement
    #endif
    #define CT_API CT_INLINE
    #define CT_DEF static
#endif

// ── Allocator ───────────────────────────────────────────────────────────────
#ifndef i_allocator
    #ifdef CT_ALLOCATOR
        #define i_allocator CT_ALLOCATOR
    #else
        #define i_allocator ct
    #endif
#endif
#ifndef i_malloc
    #define i_malloc ct_join(i_allocator, _malloc)
    #define i_calloc ct_join(i_allocator, _calloc)
    #define i_realloc ct_join(i_allocator, _realloc)
    #define i_free ct_join(i_allocator, _free)
#endif

// ── Extra members ───────────────────────────────────────────────────────────
// Put ct_aux_struct last in the container's struct to support i_aux.
#undef ct_aux_struct
#ifdef i_aux
    #define ct_aux_struct struct { i_aux } aux;
#else
    #define ct_aux_struct
#endif

// ── Options ─────────────────────────────────────────────────────────────────
#ifdef i_opt
    #if (i_opt) & ct_declared
        #define i_declared
    #endif
    #if (i_opt) & ct_no_clone
        #define i_no_clone
    #endif
    #if (i_opt) & ct_no_hash
        #define i_no_hash
    #endif
    #if (i_opt) & ct_use_cmp
        #define i_use_cmp
    #endif
    #if (i_opt) & ct_use_eq
        #define i_use_eq
    #endif
#endif

// ── Container name and element types ────────────────────────────────────────
#if defined(i_type) && !(defined(i_key) || defined(i_keyclass) || \
                         defined(i_keypro) || defined(i_rawclass))
    // #define i_type Name, Key[, Val]
    #define Self ct_select(ct_arg_1, i_type)
    #define i_key ct_select(ct_arg_2, i_type)
    #if defined(ct_is_map) && !defined(i_val) && !defined(i_valclass) && \
        !defined(i_valpro)
        #define i_val ct_select(ct_arg_3, i_type)
    #endif
#elif defined(i_type)
    #define Self i_type
#elif defined(ct_prefix)
    // Without i_type, the name is the container's prefix and i_tag or i_key
    #define Self ct_join(ct_prefix, i_tag)
#else
    #error "ctmpl: define i_type (or ct_prefix in the container header)"
#endif

#if defined(i_rawclass) && !(defined(i_key) || defined(i_keyclass) || \
                             defined(i_keypro))
    #define i_key i_rawclass
    #ifndef i_keytoraw
        #define i_keytoraw ct_default_toraw
    #endif
#endif

// i_keypro K: K is a class with a conversion type K_raw
#ifdef i_keypro
    #define i_keyclass i_keypro
    #define i_rawclass ct_join(i_keypro, _raw)
#endif

#if defined(i_rawclass)
    #ifndef i_keyraw
        #define i_keyraw i_rawclass
    #endif
#elif defined(i_keyclass) && !defined(i_keyraw)
    #define i_rawclass i_keyclass
#endif

// i_keyclass K: use K_clone, K_drop, K_from and K_toraw
#ifdef i_keyclass
    #ifndef i_key
        #define i_key i_keyclass
    #endif
    #if !defined(i_keyclone) && !defined(i_no_clone)
        #define i_keyclone ct_join(i_keyclass, _clone)
    #endif
    #ifndef i_keydrop
        #define i_keydrop ct_join(i_keyclass, _drop)
    #endif
    #if !defined(i_keyfrom) && defined(i_keyraw)
        #define i_keyfrom ct_join(i_keyclass, _from)
    #elif !defined(i_keyfrom) && !defined(i_no_clone)
        #define i_keyfrom ct_join(i_keyclass, _clone)
    #endif
    #if !defined(i_keytoraw) && defined(i_keyraw)
        #define i_keytoraw ct_join(i_keyclass, _toraw)
    #endif
#endif

// ── Comparison and hashing ──────────────────────────────────────────────────
// ct_has_cmp and ct_has_eq say whether the user asked for functions that need
// ordering (such as sort) or equality (such as find).
#if defined(i_use_cmp) || defined(i_cmp) || defined(i_less)
    #define ct_has_cmp
#endif
#if defined(i_use_cmp) || defined(i_cmp) || defined(i_use_eq) || defined(i_eq)
    #define ct_has_eq
#endif

// i_rawclass R: use R_cmp, R_eq and R_hash
#ifdef i_rawclass
    #if !(defined(i_cmp) || defined(i_less)) && \
        (defined(i_use_cmp) || defined(ct_is_sorted))
        #define i_cmp ct_join(i_rawclass, _cmp)
    #endif
    #if !defined(i_eq) && \
        (defined(i_use_eq) || defined(i_hash) || defined(ct_is_hashed))
        #define i_eq ct_join(i_rawclass, _eq)
    #endif
    #if !(defined(i_hash) || defined(i_no_hash))
        #define i_hash ct_join(i_rawclass, _hash)
    #endif
#endif

// ── Checks ──────────────────────────────────────────────────────────────────
#ifndef i_key
    #error "ctmpl: no element type, define i_type Name, Type or i_key"
#endif
#if defined(i_keyraw) && !defined(i_keytoraw)
    #error "ctmpl: i_keyraw needs i_keytoraw"
#endif
#if !defined(i_no_clone) && (defined(i_keyclone) != defined(i_keydrop))
    #error "ctmpl: define both i_keyclone and i_keydrop, or i_no_clone"
#endif
#if defined(i_keyraw) && !defined(i_cmp) && !defined(i_less) && \
    (defined(i_use_cmp) || defined(ct_is_sorted))
    #error "ctmpl: ordering by i_keyraw needs i_cmp or i_less"
#endif

// ── Defaults for keys ───────────────────────────────────────────────────────
#ifndef i_eq
    #ifdef i_cmp
        #define i_eq(x, y) ((i_cmp(x, y)) == 0)
    #else
        #define i_eq(x, y) ct_default_eq(x, y)
    #endif
#endif
#ifndef i_less
    #ifdef i_cmp
        #define i_less(x, y) ((i_cmp(x, y)) < 0)
    #else
        #define i_less(x, y) ct_default_less(x, y)
    #endif
#endif
#ifndef i_cmp
    #define i_cmp(x, y) ((i_less(y, x)) - (i_less(x, y)))
#endif
#if !defined(i_hash) && !defined(i_no_hash)
    #define i_hash ct_default_hash
#endif

#ifndef i_tag
    #define i_tag i_key
#endif

// Emplace functions are worth having only when some i_keyfrom or i_valfrom
// converts. Write them inside `#ifndef i_no_emplace`.
#ifndef i_no_emplace
    #define i_no_emplace
#endif

#ifdef i_keyfrom
    #undef i_no_emplace
#elif defined(i_keyclone) && !defined(i_keyraw)
    #define i_keyfrom i_keyclone
#else
    #define i_keyfrom ct_default_clone
#endif
#ifndef i_keyraw
    #define i_keyraw i_key
#endif
#ifndef i_keytoraw
    #define i_keytoraw ct_default_toraw
#endif
#ifndef i_keyclone
    #define i_keyclone ct_default_clone
#endif
#ifndef i_keydrop
    #define i_keydrop ct_default_drop
#endif

// ── Mapped values, for containers that define ct_is_map ─────────────────────
#ifdef ct_is_map
    #ifdef i_valpro
        #define i_valclass i_valpro
        #define i_valraw ct_join(i_valpro, _raw)
    #endif

    #ifdef i_valclass
        #ifndef i_val
            #define i_val i_valclass
        #endif
        #if !defined(i_valclone) && !defined(i_no_clone)
            #define i_valclone ct_join(i_valclass, _clone)
        #endif
        #ifndef i_valdrop
            #define i_valdrop ct_join(i_valclass, _drop)
        #endif
        #if !defined(i_valfrom) && defined(i_valraw)
            #define i_valfrom ct_join(i_valclass, _from)
        #elif !defined(i_valfrom) && !defined(i_no_clone)
            #define i_valfrom ct_join(i_valclass, _clone)
        #endif
        #if !defined(i_valtoraw) && defined(i_valraw)
            #define i_valtoraw ct_join(i_valclass, _toraw)
        #endif
    #endif

    #ifndef i_val
        #error "ctmpl: no mapped type, define i_type Name, Key, Val or i_val"
    #endif
    #if defined(i_valraw) && !defined(i_valtoraw)
        #error "ctmpl: i_valraw needs i_valtoraw"
    #endif
    #if !defined(i_no_clone) && (defined(i_valclone) != defined(i_valdrop))
        #error "ctmpl: define both i_valclone and i_valdrop, or i_no_clone"
    #endif

    #ifdef i_valfrom
        #undef i_no_emplace
    #elif defined(i_valclone) && !defined(i_valraw)
        #define i_valfrom i_valclone
    #else
        #define i_valfrom ct_default_clone
    #endif
    #ifndef i_valraw
        #define i_valraw i_val
    #endif
    #ifndef i_valtoraw
        #define i_valtoraw ct_default_toraw
    #endif
    #ifndef i_valclone
        #define i_valclone ct_default_clone
    #endif
    #ifndef i_valdrop
        #define i_valdrop ct_default_drop
    #endif
#endif
