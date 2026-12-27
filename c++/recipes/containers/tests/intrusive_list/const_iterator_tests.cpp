// ISO C Includes

// ISO C++ Includes
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_list.hpp"

namespace containers::detail::intrusive_list::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using detail::intrusive_list::const_iterator;

    using detail::intrusive_list::iterator;

    namespace {
        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit item(const int value) noexcept : value(value) {}
        };

        // ── Test Fixtures ───────────────────────────────────────────────────
        // A list of two elements.
        class two_items : public ::testing::Test {
        protected:
            // ── Fields ──────────────────────────────────────────────────────
            struct item first{101};

            struct item second{102};

            containers::intrusive_list<struct item> items;

            // ── Constructors ────────────────────────────────────────────────
            two_items() {
                this->items.push_back(this->first);
                this->items.push_back(this->second);
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto begin() noexcept -> const_iterator<struct item> {
                return this->items.cbegin();
            }

            [[nodiscard]]
            auto end() noexcept -> const_iterator<struct item> {
                return this->items.cend();
            }
        };

        class constructor_tests : public two_items {};

        class operator_tests : public two_items {};

        class method_tests : public two_items {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, type_traits) {
        static_assert(std::bidirectional_iterator<const_iterator<item>>);
        static_assert(
            std::is_nothrow_default_constructible_v<const_iterator<item>>
        );
        static_assert(std::is_trivially_copyable_v<const_iterator<item>>);
        static_assert(std::is_trivially_destructible_v<const_iterator<item>>);
        static_assert(sizeof(const_iterator<item>) == sizeof(void*));

        SUCCEED();
    }

    TEST_F(constructor_tests, conversion_is_one_way) {
        static_assert(
            std::is_nothrow_convertible_v<iterator<item>, const_iterator<item>>
        );
        static_assert(
            !std::is_constructible_v<iterator<item>, const_iterator<item>>
        );

        const const_iterator<item> converted = this->items.begin();
        EXPECT_EQ(converted, this->items.cbegin());
        EXPECT_EQ(this->items.begin(), converted);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, equality) {
        EXPECT_EQ(this->begin(), this->begin());
        EXPECT_NE(this->begin(), this->end());
        EXPECT_EQ(const_iterator<item>(), const_iterator<item>());
    }

    TEST_F(operator_tests, dereference__refers_to_the_object) {
        static_assert(
            std::is_same_v<decltype(*this->begin()), const item&>
        );
        static_assert(
            std::is_same_v<
                decltype(this->begin().operator->()),
                const item*
            >
        );

        EXPECT_EQ(std::addressof(*this->begin()), &this->first);
        EXPECT_EQ(this->begin()->value, 101);
    }

    TEST_F(operator_tests, increment__stops_at_the_end) {
        auto it = this->begin();
        EXPECT_EQ(&*it++, &this->first);
        EXPECT_EQ(&*it, &this->second);
        EXPECT_EQ(++it, this->end());
        EXPECT_EQ(++it, this->end());
    }

    TEST_F(operator_tests, decrement__stops_at_the_start) {
        auto it = this->end();
        EXPECT_EQ(&*--it, &this->second);
        EXPECT_EQ(&*it--, &this->second);
        EXPECT_EQ(&*it, &this->first);
        EXPECT_EQ(--it, this->begin());
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_value) {
        EXPECT_TRUE(this->begin().has_value());
        EXPECT_FALSE(this->end().has_value());
        EXPECT_FALSE(const_iterator<item>().has_value());
    }

    TEST_F(method_tests, value__throws_at_the_end) {
        EXPECT_EQ(&this->begin().value(), &this->first);
        EXPECT_THROW(
            static_cast<void>(this->end().value()),
            std::runtime_error
        );
        EXPECT_THROW(
            static_cast<void>(const_iterator<item>().value()),
            std::runtime_error
        );
    }

    TEST_F(method_tests, try_value__is_empty_at_the_end) {
        const auto found = this->begin().try_value();
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(&found->get(), &this->first);
        EXPECT_FALSE(this->end().try_value().has_value());
    }

    TEST_F(method_tests, next__throws_at_the_end) {
        auto it = this->begin();
        EXPECT_EQ(&it.next(), &this->first);
        EXPECT_EQ(&it.next(), &this->second);
        EXPECT_THROW(static_cast<void>(it.next()), std::runtime_error);
    }

    TEST_F(method_tests, try_next__is_empty_at_the_end) {
        auto it = this->begin();
        const auto found = it.try_next();
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(&found->get(), &this->first);
        EXPECT_TRUE(it.try_next().has_value());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_EQ(it, this->end());
    }
} // namespace containers::detail::intrusive_list::const_iterator_testing
