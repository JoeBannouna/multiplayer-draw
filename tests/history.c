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
#include <stdlib.h>

#include "../core/colors.h"
#include "../core/history_manager.c"
#include "../core/history_manager.h"
#include "../core/stroke_manager.c"
#include "../core/uncommitted_strokes_queue.c"

#define ASSERT(exp)                                                      \
  if ((exp) != true) {                                                   \
    passed = false;                                                      \
    printf(ANSI_COLOR_RED "Assert failed: " ANSI_COLOR_RESET #exp "\n"); \
  } else printf(ANSI_COLOR_GREEN "Assert passed: " ANSI_COLOR_RESET #exp "\n");

#define SEPARATOR printf("---------\n");

#define hm_sm history_manager.hm_state.sm_strokes
#define hm_usq history_manager.hm_state.usq_strokes

#define hm_ucs_entries history_manager.ucs_queue.active_strokes_list
#define hm_stroke_entries history_manager.stroke_manager.active_strokes_list

/* ---------------- UTILS --------------------- */

UncommittedStroke* createStroke(HistoryManager* hm, uint16_t player_index) {
  // Start drawing a stroke
  UncommittedStroke* ucs_ptr = HM_start_stroke(hm, player_index);
  // add some points
  StrokePoint* points = malloc(sizeof(StrokePoint));
  points[0] = (StrokePoint){.opacity = 1, .x = (int16_t)190, .y = (int16_t)192};
  HM_add_points(ucs_ptr, points, 1);
  free(points);

  return ucs_ptr;
}

/* ---------------- TESTS --------------------- */

bool addOrRemovePlayers(void) {
  bool passed = true;

  HistoryManager history_manager;
  HM_init(&history_manager);

  // -------- ADD SOME INDICES
  HM_add_player_index(&history_manager, 1);
  HM_add_player_index(&history_manager, 4);
  HM_add_player_index(&history_manager, 9);

  uint16_t player_indexes[3];

  PlayerIndexNode* curr = history_manager.players_list;
  int player_len = 0;
  while (curr != NULL) {
    player_indexes[player_len] = curr->player_index;
    player_len++;

    curr = curr->next;
  }

  ASSERT(player_len == 3);

  ASSERT(player_indexes[0] == 1);
  ASSERT(player_indexes[1] == 4);
  ASSERT(player_indexes[2] == 9);

  // -------- REMOVE AN INDEX -------------
  HM_remove_player_index(&history_manager, 4);

  curr = history_manager.players_list;
  player_len = 0;
  while (curr != NULL) {
    player_indexes[player_len] = curr->player_index;
    player_len++;

    curr = curr->next;
  }

  ASSERT(player_len == 2);

  ASSERT(player_indexes[0] == 1);
  ASSERT(player_indexes[1] == 9);

  // -------- REMOVE AN INDEX THAT DOESNT EXIST
  HM_remove_player_index(&history_manager, 4);

  curr = history_manager.players_list;
  player_len = 0;
  while (curr != NULL) {
    player_indexes[player_len] = curr->player_index;
    player_len++;

    curr = curr->next;
  }

  ASSERT(player_len == 2);

  ASSERT(player_indexes[0] == 1);
  ASSERT(player_indexes[1] == 9);

  HM_destroy(&history_manager);

  return passed;
}

bool createUnfinishedStroke(void) {
  bool passed = true;

  uint16_t player_index = 2;
  HistoryManager history_manager;

  HM_init(&history_manager);

  UncommittedStroke* stroke1 = createStroke(&history_manager, player_index);
  ASSERT(stroke1 != NULL);
  SEPARATOR

  HM_getAllState(&history_manager);
  // strokes testing
  ASSERT(hm_sm.len == 0);
  ASSERT(hm_usq.len == 1);
  ASSERT(hm_usq.all[0].ucs == stroke1);
  ASSERT(hm_usq.all[0].identifier == 0);
  ASSERT(hm_usq.all[0].active == true);
  ASSERT(hm_usq.all[0].player_index == 2);
  SEPARATOR

  // entries testing
  ASSERT(hm_stroke_entries.count == 0);
  ASSERT(hm_ucs_entries.count == 1);
  SEPARATOR

  ASSERT(hm_ucs_entries.items[0].unique_player_index == player_index);
  ASSERT(hm_ucs_entries.items[0].data.uncommitted_stroke_ptr == stroke1);
  SEPARATOR

  // check if the ucs has the correct properties
  ASSERT(stroke1->finished == false);
  ASSERT(stroke1->unique_player_index == player_index);
  ASSERT(stroke1->next == NULL);
  ASSERT(stroke1->prev == NULL);
  SEPARATOR

  ASSERT(stroke1->stroke.next_stroke_index == UINT16_MAX);
  ASSERT(stroke1->stroke.previous_stroke_index == UINT16_MAX);
  ASSERT(stroke1->stroke.points_len == 1);
  ASSERT(stroke1->stroke.undo == false);
  SEPARATOR

//  HM_print_state(&history_manager, HM_ALL_STATE);

//  HM_print_refs(&history_manager.ucs_queue, &history_manager.stroke_manager, player_index);

  HM_destroy(&history_manager);

  return passed;
}

bool createFinishedStrokeForSinglePlayer(void) {
  bool passed = true;

  uint16_t player_index = 2;
  HistoryManager history_manager;

  HM_init(&history_manager);

  UncommittedStroke* stroke1 = createStroke(&history_manager, player_index);
  HM_end_stroke(&history_manager, &stroke1);

  ASSERT(stroke1 == NULL);
  SEPARATOR

  HM_getAllState(&history_manager);

  // strokes testing
  ASSERT(hm_sm.len == 1);
  ASSERT(hm_usq.len == 0);
  ASSERT(hm_sm.all[0].identifier == 0);
  ASSERT(hm_sm.all[0].active == true);
  ASSERT(hm_sm.all[0].player_index == 2);
  SEPARATOR

  // entries testing
  ASSERT(hm_stroke_entries.count == 1);
  ASSERT(hm_ucs_entries.count == 0);
  SEPARATOR

  ASSERT(hm_stroke_entries.items[0].unique_player_index == player_index);
  ASSERT(hm_stroke_entries.items[0].data.stroke_index == 0);
  ASSERT(hm_stroke_entries.items[0].data.uncommitted_stroke_link == NULL);
  SEPARATOR

  // check the properties of the stroke
  ASSERT(hm_sm.all[0].stroke.next_stroke_index == UINT16_MAX);
  ASSERT(hm_sm.all[0].stroke.previous_stroke_index == UINT16_MAX);
  ASSERT(hm_sm.all[0].stroke.points_len == 1);
  ASSERT(hm_sm.all[0].stroke.undo == false);
  SEPARATOR


//  HM_print_state(&history_manager, HM_ALL_STATE);
//
//  HM_print_refs(&history_manager.ucs_queue, &history_manager.stroke_manager, player_index);

  HM_destroy(&history_manager);

  return passed;
}

bool createFinishedThenUnfinishedStrokesForSinglePlayer(void) {
  bool passed = true;

  uint16_t player_index = 2;
  HistoryManager history_manager;

  HM_init(&history_manager);

  UncommittedStroke* stroke1 = createStroke(&history_manager, player_index);
  ASSERT(stroke1 != NULL);
  HM_end_stroke(&history_manager, &stroke1);
  ASSERT(stroke1 == NULL);

  UncommittedStroke* stroke2 = createStroke(&history_manager, player_index);
  ASSERT(stroke2 != NULL);
  SEPARATOR

  HM_getAllState(&history_manager);
  // strokes testing
  ASSERT(hm_sm.len == 1);
  ASSERT(hm_usq.len == 1);

//  ASSERT(hm_usq.all[0].ucs == stroke1);
  ASSERT(hm_usq.all[0].ucs == stroke2);

  ASSERT(hm_usq.all[0].identifier == 0);
  ASSERT(hm_usq.all[0].active == true);

//  ASSERT(hm_usq.all[1].identifier == 1);
//  ASSERT(hm_usq.all[1].active == true);

  ASSERT(hm_usq.all[0].player_index == UINT16_MAX);
//  ASSERT(hm_usq.all[1].player_index == 2);
  SEPARATOR

  // entries testing
  ASSERT(hm_stroke_entries.count == 0);
  ASSERT(hm_ucs_entries.count == 1);
  SEPARATOR

  ASSERT(hm_ucs_entries.items[0].unique_player_index == player_index);
  ASSERT(hm_ucs_entries.items[0].data.uncommitted_stroke_ptr == stroke2);
  SEPARATOR

  // check the properties of the stroke
//  ASSERT(hm_sm.all[0].stroke.next_stroke_index == UINT16_MAX);
//  ASSERT(hm_sm.all[0].stroke.previous_stroke_index == UINT16_MAX);
//  ASSERT(hm_sm.all[0].stroke.points_len == 1);
//  ASSERT(hm_sm.all[0].stroke.undo == false);
//  SEPARATOR

//  ASSERT(stroke1->finished == false);
//  ASSERT(stroke1->unique_player_index == player_index);
//  ASSERT(stroke1->next == stroke2);
//  ASSERT(stroke1->prev == NULL);
//  SEPARATOR

  ASSERT(stroke2->finished == false);
  ASSERT(stroke2->unique_player_index == player_index);
  ASSERT(stroke2->next == NULL);
  ASSERT(stroke2->prev == stroke1);
  SEPARATOR

  ASSERT(hm_ucs_entries.count == 1);

//  HM_print_state(&history_manager, HM_ALL_STATE);
//
//  HM_print_refs(&history_manager.ucs_queue, &history_manager.stroke_manager, player_index);

  HM_destroy(&history_manager);

  return passed;
}

bool createTwoFinishedStrokesForSinglePlayer(void) {
  bool passed = true;

  uint16_t player_index = 2;
  HistoryManager history_manager;

  HM_init(&history_manager);

  UncommittedStroke* stroke1 = createStroke(&history_manager, player_index);
  HM_end_stroke(&history_manager, &stroke1);

  ASSERT(stroke1 != NULL);

  UncommittedStroke* stroke2 = createStroke(&history_manager, player_index);
  HM_end_stroke(&history_manager, &stroke2);
  ASSERT(stroke2 != NULL);

  HM_getAllState(&history_manager);
  HM_print_state(&history_manager, HM_ALL_STATE);

  HM_print_refs(&history_manager.ucs_queue, &history_manager.stroke_manager, player_index);

  HM_destroy(&history_manager);

  return passed;
}

bool undoWithEmptyHistory(void) {
  uint16_t player_index = 2;
  HistoryManager history_manager;

  HM_init(&history_manager);

  // assume game loop started
  // commit some strokes to strokes

  UncommittedStroke* stroke1 = createStroke(&history_manager, player_index);
  HM_end_stroke(&history_manager, &stroke1);

  createStroke(&history_manager, player_index);

  // print the state
  HM_print_refs(&history_manager.ucs_queue, &history_manager.stroke_manager, player_index);

  HM_destroy(&history_manager);

  return true;
}

/* ---------------- MAIN ENTRY --------------------- */

#define ADD_TEST(Test)                                                                    \
  tests_total++;                                                                          \
  printf(ANSI_COLOR_CYAN "Running Test %d: " #Test "()\n" ANSI_COLOR_RESET, tests_total); \
  if (Test()) {                                                                           \
    printf(ANSI_COLOR_GREEN "Test %d passed\n" ANSI_COLOR_RESET, tests_total);            \
    tests_passed++;                                                                       \
  } else printf(ANSI_COLOR_RED "Test %d failed\n" ANSI_COLOR_RESET, tests_total);

bool history(void) {
  int tests_total = 0;
  int tests_passed = 0;

  ADD_TEST(addOrRemovePlayers);

  ADD_TEST(createUnfinishedStroke);
  ADD_TEST(createFinishedStrokeForSinglePlayer);
  ADD_TEST(createFinishedThenUnfinishedStrokesForSinglePlayer);
  ADD_TEST(createTwoFinishedStrokesForSinglePlayer);

  // ADD_TEST(undoWithEmptyHistory);

  if (tests_passed != tests_total)
    printf(
        ANSI_COLOR_YELLOW "\n%d/%d tests passed\n\n" ANSI_COLOR_RESET, tests_passed, tests_total
    );
  else
    printf(ANSI_COLOR_GREEN "\n%d/%d tests passed\n\n" ANSI_COLOR_RESET, tests_passed, tests_total);

  return true;
}
