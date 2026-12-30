#ifndef PREPROCESSOR_PRIVATE_STDDEF_H
#define PREPROCESSOR_PRIVATE_STDDEF_H

// ── `c_pp_concat_` ──────────────────────────────────────────────────────────
#define c_pp_concat_(a, b) a##b

// ── `c_pp_struct_group_tag__` ───────────────────────────────────────────────
#ifndef __cplusplus
    #define c_pp_struct_group_tag__(tag) tag
#else
    #define c_pp_struct_group_tag__(tag)
#endif

#define c_pp_struct_group_(tag, name, attrs, ...)                       \
    union {                                                             \
	struct { __VA_ARGS__ } attrs;                                   \
	struct c_pp_struct_group_tag__(tag) { __VA_ARGS__ } attrs name; \
    } attrs

#endif // PREPROCESSOR_PRIVATE_STDDEF_H
