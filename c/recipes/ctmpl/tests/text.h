#ifndef CTMPL_TESTS_TEXT_H
#define CTMPL_TESTS_TEXT_H

// An owning string that can be used as i_keypro and i_valpro. It counts the
// strings that are alive, so tests can check that containers drop them.

#include <ctmpl/common.h>

typedef struct { char *str; } Text;
typedef const char *Text_raw;

static int text_alive = 0;

CT_INLINE Text Text_from(const char *str) {
    const size_t size = strlen(str) + 1;
    Text out = {(char *)malloc(size)};
    if (out.str == NULL) {
        abort();
    }
    memcpy(out.str, str, size);
    ++text_alive;
    return out;
}
CT_INLINE Text Text_clone(Text text) { return Text_from(text.str); }
CT_INLINE void Text_drop(const Text *text) {
    free(text->str);
    --text_alive;
}
CT_INLINE Text_raw Text_toraw(const Text *text) { return text->str; }

#define Text_raw_cmp ct_str_cmp
#define Text_raw_eq ct_str_eq
#define Text_raw_hash ct_str_hash

#endif // CTMPL_TESTS_TEXT_H
