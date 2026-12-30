/* Derived from STC 5.0 (https://github.com/stclib/STC), include/stc/priv/linkage2.h and template2.h.
 *
 * Copyright (c) 2025 Tyge Løvset
 * Copyright (c) 2026 Patman1O1
 * SPDX-License-Identifier: MIT
 *
 * The full license text is in the LICENSE file. */

// Ends a template: clears every parameter so the next one starts fresh.

#ifndef ct_active_
    #error "ctmpl: <ctmpl/end.h> without <ctmpl/begin.h>"
#endif
#undef ct_active_

// ── Set by the user ─────────────────────────────────────────────────────────
#undef i_type
#undef i_tag
#undef i_opt
#undef i_capacity
#undef i_aux

#undef i_key
#undef i_keypro
#undef i_keyclass
#undef i_rawclass
#undef i_keyclone
#undef i_keydrop
#undef i_keyraw
#undef i_keyfrom
#undef i_keytoraw
#undef i_cmp
#undef i_less
#undef i_eq
#undef i_hash

#undef i_val
#undef i_valpro
#undef i_valclass
#undef i_valclone
#undef i_valdrop
#undef i_valraw
#undef i_valfrom
#undef i_valtoraw

#undef i_use_cmp
#undef i_use_eq
#undef i_no_hash
#undef i_no_clone
#undef i_no_emplace
#undef i_declared

#undef i_allocator
#undef i_malloc
#undef i_calloc
#undef i_realloc
#undef i_free

#undef i_static
#undef i_header
#undef i_implement

// ── Set by the container header ─────────────────────────────────────────────
#undef ct_prefix
#undef ct_is_map
#undef ct_is_hashed
#undef ct_is_sorted

// ── Set by <ctmpl/begin.h> ──────────────────────────────────────────────────
#undef Self
#undef CT_API
#undef CT_DEF
#undef ct_has_cmp
#undef ct_has_eq

// Left empty, not undefined, so that a type macro which uses it also works
// outside a template, to declare a container's types early.
#undef ct_aux_struct
#define ct_aux_struct
