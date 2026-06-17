// THIS IS A TEST FILE
// Several tests that depends on modules are ran here.
//
// A test will typically run a function/series of functions,
// then either:
// - Check the return value of such function(s).
// OR
// - Check a state affected by the given function(s).
//
// A Test file MUST BE
// - Isolated
// - Fast
// - Clear

#include <stdint.h>

#include "../core/colors.h"
#include "../core/playersmap.h"
#include "utils.c"

/* ---------------- UTILS --------------------- */

/* ---------------- TESTS --------------------- */

bool mainPlayersMapTest(void) {
  bool passed = true;

  USQMap map;

  USQM_init(&map);

  UncommittedStroke* test_ptr1 = (UncommittedStroke*)0x000000000001;
  USQM_set(&map, 1, test_ptr1);
  ASSERT(USQM_get(&map, 1) == test_ptr1);
  USQM_set(&map, 1, NULL);
  ASSERT(USQM_get(&map, 1) == NULL);
  SEPARATOR

  ASSERT(USQM_get(&map, 123) == NULL);
  UncommittedStroke* test_ptr2 = (UncommittedStroke*)0x000000000002;
  USQM_set(&map, 123, test_ptr2);
  ASSERT(USQM_get(&map, 123) == test_ptr2);
  SEPARATOR

  USQM_destroy(&map);

  return passed;
}

/* ---------------- MAIN ENTRY --------------------- */

bool startingpoints(void) {
  int tests_total = 0;
  int tests_passed = 0;

  ADD_TEST(mainPlayersMapTest);

  if (tests_passed != tests_total)
    printf(
        ANSI_COLOR_YELLOW "\n%d/%d tests passed\n\n" ANSI_COLOR_RESET, tests_passed, tests_total
    );
  else
    printf(ANSI_COLOR_GREEN "\n%d/%d tests passed\n\n" ANSI_COLOR_RESET, tests_passed, tests_total);

  return true;
}
