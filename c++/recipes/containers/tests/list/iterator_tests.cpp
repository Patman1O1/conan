// ISO C Includes

// ISO C++ Includes
#include <memory>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/list/iterator.hpp"

namespace containers {
    // ── Using declarations ──────────────────────────────────────────────────

    // ── `class list` Definition ─────────────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class list {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        
        // ── Methods ─────────────────────────────────────────────────────────
    };
} // namespace containers

namespace containers::detail::list::iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Functions ───────────────────────────────────────────────────────
        
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    
    // ── Destructor Tests ────────────────────────────────────────────────────
    
    // ── Operator Tests ──────────────────────────────────────────────────────
    
    // ── Method Tests ────────────────────────────────────────────────────────

} // namespace containers::detail::list::iterator_testing
