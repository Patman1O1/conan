// Example container: a singly linked list with one type parameter.
//
//     #define i_type Name, Type
//     #include "slist.h"

// 1. Start the template
#include <ctmpl/begin.h>

// 2. Things that are the same for every element type go in a normal guard.
// The types are in a macro only so that slist_declare() can make them early.
#ifndef SLIST_H
#define SLIST_H
    #define slist_types_(SELF, T)                             \
        typedef T SELF##_value;                               \
        typedef struct SELF##_node SELF##_node;               \
        typedef struct { SELF##_value *ref; } SELF##_iter;    \
        typedef struct SELF { SELF##_node *head; ct_aux_struct } SELF

    // Declare the types ahead of time, then define i_declared with i_type
    #define slist_declare(Name, T) slist_types_(Name, T)
#endif

// 3. Types
#ifndef i_declared
ct_deftypes(slist_types_, Self, i_key);
#endif
typedef i_keyraw ct_raw;
struct ct_node {
    ct_value value; // Must be first: iterators point to it
    ct_node *next;
};

// 4. Declarations
CT_API ct_value *ct_memb(_push)(Self *self, ct_value value);
CT_API void ct_memb(_pop)(Self *self);
CT_API void ct_memb(_drop)(Self *self);
CT_API void ct_memb(_reverse)(Self *self);
#ifndef i_no_clone
CT_API Self ct_memb(_clone)(const Self *self);
#endif
#ifdef ct_has_eq
CT_API ct_value *ct_memb(_find)(const Self *self, ct_raw raw);
#endif

CT_INLINE ct_iter ct_memb(_begin)(const Self *self) {
    ct_iter it = {self->head ? &self->head->value : NULL};
    return it;
}

CT_INLINE void ct_memb(_next)(ct_iter *it) {
    ct_node *next = ((ct_node *)(void *)it->ref)->next;
    it->ref = next ? &next->value : NULL;
}

#ifndef i_no_emplace
CT_INLINE ct_value *ct_memb(_emplace)(Self *self, ct_raw raw) {
    return ct_memb(_push)(self, i_keyfrom(raw));
}
#endif

CT_INLINE void ct_memb(_put_n)(Self *self, const ct_raw *raw, ptrdiff_t n) {
    for (; n > 0; --n, ++raw) {
        ct_memb(_push)(self, i_keyfrom((*raw)));
    }
}

CT_INLINE Self ct_memb(_with_n)(const ct_raw *raw, ptrdiff_t n) {
    Self out;
    memset(&out, 0, sizeof out);
    ct_memb(_put_n)(&out, raw, n);
    return out;
}

// 5. Definitions
#ifdef i_implement
CT_DEF ct_value *ct_memb(_push)(Self *self, ct_value value) {
    ct_node *node = ct_new(ct_node, 1);
    if (node == NULL) {
        return NULL;
    }
    node->value = value;
    node->next = self->head;
    self->head = node;
    return &node->value;
}

CT_DEF void ct_memb(_pop)(Self *self) {
    ct_node *node = self->head;
    self->head = node->next;
    i_keydrop((&node->value));
    i_free(node, ct_sizeof *node);
}

CT_DEF void ct_memb(_drop)(Self *self) {
    while (self->head != NULL) {
        ct_memb(_pop)(self);
    }
}

CT_DEF void ct_memb(_reverse)(Self *self) {
    ct_node *reversed = NULL;
    while (self->head != NULL) {
        ct_node *node = self->head;
        self->head = node->next;
        node->next = reversed;
        reversed = node;
    }
    self->head = reversed;
}

#ifndef i_no_clone
CT_DEF Self ct_memb(_clone)(const Self *self) {
    Self out = *self; // Copies aux too
    out.head = NULL;
    ct_foreach (it, Self, *self) {
        ct_memb(_push)(&out, i_keyclone((*it.ref)));
    }
    ct_memb(_reverse)(&out);
    return out;
}
#endif

#ifdef ct_has_eq
CT_DEF ct_value *ct_memb(_find)(const Self *self, ct_raw raw) {
    ct_foreach (it, Self, *self) {
        const ct_raw other = i_keytoraw(it.ref);
        if (i_eq((&other), (&raw))) {
            return it.ref;
        }
    }
    return NULL;
}
#endif
#endif // i_implement

// 6. End the template
#include <ctmpl/end.h>
