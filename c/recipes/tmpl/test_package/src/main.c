// ISO Includes
#include <stdio.h>

// A minimal container, to check that the installed headers work
#define i_type Ints, int
#include <ctmpl/begin.h>
typedef i_key ct_value;
typedef struct Self {
    ct_value *data;
    ptrdiff_t size, capacity;
} Self;

CT_INLINE void ct_memb(_drop)(Self *self) {
    while (self->size > 0) {
        i_keydrop((&self->data[--self->size]));
    }
    i_free(self->data, self->capacity * ct_sizeof(ct_value));
}

CT_INLINE Self ct_memb(_with_capacity)(ptrdiff_t capacity) {
    Self out = {ct_new(ct_value, capacity), 0, capacity};
    return out;
}
#include <ctmpl/end.h>

int main(void) {
    Ints ints = Ints_with_capacity(4);
    if (ints.data == NULL) {
        return 1;
    }
    ints.data[ints.size++] = 42;
    printf("ctmpl works: %d\n", ints.data[0]);
    Ints_drop(&ints);
    return 0;
}
