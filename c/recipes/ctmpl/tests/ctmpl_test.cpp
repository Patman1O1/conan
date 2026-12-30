// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// STL Includes
#include <string>
#include <vector>

// Local Includes
#include "shared_list.h"
#include "text.h"

namespace ctmpl_testing {

using ::testing::ElementsAre;

// ── Allocator that counts bytes ─────────────────────────────────────────────
ptrdiff_t bytes_in_use = 0;

void *counting_malloc(ptrdiff_t size) {
    bytes_in_use += size;
    return malloc(static_cast<size_t>(size));
}
[[maybe_unused]] void *counting_calloc(ptrdiff_t n, ptrdiff_t size) {
    bytes_in_use += n * size;
    return calloc(static_cast<size_t>(n), static_cast<size_t>(size));
}
void *counting_realloc(void *ptr, ptrdiff_t old_size, ptrdiff_t size) {
    bytes_in_use += size - old_size;
    return realloc(ptr, static_cast<size_t>(size));
}
void counting_free(void *ptr, ptrdiff_t size) {
    bytes_in_use -= size;
    free(ptr);
}

// ── Containers under test ───────────────────────────────────────────────────
#define i_type IntList, int
#define i_use_eq
#include "containers/slist.h"

#define i_type CountedList, double
#define i_allocator counting
#include "containers/slist.h"

#define i_type CountedMap, int, int
#define i_allocator counting
#include "containers/flat_map.h"

#define i_type AuxList, int
#define i_aux int pushes; const char *label;
#include "containers/slist.h"

#define i_type TextList
#define i_keypro Text
#define i_use_eq
#include "containers/slist.h"

#define i_type NoCloneList, int
#define i_opt (ct_no_clone | ct_use_eq)
#include "containers/slist.h"

// Named from the prefix and the tag
#define ct_prefix list_
#define i_key int
#define i_tag small
#include "containers/slist.h"

#define ct_prefix list_
#define i_key short
#include "containers/slist.h"

slist_declare(EarlyList, int);
struct Owner {
    EarlyList list;
};
#define i_type EarlyList, int
#define i_declared
#include "containers/slist.h"

#define i_type SquareMap, int, long
#include "containers/flat_map.h"

#define i_type DescendingMap, int, int
#define i_less(x, y) (*(x) > *(y))
#include "containers/flat_map.h"

#define i_type TextMap
#define i_keypro Text
#define i_valpro Text
#include "containers/flat_map.h"

#define i_type StrMap
#define i_rawclass ct_str
#define i_val int
#include "containers/flat_map.h"

// ── Bindings under test ─────────────────────────────────────────────────────
#define i_type PlainBinding, int
#include "containers/bindings.h"

struct Point {
    int x, y;
};
#define i_type CmpBinding, Point
#define i_cmp(a, b) ((a)->x - (b)->x)
#define i_no_hash
#include "containers/bindings.h"

#define ct_is_hashed
#define i_type HashedBinding
#define i_keypro Text
#include "containers/bindings.h"

#define i_type OwnOpsBinding, Point
#define i_keyraw int
#define i_keyfrom(raw) (Point{(raw), 0})
#define i_keytoraw(p) ((p)->x)
#define i_hash(p) static_cast<size_t>(*(p) * 10)
#define i_no_clone
#include "containers/bindings.h"

template <typename List, typename Iter>
auto values(const List &list, Iter it, void (*next)(Iter *)) {
    std::vector<std::remove_pointer_t<decltype(it.ref)>> out;
    for (; it.ref != nullptr; next(&it)) {
        out.push_back(*it.ref);
    }
    (void)list;
    return out;
}

// ── Tests ───────────────────────────────────────────────────────────────────
TEST(List, PushesFindsAndClones) {
    IntList list = ct_make(IntList, {1, 2, 3});
    ct_push(IntList, &list, {4, 5});
    EXPECT_THAT(values(list, IntList_begin(&list), IntList_next),
                ElementsAre(5, 4, 3, 2, 1));
    EXPECT_EQ(*IntList_find(&list, 3), 3);
    EXPECT_EQ(IntList_find(&list, 9), nullptr);

    IntList copy = IntList_clone(&list);
    IntList_pop(&list);
    EXPECT_THAT(values(copy, IntList_begin(&copy), IntList_next),
                ElementsAre(5, 4, 3, 2, 1));
    ct_drop(IntList, &list, &copy);
    EXPECT_EQ(list.head, nullptr);
}

TEST(List, ForeachRangeStopsBeforeEnd) {
    IntList list = ct_make(IntList, {1, 2, 3, 4});
    IntList_iter end = IntList_begin(&list);
    IntList_next(&end);
    IntList_next(&end);
    std::vector<int> seen;
    ct_foreach (it, IntList, IntList_begin(&list), end) {
        seen.push_back(*it.ref);
    }
    EXPECT_THAT(seen, ElementsAre(4, 3));
    IntList_drop(&list);
}

TEST(List, OwnsItsElements) {
    ASSERT_EQ(text_alive, 0);
    TextList list = ct_make(TextList, {"a", "b"});
    TextList_emplace(&list, "c");
    EXPECT_EQ(text_alive, 3);
    EXPECT_STREQ(TextList_find(&list, "b")->str, "b");
    TextList copy = TextList_clone(&list);
    EXPECT_EQ(text_alive, 6);
    ct_drop(TextList, &list, &copy);
    EXPECT_EQ(text_alive, 0);
}

TEST(List, UsesTheAllocator) {
    CountedList list = ct_make(CountedList, {1.0, 2.0});
    EXPECT_EQ(bytes_in_use, 2 * ct_sizeof(CountedList_node));
    CountedList_drop(&list);
    EXPECT_EQ(bytes_in_use, 0);
}

TEST(List, HasAuxMembers) {
    AuxList list = {};
    list.aux.pushes = 7;
    list.aux.label = "label";
    AuxList_push(&list, 1);
    AuxList copy = AuxList_clone(&list);
    EXPECT_EQ(copy.aux.pushes, 7);
    ct_drop(AuxList, &list, &copy);
    // The next templates must not inherit aux
    EXPECT_EQ(sizeof(IntList), sizeof(void *));
}

TEST(List, HonorsOptions) {
    NoCloneList list = ct_make(NoCloneList, {1, 2});
    EXPECT_NE(NoCloneList_find(&list, 2), nullptr);
    NoCloneList_drop(&list);
}

TEST(List, IsNamedFromPrefixAndTag) {
    list_small tagged = ct_make(list_small, {1});
    list_short keyed = ct_make(list_short, {2});
    EXPECT_EQ(tagged.head->value + keyed.head->value, 3);
    list_small_drop(&tagged);
    list_short_drop(&keyed);
}

TEST(List, CanBeDeclaredEarly) {
    Owner owner = {};
    EarlyList_push(&owner.list, 1);
    EXPECT_EQ(owner.list.head->value, 1);
    EarlyList_drop(&owner.list);
}

TEST(List, CanBeDefinedInAnotherFile) {
    SharedList list = ct_make(SharedList, {1, 2});
    SharedList_reverse(&list);
    EXPECT_THAT(values(list, SharedList_begin(&list), SharedList_next),
                ElementsAre(1, 2));
    SharedList_drop(&list);
}

TEST(List, WorksInC) {
    EXPECT_EQ(run_c_checks(), 0);
}

TEST(Map, SortsAssignsAndErases) {
    SquareMap map = {};
    for (int i : {5, 1, 4, 2, 3, 0, 6}) {
        SquareMap_insert_or_assign(&map, i, static_cast<long>(i) * i);
    }
    SquareMap_insert_or_assign(&map, 3, -1);
    EXPECT_TRUE(SquareMap_erase(&map, 0));
    EXPECT_FALSE(SquareMap_erase(&map, 0));
    std::vector<int> keys;
    std::vector<long> mapped;
    ct_foreach (it, SquareMap, map) {
        keys.push_back(it.ref->first);
        mapped.push_back(it.ref->second);
    }
    EXPECT_THAT(keys, ElementsAre(1, 2, 3, 4, 5, 6));
    EXPECT_THAT(mapped, ElementsAre(1, 4, -1, 16, 25, 36));
    SquareMap_drop(&map);
}

TEST(Map, UsesACustomOrder) {
    DescendingMap map = {};
    for (int i : {2, 3, 1}) {
        DescendingMap_insert_or_assign(&map, i, i);
    }
    EXPECT_EQ(map.data[0].first, 3);
    EXPECT_EQ(DescendingMap_get(&map, 1)->second, 1);
    DescendingMap_drop(&map);
}

TEST(Map, OwnsItsKeysAndValues) {
    ASSERT_EQ(text_alive, 0);
    TextMap map = {};
    TextMap_emplace(&map, "x", "1");
    TextMap_emplace(&map, "x", "2");
    TextMap_emplace(&map, "a", "3");
    EXPECT_EQ(text_alive, 4);
    EXPECT_STREQ(TextMap_get(&map, "x")->second.str, "2");
    EXPECT_TRUE(TextMap_erase(&map, "a"));
    EXPECT_EQ(text_alive, 2);
    TextMap_drop(&map);
    EXPECT_EQ(text_alive, 0);
}

TEST(Map, ComparesCStringsByText) {
    StrMap map = {};
    StrMap_insert_or_assign(&map, "key", 1);
    const std::string same_text = "key";
    EXPECT_NE(StrMap_get(&map, same_text.c_str()), nullptr);
    StrMap_drop(&map);
}

TEST(Map, UsesTheAllocator) {
    CountedMap map = {};
    for (int i = 0; i < 20; ++i) {
        CountedMap_insert_or_assign(&map, i, i);
    }
    EXPECT_EQ(bytes_in_use, map.capacity * ct_sizeof(CountedMap_value));
    CountedMap_drop(&map);
    EXPECT_EQ(bytes_in_use, 0);
}

TEST(Bindings, HaveDefaults) {
    const int value = 3;
    EXPECT_EQ(PlainBinding_toraw(&value), 3);
    EXPECT_TRUE(PlainBinding_eq(3, 3));
    EXPECT_FALSE(PlainBinding_eq(3, 4));
    EXPECT_EQ(PlainBinding_hash(3), PlainBinding_hash(3));
    EXPECT_NE(PlainBinding_hash(3), PlainBinding_hash(4));
    EXPECT_FALSE(PlainBinding_has_emplace());
    EXPECT_TRUE(PlainBinding_can_clone());
}

TEST(Bindings, DeriveEqualityFromCmp) {
    EXPECT_TRUE(CmpBinding_eq({1, 2}, {1, 3}));
    EXPECT_FALSE(CmpBinding_eq({1, 2}, {2, 2}));
}

TEST(Bindings, UseTheClassForHashedContainers) {
    const std::string a = "text", b = "text";
    EXPECT_TRUE(HashedBinding_eq(a.c_str(), b.c_str()));
    EXPECT_EQ(HashedBinding_hash(a.c_str()), HashedBinding_hash(b.c_str()));
    EXPECT_TRUE(HashedBinding_has_emplace());
}

TEST(Bindings, UseTheUsersOperations) {
    const Point point = {4, 5};
    EXPECT_EQ(OwnOpsBinding_toraw(&point), 4);
    EXPECT_EQ(OwnOpsBinding_hash(4), 40u);
    EXPECT_TRUE(OwnOpsBinding_has_emplace());
    EXPECT_FALSE(OwnOpsBinding_can_clone());
}

// Every parameter must be cleared, or it would leak into the next template
#if defined(i_type) || defined(i_key) || defined(i_val) || defined(i_opt) || \
    defined(i_cmp) || defined(i_hash) || defined(i_keyraw) ||                \
    defined(i_no_clone) || defined(i_allocator) || defined(i_implement) ||   \
    defined(ct_prefix) || defined(ct_is_map) || defined(ct_is_sorted) ||     \
    defined(ct_is_hashed) || defined(ct_has_eq) || defined(Self)
    #error "a template parameter leaked"
#endif

} // namespace ctmpl_testing
