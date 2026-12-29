// ISO C Includes

// ISO C++ Includes
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_circular_list.hpp"

namespace containers::detail::intrusive_circular_list::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_list_hook;

    using intrusive_circular_list::const_iterator;

    using intrusive_circular_list::iterator;

    namespace {
        // ── `struct item` Definition ────────────────────────────────────────
        template<typename T>
        struct item : public intrusive_circular_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            T value;

            // ── Constructors ────────────────────────────────────────────────
            explicit item(T value) : value(std::move(value)) {}
        };

        // ── Test Fixtures ───────────────────────────────────────────────────
        // A list of two elements, for each type of value.
        template<typename T>
        class const_iterator_tests : public ::testing::Test {
        protected:
            // ── Type Aliases ────────────────────────────────────────────────
            using list_type = containers::intrusive_circular_list<item<T>>;

            using tested = const_iterator<item<T>>;

            // ── Fields ──────────────────────────────────────────────────────
            struct item<T> first{T{}};

            struct item<T> second{T{}};

            list_type list;

            // ── Constructors ────────────────────────────────────────────────
            const_iterator_tests() {
                this->list.push_back(this->first);
                this->list.push_back(this->second);
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto begin() -> tested { return this->list.cbegin(); }

            [[nodiscard]]
            auto end() -> tested { return this->list.cend(); }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using value_types = ::testing::Types<int, double, std::string>;
    } // namespace

    TYPED_TEST_SUITE(const_iterator_tests, value_types);

    // ── Constructor Tests ───────────────────────────────────────────────────
    TYPED_TEST(const_iterator_tests, satisfies_bidirectional_iterator) {
        using tested = TestFixture::tested;

        static_assert(std::bidirectional_iterator<tested>);
        static_assert(!std::random_access_iterator<tested>);
        static_assert(std::is_trivially_copyable_v<tested>);
        static_assert(std::is_nothrow_default_constructible_v<tested>);
        static_assert(sizeof(tested) == sizeof(void*));

        SUCCEED();
    }

    TYPED_TEST(const_iterator_tests, conversion__is_one_way) {
        using mutable_type = iterator<item<TypeParam>>;
        using const_type = const_iterator<item<TypeParam>>;

        static_assert(std::is_nothrow_convertible_v<mutable_type, const_type>);
        static_assert(!std::is_constructible_v<mutable_type, const_type>);

        const const_type converted = this->list.begin();
        EXPECT_EQ(std::addressof(*converted), &this->first);
        EXPECT_TRUE(converted == this->list.begin());
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TYPED_TEST(const_iterator_tests, dereference__refers_to_the_object) {
        static_assert(
            std::is_same_v<decltype(*this->begin()), const item<TypeParam>&>
        );

        EXPECT_EQ(std::addressof(*this->begin()), &this->first);
        EXPECT_EQ(this->begin().operator->(), &this->first);
        EXPECT_EQ(
            std::addressof(this->begin()->value),
            &this->first.value
        );
    }

    TYPED_TEST(const_iterator_tests, equality) {
        EXPECT_TRUE(this->begin() == this->begin());
        EXPECT_FALSE(this->begin() == this->end());
        EXPECT_FALSE(this->begin() == typename TestFixture::tested{});
    }

    TYPED_TEST(const_iterator_tests, increment__goes_around) {
        auto it = this->begin();

        EXPECT_EQ(std::addressof(*it++), &this->first);
        EXPECT_EQ(std::addressof(*it), &this->second);
        EXPECT_EQ(++it, this->end());
        EXPECT_EQ(++it, this->begin());
    }

    TYPED_TEST(const_iterator_tests, decrement__goes_around) {
        auto it = this->end();

        EXPECT_EQ(std::addressof(*--it), &this->second);
        EXPECT_EQ(std::addressof(*it--), &this->second);
        EXPECT_EQ(it, this->begin());
        EXPECT_EQ(--it, this->end());
    }

    TYPED_TEST(const_iterator_tests, singular__stays_where_it_is) {
        typename TestFixture::tested none;

        EXPECT_EQ(++none, typename TestFixture::tested{});
        EXPECT_EQ(--none, typename TestFixture::tested{});
        EXPECT_FALSE(none.has_value());
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TYPED_TEST(const_iterator_tests, value__throws_at_the_end) {
        EXPECT_TRUE(this->begin().has_value());
        EXPECT_EQ(std::addressof(this->begin().value()), &this->first);
        EXPECT_EQ(
            std::addressof(this->begin().try_value()->get()),
            &this->first
        );

        EXPECT_FALSE(this->end().has_value());
        EXPECT_FALSE(this->end().try_value().has_value());
        EXPECT_THROW(
            static_cast<void>(this->end().value()),
            std::runtime_error
        );
    }

    TYPED_TEST(const_iterator_tests, next__throws_at_the_end) {
        auto it = this->begin();

        EXPECT_EQ(std::addressof(it.next()), &this->first);
        EXPECT_EQ(std::addressof(it.next()), &this->second);
        EXPECT_THROW(static_cast<void>(it.next()), std::runtime_error);
        EXPECT_EQ(it, this->end());
    }

    TYPED_TEST(const_iterator_tests, try_next__marks_each_lap) {
        auto it = this->begin();

        for (int lap = 0; lap < 3; ++lap) {
            EXPECT_EQ(std::addressof(it.try_next()->get()), &this->first);
            EXPECT_EQ(std::addressof(it.try_next()->get()), &this->second);
            EXPECT_FALSE(it.try_next().has_value());
        }
    }
} // namespace containers::detail::intrusive_circular_list::const_iterator_testing
