// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>
#include <iterator>
#include <stdexcept>
#include <tuple>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_avl_tree.hpp>

namespace containers::detail::intrusive_avl_tree::iterator_testing {
    namespace {
        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_avl_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            int extra = 0;

            // ── Constructors ────────────────────────────────────────────────
            explicit item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_tree = containers::intrusive_avl_tree<struct item>;

        using item_iterator = intrusive_avl_tree::iterator<struct item>;

        using const_item_iterator =
            intrusive_avl_tree::const_iterator<struct item>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        // Tests that run on both iterators, over the values 1, 2 and 3.
        template<typename Iterator>
        class iterator_tests : public ::testing::Test {
        protected:
            // ── Fields ──────────────────────────────────────────────────────
            std::array<struct item, 3> items{item(2), item(1), item(3)};

            item_tree tree{items.begin(), items.end()};

            Iterator first = tree.begin();

            Iterator last = tree.end();
        };

        using iterator_types =
            ::testing::Types<item_iterator, const_item_iterator>;

        TYPED_TEST_SUITE(iterator_tests, iterator_types);
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::bidirectional_iterator<item_iterator>);
        static_assert(std::bidirectional_iterator<const_item_iterator>);
        static_assert(
            std::is_same_v<std::iter_reference_t<item_iterator>, struct item&>
        );
        static_assert(
            std::is_same_v<
                std::iter_reference_t<const_item_iterator>,
                const struct item&
            >
        );
        static_assert(
            std::is_same_v<item_iterator::pointer, struct item*>
        );
        static_assert(
            std::is_same_v<const_item_iterator::pointer, const struct item*>
        );
        static_assert(std::is_trivially_copyable_v<item_iterator>);
        static_assert(std::is_trivially_copyable_v<const_item_iterator>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, converts_only_to_const) {
        static_assert(
            std::is_convertible_v<item_iterator, const_item_iterator>
        );
        static_assert(
            !std::is_constructible_v<item_iterator, const_item_iterator>
        );
        static_assert(
            std::sentinel_for<const_item_iterator, item_iterator>
        );

        SUCCEED();
    }

    // ── Iterator Tests ──────────────────────────────────────────────────────
    TYPED_TEST(iterator_tests, default_constructor__is_singular) {
        TypeParam it;

        EXPECT_EQ(it, TypeParam());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;
        --it;

        EXPECT_EQ(it, TypeParam());
    }

    TYPED_TEST(iterator_tests, increment_and_decrement) {
        TypeParam it = this->first;

        EXPECT_EQ(it->value, 1);
        EXPECT_EQ((it++)->value, 1);
        EXPECT_EQ(it->value, 2);
        EXPECT_EQ((++it)->value, 3);
        EXPECT_EQ((it--)->value, 3);
        EXPECT_EQ(it->value, 2);
        EXPECT_EQ((--it)->value, 1);
    }

    TYPED_TEST(iterator_tests, stops_at_both_ends) {
        TypeParam it = this->first;
        --it;
        EXPECT_EQ(it, this->first);

        it = this->last;
        ++it;
        EXPECT_EQ(it, this->last);
        EXPECT_EQ((--it)->value, 3);
    }

    TYPED_TEST(iterator_tests, dereference__gives_object_itself) {
        EXPECT_EQ(&*this->first, &this->items[1]);
        EXPECT_EQ(this->first.operator->(), &this->items[1]);
    }

    TYPED_TEST(iterator_tests, value_and_next) {
        TypeParam it = this->first;

        EXPECT_EQ(&it.value(), &this->items[1]);
        EXPECT_EQ(&it.next(), &this->items[1]);
        EXPECT_EQ(&it.next(), &this->items[0]);
        EXPECT_EQ(&it.next(), &this->items[2]);
        EXPECT_FALSE(it.has_value());
        EXPECT_THROW(std::ignore = it.value(), std::runtime_error);
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }

    TYPED_TEST(iterator_tests, try_value_and_try_next) {
        TypeParam it = this->first;

        EXPECT_EQ(&it.try_value()->get(), &this->items[1]);
        EXPECT_EQ(&it.try_next()->get(), &this->items[1]);
        EXPECT_EQ(&it.try_next()->get(), &this->items[0]);
        EXPECT_EQ(&it.try_next()->get(), &this->items[2]);
        EXPECT_FALSE(it.try_value().has_value());
        EXPECT_FALSE(it.try_next().has_value());
    }

    TYPED_TEST(iterator_tests, has_value__false_once_erased) {
        EXPECT_TRUE(this->first.has_value());

        this->tree.erase(this->first);

        EXPECT_FALSE(this->first.has_value());
    }

    TEST_F(type_alias_tests, iterator__changes_element) {
        struct item only(1);
        item_tree tree;
        tree.insert(only);

        tree.begin()->extra = 7;

        EXPECT_EQ(only.extra, 7);
    }
} // namespace containers::detail::intrusive_avl_tree::iterator_testing
