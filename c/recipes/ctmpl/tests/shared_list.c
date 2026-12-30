// i_implement makes this the file that defines SharedList's functions
#define i_implement
#include "shared_list.h"

#include "text.h"

#define i_type Words
#define i_keypro Text
#define i_use_eq
#include "containers/slist.h"

#define i_type Counts
#define i_keypro Text
#define i_val int
#include "containers/flat_map.h"

#define CHECK(condition) \
    if (!(condition))    \
    return __LINE__

int run_c_checks(void) {
    Words words = ct_make(Words, {"one", "two", "three"});
    CHECK(strcmp(words.head->value.str, "three") == 0);
    CHECK(Words_find(&words, "one") != NULL);
    CHECK(Words_find(&words, "four") == NULL);
    Words copy = Words_clone(&words);
    CHECK(text_alive == 6);
    ct_drop(Words, &words, &copy);
    CHECK(text_alive == 0);

    Counts counts = {0};
    Counts_emplace(&counts, "b", 2);
    Counts_emplace(&counts, "a", 1);
    Counts_emplace(&counts, "b", 3);
    CHECK(counts.size == 2);
    CHECK(strcmp(counts.data[0].first.str, "a") == 0);
    CHECK(Counts_get(&counts, "b")->second == 3);
    ct_drop(Counts, &counts);
    CHECK(text_alive == 0);
    return 0;
}
