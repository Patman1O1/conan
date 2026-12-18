#ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_CONCEPTS_HPP
#define COLLECTIONS_DETAIL_CIRCULAR_ARRAY_CONCEPTS_HPP

// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Local Includes

namespace collections::detail::circular_array {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `T[]{args...}` is valid: each argument copy-initializes a `T`
    // without narrowing, exactly as aggregate initialization would.
    template<typename T, typename... Args>
    concept list_initializable = requires(Args&&... args) {
        std::type_identity_t<T[]>{std::forward<Args>(args)...};
    };

    // Whether `T[]{{}}` is valid: a `T` can be copy-initialized from `{}`,
    // which is how aggregate initialization fills elements left without a
    // value. Unlike `std::default_initializable`, this rules out a type
    // whose default constructor is `explicit`.
    template<typename T>
    concept list_value_initializable = requires {
        std::type_identity_t<T[]>{{}};
    };
} // namespace collections::detail::circular_array

#endif // #ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_CONCEPTS_HPP
