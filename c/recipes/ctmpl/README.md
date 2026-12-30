# ctmpl

Headers for writing your own generic data structures in C. This is the code
that [STC](https://github.com/stclib/STC) 5.0 uses to turn

```c
#define i_type Ints, int
#include "stack.h"
```

into a typed container, taken out of STC so that it works without any of STC's
containers. It needs C99 or later and also works from C++.

| Header             | Purpose                                                           |
|--------------------|-------------------------------------------------------------------|
| `<ctmpl/begin.h>`  | Reads the user's `i_` macros and fills in everything they omitted |
| `<ctmpl/end.h>`    | Clears all of them, so the next include makes another type        |
| `<ctmpl/common.h>` | Hashing, `ct_foreach`, `ct_make` and other plain helpers          |

## Write a container

`stack.h`:

```c
#include <ctmpl/begin.h>

typedef i_key ct_value;    // Ints_value
typedef struct Self {      // Ints
    ct_value *data;
    ptrdiff_t size, capacity;
} Self;

CT_API bool ct_memb(_push)(Self *self, ct_value value); // Ints_push
CT_API void ct_memb(_drop)(Self *self);                 // Ints_drop

#ifdef i_implement
CT_DEF bool ct_memb(_push)(Self *self, ct_value value) {
    if (self->size == self->capacity) {
        ptrdiff_t capacity = self->capacity * 2 + 4;
        ct_value *data = (ct_value *)i_realloc(
            self->data, self->capacity * ct_sizeof(ct_value),
            capacity * ct_sizeof(ct_value));
        if (data == NULL) {
            return false;
        }
        self->data = data;
        self->capacity = capacity;
    }
    self->data[self->size++] = value;
    return true;
}

CT_DEF void ct_memb(_drop)(Self *self) {
    while (self->size > 0) {
        --self->size;
        i_keydrop((&self->data[self->size]));
    }
    i_free(self->data, self->capacity * ct_sizeof(ct_value));
}
#endif

#include <ctmpl/end.h>
```

Don't put an include guard around the file, because each include makes a new
type. Two complete examples are in `tests/containers`: `slist.h`, a linked list,
and `flat_map.h`, a sorted map with keys and values.

### Names you write with

| Macro | Meaning |
|-------|---------|
| `Self`, `ct_memb(_push)` | The container's type, and `Name_push` |
| `ct_value`, `ct_key`, `ct_mapped`, `ct_raw`, `ct_keyraw`, `ct_rmapped`, `ct_iter`, `ct_result`, `ct_node` | `Name_value`, `Name_key` and so on. You define these types |
| `i_key`, `i_val` | The element type, or the key and mapped types |
| `i_keyraw`, `i_valraw` | The type used for lookup and emplace. Same as above unless the user sets it |
| `i_keyclone(v)`, `i_keydrop(p)`, `i_keyfrom(raw)`, `i_keytoraw(p)` | Element operations. The `i_val` versions exist for maps |
| `i_eq(x, y)`, `i_less(x, y)`, `i_cmp(x, y)`, `i_hash(x)` | Take pointers to `i_keyraw` |
| `i_malloc`, `i_calloc`, `i_realloc`, `i_free` | The user's allocator. `i_realloc` and `i_free` also take the old size |
| `ct_new(T, n)`, `ct_new_zeroed(T, n)` | Typed allocation with that allocator |
| `CT_API`, `CT_DEF`, `CT_INLINE` | Go on declarations, definitions and inline functions |
| `ct_aux_struct` | Put it last in `Self` to support `i_aux` |

Wrap arguments that are expressions in an extra pair of parentheses, as in
`i_keydrop((&node->value))`, because users may write these macros without any.

### Traits you set before `<ctmpl/begin.h>`

| Macro | Effect |
|-------|--------|
| `ct_is_map` | The container has `i_val` too: `#define i_type Name, Key, Val` |
| `ct_is_sorted` | Classes always get `i_cmp`, without the user asking for it |
| `ct_is_hashed` | Classes always get `i_eq`, without the user asking for it |
| `ct_prefix` | Names types that have no `i_type`: `list_` and `i_key int` make `list_int` |

### Conditions to test

| Condition | Meaning |
|-----------|---------|
| `#ifdef i_implement` | Emit function definitions |
| `#ifndef i_no_clone` | Elements can be cloned |
| `#ifndef i_no_emplace` | Elements convert from `i_keyraw`, so emplace functions are useful |
| `#ifdef ct_has_eq`, `#ifdef ct_has_cmp` | The user asked for equality or ordering |
| `#ifndef i_declared` | The types don't exist yet |

## Use a container

The parameters are the same as STC's:

```c
#define i_type Ints, int      // Name, Type
#include "stack.h"

#define i_type Names          // Uses Text_clone, Text_drop, Text_from,
#define i_keypro Text         // Text_toraw and the type Text_raw
#include "stack.h"

#define i_type Points, struct Point
#define i_cmp(x, y) ((x)->x - (y)->x)
#define i_allocator arena     // Uses arena_malloc, arena_realloc, ...
#include "stack.h"
```

To give your own element operations, name the type with `i_key`:

```c
#define i_type Points
#define i_key struct Point
#define i_keyclone(p) (Point_copy(p))
#define i_keydrop(p) (Point_free(p))
#include "stack.h"
```

Others are `i_keyclass` (a class without a conversion type), `i_rawclass`,
`i_use_cmp`, `i_use_eq`, `i_no_clone`, `i_no_hash`, `i_tag`, `i_aux`,
`i_capacity`, and `i_opt` to set several flags at once.

Functions are `static` by default. To compile them only once, define `i_header`
next to `i_type` in your own header, and in one source file define
`i_implement` before including that header.

## Differences from STC

- `c_` and `_c_` names are now `ct_`, `STC_` names are `CT_`, and `_m_value` is
  `ct_value`. Both libraries can be used in the same file.
- `_i_is_map`, `_i_is_hash` and `_i_sorted` are now `ct_is_map`, `ct_is_hashed`
  and `ct_is_sorted`, and `<ctmpl/end.h>` clears them.
- Ordering by `i_keyraw` without `i_cmp` or `i_less` is an error. STC has this
  check too, but it never triggers.
- Leaving out `<ctmpl/end.h>` is an error.
- STC's deprecated parameters, `i_import`, warning pragmas, and special cases
  for `arc` and `box` are gone.

## License

MIT. Most of this code is copyright Tyge Løvset, the author of STC. Keep the
notice in `LICENSE` when you copy it.
