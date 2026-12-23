// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "collections/detail/forward_list/node_handle.hpp"

namespace collections::detail::forward_list::node_handle_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using forward_list::node_handle;

    namespace {
        // ── Constants ───────────────────────────────────────────────────────
        const auto dummy_node = reinterpret_cast<struct node_base*>(
            0xdeadbeef
        );

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────


    // ── Destructor Tests ────────────────────────────────────────────────────


    // ── Operator Tests ──────────────────────────────────────────────────────


    // ── Method Tests ────────────────────────────────────────────────────────

} // namespace collections::detail::forward_list::node_handle_testing
