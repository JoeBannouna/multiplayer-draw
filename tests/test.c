#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/colors.h"

// 2. The "Stringification" helper macros
#define STRINGIFY_INTERNAL(x) #x
#define STRINGIFY(x) STRINGIFY_INTERNAL(x)

// 3. Define X to glue the name to '.c' and stringify it
#define X(name) STRINGIFY(name.c)

// 4. Include the list
#include MODULES_LIST

// 5. Clean up
#undef X

typedef bool (*TestFunction_t)(void);

struct TestFuncsMap {
  char** func_names;
  TestFunction_t* funcs;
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

  map.func_names = malloc(100 * sizeof(char*));
  map.funcs = malloc(100 * sizeof(TestFunction_t));
  map.len = 0;

// 3. The "Loop" for registering the mappings
// #name turns the token into a string literal ("history")
// name passes the function pointer directly (history)
#define X(name) addFuncMapping(#name, name);
  MODULES_LIST
#undef X
  // addFuncMapping("history", history);
  // addFuncMapping("other_test_module", other_test_module);

  if (argc == 1) {
    // run all tests
    for (int i = 0; i < map.len; i++) {
      printf(ANSI_COLOR_YELLOW "\nTesting '%s' module\n" ANSI_COLOR_RESET, map.func_names[i]);
      map.funcs[i]();
    }
  } else {
    // run specific tests
    for (int i = 1; i < argc; i++) {
      int index = findFuncMappingIndex(argv[i]);
      if (index == -1)
        printf(ANSI_COLOR_RED "Could not find module '%s'\n" ANSI_COLOR_RESET, argv[i]);
      else {
        printf(ANSI_COLOR_YELLOW "\nTesting '%s' module\n" ANSI_COLOR_RESET, map.func_names[index]);
        map.funcs[index]();
      }
    }
  }

  for (int i = 0; i < map.len; i++) { free(map.func_names[i]); }
  free(map.func_names);
  free(map.funcs);

  return 0;
}

