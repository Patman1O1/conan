// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <iterator>
#include <stdexcept>
#include <tuple>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_binary_search_tree.hpp>

namespace containers::intrusive_binary_search_tree_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using detail::intrusive_binary_search_tree::iterator;

    namespace {
        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_binary_search_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // Not compared, so it can change while this is in a tree.
            int label = 0;

            // ── Constructors ────────────────────────────────────────────────
            explicit item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool { return lhs.value < rhs.value; }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_tree = containers::intrusive_binary_search_tree<item>;

        using it_type = iterator<item>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        // Has a tree of three elements, with one on each side of the root.
        class tree_tests : public ::testing::Test {
        protected:
            // ── Fields ──────────────────────────────────────────────────────
            struct item first{1};

            struct item second{2};

            struct item third{3};

            item_tree tree;

            // ── Constructors ────────────────────────────────────────────────
            tree_tests() {
                this->tree.insert(this->second);
                this->tree.insert(this->first);
                this->tree.insert(this->third);
            }
        };

        class operator_tests : public tree_tests {};

        class method_tests : public tree_tests {};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, elements_are_mutable) {
        static_assert(std::bidirectional_iterator<it_type>);
        static_assert(!std::random_access_iterator<it_type>);
        static_assert(
            std::is_same_v<std::iter_reference_t<it_type>, item&>
        );
        static_assert(std::is_same_v<it_type::value_type, item>);
        static_assert(std::is_same_v<it_type::pointer, item*>);
        static_assert(
            std::is_same_v<it_type::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_singular) {
        it_type it;

        EXPECT_EQ(it, it_type());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;
        --it;

        EXPECT_EQ(it, it_type());
        static_assert(std::is_trivially_copyable_v<it_type>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment_and_decrement) {
        it_type it = this->tree.begin();

        EXPECT_EQ(&*it, &this->first);
        EXPECT_EQ(&*it++, &this->first);
        EXPECT_EQ(&*it, &this->second);
        EXPECT_EQ(&*++it, &this->third);
        EXPECT_EQ(&*it--, &this->third);
        EXPECT_EQ(&*it, &this->second);
        EXPECT_EQ(&*--it, &this->first);
    }

    TEST_F(operator_tests, stops_at_both_ends) {
        it_type front = this->tree.begin();
        it_type back = this->tree.end();

        EXPECT_EQ(--front, this->tree.begin());
        EXPECT_EQ(++back, this->tree.end());

        item_tree empty;
        it_type it = empty.end();

        EXPECT_EQ(--it, empty.end());
        EXPECT_EQ(++it, empty.end());
    }

    TEST_F(operator_tests, arrow) {
        const it_type it = this->tree.begin();

        EXPECT_EQ(it->value, 1);
        EXPECT_EQ(it.operator->(), &this->first);
    }

    TEST_F(operator_tests, changes_elements) {
        this->tree.begin()->label = 7;
        (*std::next(this->tree.begin())).label = 8;

        EXPECT_EQ(this->first.label, 7);
        EXPECT_EQ(this->second.label, 8);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        const it_type it = this->tree.begin();
        const it_type last = this->tree.end();

        EXPECT_TRUE(it.has_value());
        EXPECT_EQ(&it.value(), &this->first);
        EXPECT_EQ(&it.try_value()->get(), &this->first);
        EXPECT_FALSE(last.has_value());
        EXPECT_FALSE(last.try_value().has_value());
        EXPECT_THROW(std::ignore = last.value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        it_type it = this->tree.begin();

        EXPECT_EQ(&it.next(), &this->first);
        EXPECT_EQ(&it.try_next()->get(), &this->second);
        EXPECT_EQ(&it.next(), &this->third);
        EXPECT_EQ(it, this->tree.end());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::intrusive_binary_search_tree_iterator_testing
