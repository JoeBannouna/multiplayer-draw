// ------------- HOW TO ADD A TEST -------------
//
// 1. Copy test structure from a file like "history.c"
// 2. Add #include "test1.c" where test1 is your new test
// 3. In main() -> addFuncMapping("test1", test1);
//
// - - - - - - - - - - - - - - - - - - - - - - -

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/colors.h"
#include "history.c"
#include "startingpoints.c"

#define TESTS_CAPACITY_NUM 100

typedef bool (*TestFunction_t)(void);

struct TestFuncsMap {
  char** func_names;
  TestFunction_t* funcs;
  bool* funcs_successes;
  int len;
};

struct TestFuncsMap map;

void addFuncMapping(const char* name, TestFunction_t func) {
  map.func_names[map.len] = strdup(name);
  map.funcs[map.len] = func;
  map.len++;
}

int findFuncMappingIndex(const char* name) {
  int char_lim = (strlen(name) + 1);
  for (int i = 0; i < map.len; i++) {
    int result = strncmp(name, map.func_names[i], char_lim);
    int result_match = result == 0;

    if (result_match) { return i; }
  }
  return -1;
}

int main(int argc, char* argv[]) {
  printf("---------------------------\nRUNNING TESTS\n");

  map.func_names = malloc(TESTS_CAPACITY_NUM * sizeof(char*));
  map.funcs = malloc(TESTS_CAPACITY_NUM * sizeof(TestFunction_t));
  map.funcs_successes = malloc(TESTS_CAPACITY_NUM * sizeof(bool));
  memset(map.funcs_successes, false, TESTS_CAPACITY_NUM * sizeof(bool));
  map.len = 0;

  // 3. The "Loop" for registering the mappings
  // #name turns the token into a string literal ("history")
  // name passes the function pointer directly (history)

  addFuncMapping("history", history);
  addFuncMapping("startingpoints", startingpoints);
  // addFuncMapping("other_test_module", other_test_module);

  if (argc == 1) {
    // run all tests
    for (int i = 0; i < map.len; i++) {
      printf(ANSI_COLOR_YELLOW "\nTesting '%s' module\n" ANSI_COLOR_RESET, map.func_names[i]);
      map.funcs_successes[i] = map.funcs[i]();
    }
  } else {
    // run specific tests
    for (int i = 1; i < argc; i++) {
      int index = findFuncMappingIndex(argv[i]);
      if (index == -1)
        printf(ANSI_COLOR_RED "Could not find module '%s'\n" ANSI_COLOR_RESET, argv[i]);
      else {
        printf(ANSI_COLOR_YELLOW "\nTesting '%s' module\n" ANSI_COLOR_RESET, map.func_names[index]);
        map.funcs_successes[index] = map.funcs[index]();
      }
    }
  }

  for (int i = 0; i < map.len; i++) {
    char passed[] = "passed";
    char failed[] = "failed";
    char* status = (map.funcs_successes[i] ? passed : failed);

    printf("Module %d %s\n", i + 1, status);

    free(map.func_names[i]);
  }
  free(map.func_names);
  free(map.funcs_successes);
  free(map.funcs);

  return 0;
}

