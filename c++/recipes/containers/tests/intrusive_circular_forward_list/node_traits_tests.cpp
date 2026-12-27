// ISO C Includes

// ISO C++ Includes
#include <string>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_circular_forward_list/node_base.hpp"
#include "containers/detail/intrusive_circular_forward_list/node_traits.hpp"
#include "containers/intrusive_circular_forward_list_hook.hpp"

namespace containers::detail::intrusive_circular_forward_list::node_traits_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_forward_list_hook;

    using intrusive_circular_forward_list::node_base;

    using intrusive_circular_forward_list::node_traits;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class method_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        struct first_tag;

        struct second_tag;

        // ── `struct item` Definition ────────────────────────────────────────
        // Its hooks aren't at its own address.
        struct item :
            public std::string,
            public intrusive_circular_forward_list_hook<first_tag>,
            public intrusive_circular_forward_list_hook<second_tag> {};
    } // namespace

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, conversions_are_inverse) {
        struct item element;
        node_base* const first =
            node_traits<item, first_tag>::to_node(element);
        node_base* const second =
            node_traits<item, second_tag>::to_node(element);

        EXPECT_NE(first, second);
        EXPECT_EQ(
            (&node_traits<item, first_tag>::to_element(first)),
            &element
        );
        EXPECT_EQ(
            (&node_traits<item, second_tag>::to_element(second)),
            &element
        );
    }
} // namespace containers::detail::intrusive_circular_forward_list::node_traits_testing
