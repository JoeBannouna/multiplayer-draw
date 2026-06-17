#define ASSERT(exp)                                                      \
  if ((exp) != true) {                                                   \
    passed = false;                                                      \
    printf(ANSI_COLOR_RED "Assert failed: " ANSI_COLOR_RESET #exp "\n"); \
  } else printf(ANSI_COLOR_GREEN "Assert passed: " ANSI_COLOR_RESET #exp "\n");

#define SEPARATOR printf("---------\n");
#define TITLE(title) printf("\n#----- " title " -----#\n");

#define ADD_TEST(Test)                                                                             \
  tests_total++;                                                                                   \
  printf(ANSI_COLOR_CYAN "Running Test %d: " #Test "()\n" ANSI_COLOR_RESET, tests_total);          \
  if (Test()) {                                                                                    \
    printf(ANSI_COLOR_GREEN "#-----------------------------#");                                    \
    printf(ANSI_COLOR_GREEN "\n| * Test %d passed             |\n" ANSI_COLOR_RESET, tests_total); \
    printf(ANSI_COLOR_GREEN "#-----------------------------#\n" ANSI_COLOR_RESET);                 \
    tests_passed++;                                                                                \
  } else {                                                                                         \
    printf(ANSI_COLOR_RED "#-----------------------------#");                                      \
    printf(ANSI_COLOR_RED "\n| * Test %d failed             |\n" ANSI_COLOR_RESET, tests_total);   \
    printf(ANSI_COLOR_RED "#-----------------------------#\n" ANSI_COLOR_RESET);                   \
  }

