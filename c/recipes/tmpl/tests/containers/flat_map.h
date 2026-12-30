// Example container: a map with two type parameters, kept as a sorted array.
//
//     #define i_type Name, Key, Value
//     #include "flat_map.h"

// Traits go before <ctmpl/begin.h>
#define ct_is_map    // Has i_val as well as i_key
#define ct_is_sorted // Always needs i_cmp
#include <ctmpl/begin.h>

typedef i_key ct_key;
typedef i_val ct_mapped;
typedef i_keyraw ct_keyraw;
typedef i_valraw ct_rmapped;
typedef struct ct_value {
    ct_key first;
    ct_mapped second;
} ct_value;
typedef struct ct_iter {
    ct_value *ref, *end;
} ct_iter;
typedef struct Self {
    ct_value *data;
    ptrdiff_t size, capacity;
    ct_aux_struct
} Self;

CT_API ptrdiff_t ct_memb(_lower_bound)(const Self *self, ct_keyraw key);
CT_API ct_value *ct_memb(_get)(const Self *self, ct_keyraw key);
CT_API ct_value *ct_memb(_insert_or_assign)(Self *self, ct_key key,
                                            ct_mapped mapped);
CT_API bool ct_memb(_erase)(Self *self, ct_keyraw key);
CT_API void ct_memb(_drop)(Self *self);

CT_INLINE ct_iter ct_memb(_begin)(const Self *self) {
    ct_iter it = {self->size ? self->data : NULL,
                  self->size ? self->data + self->size : NULL};
    return it;
}

CT_INLINE void ct_memb(_next)(ct_iter *it) {
    if (++it->ref == it->end) {
        it->ref = NULL;
    }
}

#ifndef i_no_emplace
CT_INLINE ct_value *ct_memb(_emplace)(Self *self, ct_keyraw key,
                                      ct_rmapped mapped) {
    return ct_memb(_insert_or_assign)(self, i_keyfrom(key),
                                      i_valfrom(mapped));
}
#endif

#ifdef i_implement
CT_DEF ptrdiff_t ct_memb(_lower_bound)(const Self *self, ct_keyraw key) {
    ptrdiff_t low = 0, high = self->size;
    while (low < high) {
        const ptrdiff_t mid = low + (high - low) / 2;
        const ct_keyraw other = i_keytoraw((&self->data[mid].first));
        if (i_less((&other), (&key))) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return low;
}

CT_DEF ct_value *ct_memb(_get)(const Self *self, ct_keyraw key) {
    const ptrdiff_t i = ct_memb(_lower_bound)(self, key);
    if (i == self->size) {
        return NULL;
    }
    const ct_keyraw other = i_keytoraw((&self->data[i].first));
    return i_cmp((&other), (&key)) == 0 ? &self->data[i] : NULL;
}

// Takes ownership of both arguments. If out of memory, drops them and returns
// NULL.
CT_DEF ct_value *ct_memb(_insert_or_assign)(Self *self, ct_key key,
                                            ct_mapped mapped) {
    ct_value *found = ct_memb(_get)(self, i_keytoraw((&key)));
    if (found != NULL) {
        i_keydrop((&key));
        i_valdrop((&found->second));
        found->second = mapped;
        return found;
    }
    if (self->size == self->capacity) {
        const ptrdiff_t capacity = self->capacity * 2 + 4;
        ct_value *data = (ct_value *)i_realloc(
            self->data, self->capacity * ct_sizeof(ct_value),
            capacity * ct_sizeof(ct_value));
        if (data == NULL) {
            i_keydrop((&key));
            i_valdrop((&mapped));
            return NULL;
        }
        self->data = data;
        self->capacity = capacity;
    }
    const ptrdiff_t i = ct_memb(_lower_bound)(self, i_keytoraw((&key)));
    ct_value *value = &self->data[i];
    memmove(value + 1, value, (size_t)(self->size - i) * sizeof *value);
    value->first = key;
    value->second = mapped;
    ++self->size;
    return value;
}

CT_DEF bool ct_memb(_erase)(Self *self, ct_keyraw key) {
    ct_value *value = ct_memb(_get)(self, key);
    if (value == NULL) {
        return false;
    }
    i_keydrop((&value->first));
    i_valdrop((&value->second));
    --self->size;
    memmove(value, value + 1,
            (size_t)(self->data + self->size - value) * sizeof *value);
    return true;
}

CT_DEF void ct_memb(_drop)(Self *self) {
    for (ptrdiff_t i = 0; i < self->size; ++i) {
        i_keydrop((&self->data[i].first));
        i_valdrop((&self->data[i].second));
    }
    i_free(self->data, self->capacity * ct_sizeof(ct_value));
    self->data = NULL;
    self->size = self->capacity = 0;
}
#endif // i_implement

#include <ctmpl/end.h>
