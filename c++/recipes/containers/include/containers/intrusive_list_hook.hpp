#ifndef CONTAINERS_INTRUSIVE_LIST_HOOK_HPP
#define CONTAINERS_INTRUSIVE_LIST_HOOK_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>

namespace containers {
    // ── `class intrusive_list` Forward Declaration ──────────────────────────
    template<typename, typename>
    class intrusive_list;
} // namespace containers

namespace containers::detail::intrusive_list {
    // ── `class iterator` Forward Declaration ────────────────────────────────
    template<typename, typename>
    class iterator;

    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;
} // namespace containers::detail::intrusive_list

namespace containers {
    // ── `class intrusive_list_hook` Definition ──────────────────────────────
    // Holds the links of an element of `intrusive_list<T, Tag>`, which `T`
    // must publicly inherit this from. To let one object be in several lists
    // at once, inherit one hook for each, with different tags.
    //
    // The links belong to the object and not to its value: copying, moving or
    // assigning an object never changes which lists either object is in. A
    // linked object must not be destroyed.
    template<typename Tag = void>
    class intrusive_list_hook {
    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename>
        friend class intrusive_list;

        template<typename, typename>
        friend class detail::intrusive_list::iterator;

        template<typename, typename>
        friend class detail::intrusive_list::const_iterator;

        // ── `struct links` Definition ───────────────────────────────────────
        struct links {
            // ── Fields ──────────────────────────────────────────────────────
            // Null in the first element of a list.
            intrusive_list_hook* prev = nullptr;

            // Never null in an element, as the end of a list has a hook too.
            intrusive_list_hook* next = nullptr;
        };

        // ── Fields ──────────────────────────────────────────────────────────
        // A single field, so that `T` inherits only one name that could clash
        // with its own.
        struct links links_;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_list_hook() noexcept : links_() {}

        // The new hook is unlinked, even if the other one is linked.
        constexpr intrusive_list_hook(
            const intrusive_list_hook&
        ) noexcept : intrusive_list_hook() {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~intrusive_list_hook() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        // Both hooks keep their own links.
        constexpr auto operator=(
            const intrusive_list_hook&
        ) noexcept -> intrusive_list_hook& {
            return *this;
        }

        // Hooks always compare equal, so a class that inherits one can still
        // default its own comparisons. These accept only hooks themselves, as
        // otherwise every class without comparisons would inherit these.
        template<std::same_as<intrusive_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool {
            return true;
        }

        template<std::same_as<intrusive_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether the object is in a list.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            return this->links_.next != nullptr;
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_LIST_HOOK_HPP
