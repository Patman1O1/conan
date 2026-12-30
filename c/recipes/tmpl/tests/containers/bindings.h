// Not a container: wraps the operations <ctmpl/begin.h> chose for a type in
// functions, so that tests can check them one by one.
#include <ctmpl/begin.h>

CT_INLINE i_keyraw ct_memb(_toraw)(const i_key *key) {
    return i_keytoraw(key);
}
CT_INLINE bool ct_memb(_eq)(i_keyraw x, i_keyraw y) {
    return i_eq((&x), (&y));
}
#ifndef i_no_hash
CT_INLINE size_t ct_memb(_hash)(i_keyraw x) { return i_hash((&x)); }
#endif
CT_INLINE bool ct_memb(_has_emplace)(void) {
#ifdef i_no_emplace
    return false;
#else
    return true;
#endif
}
CT_INLINE bool ct_memb(_can_clone)(void) {
#ifdef i_no_clone
    return false;
#else
    return true;
#endif
}

#include <ctmpl/end.h>
