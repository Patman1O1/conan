// A list whose functions are only declared here, and defined once in
// shared_list.c
#ifndef CTMPL_TESTS_SHARED_LIST_H
#define CTMPL_TESTS_SHARED_LIST_H

#include <ctmpl/common.h>

#ifdef __cplusplus
extern "C" {
#endif

#define i_type SharedList, int
#define i_header
#include "containers/slist.h"

// Builds containers in C. Returns 0, or the line of the check that failed.
int run_c_checks(void);

#ifdef __cplusplus
}
#endif

#endif // CTMPL_TESTS_SHARED_LIST_H
