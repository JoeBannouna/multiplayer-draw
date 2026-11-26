#include "history_manager.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "stroke_manager.h"
#include "types.h"
#include "uncommitted_strokes_queue.h"

void HM_init(HistoryManager* hm) {
  SM_initalize(&hm->stroke_manager, 128);
  USQ_initalize(&hm->ucs_queue, 32);

  hm->hm_state.sm_strokes.all = NULL;
  hm->hm_state.usq_strokes.all = NULL;
}
void HM_destroy(HistoryManager* hm) {
  SM_destroy(&hm->stroke_manager);
  USQ_destroy(&hm->ucs_queue);

  // destroy the state holding all strokes from HM_getAllState()
  if (hm->hm_state.sm_strokes.all != NULL) free(hm->hm_state.sm_strokes.all);
  if (hm->hm_state.usq_strokes.all != NULL) free(hm->hm_state.usq_strokes.all);
}

void HM_undo(HistoryManager* hm, uint16_t player_index) {
  USQ_undo_stroke(&hm->ucs_queue, &hm->stroke_manager, player_index);
}
void HM_redo(HistoryManager* hm, uint16_t player_index) {
  SM_redo_stroke(&hm->stroke_manager, &hm->ucs_queue, player_index);
}

UncommittedStroke* HM_start_stroke(HistoryManager* hm, uint16_t player_index) {
  return USQ_enqueue(
      &hm->ucs_queue,
      (Stroke){
          .color_r = 255,
          .color_g = 255,
          .color_b = 255,
          .points_len = 0,
          .shape = 0,
          .undo = false,
          .next_stroke_index = UINT16_MAX,
          .previous_stroke_index = UINT16_MAX,
      },
      player_index
  );
}
void HM_add_points(UncommittedStroke* ucs_ptr, StrokePoint* points, int points_num) {
  for (int i = 0; i < points_num; i++) { USQ_add_point(ucs_ptr, points[i]); }
}
void HM_end_stroke(HistoryManager* hm, UncommittedStroke** ucs_ptr) {
  (*ucs_ptr)->finished = true;
  int drained_strokes = USQ_drain(&hm->ucs_queue, &hm->stroke_manager);
  if (drained_strokes > 0) *ucs_ptr = NULL;
}

int HM_find_index(UncommittedStrokesQueue* q, UncommittedStroke* target) {
  for (int i = 0; i < q->len; i++) {
    UncommittedStroke* curr = q->array[(q->begin + i) % q->capacity];
    if (target == curr) return i;
  }
  return -1;
}

void HM_restore_state(
    HistoryManager* hm, Stroke* strokes, uint32_t strokes_len, StrokePoint* points,
    uint32_t points_len, SEntry* s_entries, uint32_t s_entries_len,
    uint16_t* starting_refs_players, int32_t* starting_refs_stroke_indexes,
    uint32_t starting_refs_size
) {
  SM_restore(
      &hm->stroke_manager, strokes, strokes_len, points, points_len, s_entries,
      s_entries_len, starting_refs_players, starting_refs_stroke_indexes, starting_refs_size
  );
}

void HM_getAllState(HistoryManager* hm) {
  if (hm->hm_state.sm_strokes.all != NULL) free(hm->hm_state.sm_strokes.all);
  hm->hm_state.sm_strokes.all = malloc(sizeof(SMStroke) * hm->stroke_manager.strokes_len);
  hm->hm_state.sm_strokes.len = hm->stroke_manager.strokes_len;

  // All SM Strokes
  for (uint32_t i = 0; i < hm->stroke_manager.strokes_len; i++) {
    Stroke curr = hm->stroke_manager.strokes[i];
    uint16_t player_index = UINT16_MAX;

    // loop over all active entries to see if they happen to have a stroke with an index that
    // matches the index of the current stroke 'curr'
    bool active = false;
    SEntry* entries = hm->stroke_manager.active_strokes_list.items;
    for (uint32_t j = 0; j < hm->stroke_manager.active_strokes_list.count; j++) {
      if (entries[j].data == i) {
        active = true;
        player_index = entries[j].unique_player_index;
      }
    }

    hm->hm_state.sm_strokes.all[i] =
        (SMStroke){.stroke = curr, .active = active, .player_index = player_index, .identifier = i};
  }

  // All USQ strokes
  UncommittedStrokesQueue* q = &hm->ucs_queue;
  if (hm->hm_state.usq_strokes.all != NULL) free(hm->hm_state.usq_strokes.all);
  hm->hm_state.usq_strokes.all = malloc(sizeof(USQStroke) * hm->ucs_queue.len);
  hm->hm_state.usq_strokes.len = hm->ucs_queue.len;
  for (int i = 0; i < q->len; i++) {
    UncommittedStroke* curr = q->array[(q->begin + i) % q->capacity];
    uint16_t player_index = UINT16_MAX;

    // loop over all active entries to see if they happen to have a UCS with an address that
    // matches the address of the current UCS 'curr'
    bool active = false;
    UCSEntry* entries = hm->ucs_queue.active_strokes_list.items;
    for (uint32_t j = 0; j < hm->ucs_queue.active_strokes_list.count; j++) {
      if (entries[j].data == curr) {
        active = true;
        player_index = entries[j].unique_player_index;
      }
    }

    hm->hm_state.usq_strokes.all[i] =
        (USQStroke){.ucs = curr, .active = active, .player_index = player_index, .identifier = i};
  }

  // All SM Entries
  // probably not needed,
  // just loop over hm->stroke_manager.active_strokes_list.items;

  // All USQ Entries
  // probably not needed,
  // just loop over hm->usq_queue.active_strokes_list.items;
}

#define HM_ALL_STATE 0
#define HM_SM_STATE 1
#define HM_USQ_STATE 2
#define HM_SM_ALL_STROKES_ONLY 3
#define HM_SM_ACTIVE_PATH_STROKES_ONLY 4
#define HM_SM_ENTRIES_ONLY 5
#define HM_USQ_ALL_STROKES_ONLY 6
#define HM_USQ_ACTIVE_PATH_STROKES_ONLY 7
#define HM_USQ_ENTRIES_ONLY 8

void HM_print_state(HistoryManager* hm, int mask_flag) {
  // printing SM all strokes
  if (mask_flag == HM_SM_ALL_STROKES_ONLY || mask_flag == HM_SM_STATE ||
      mask_flag == HM_ALL_STATE) {
    printf("\n* SM All Strokes:\n");
    for (uint32_t i = 0; i < hm->hm_state.sm_strokes.len; i++) {
      SMStroke curr = hm->hm_state.sm_strokes.all[i];
      printf(
          "{ stroke_index: %d, active: %s, player_index: %u }\n", curr.identifier,
          curr.active ? "true" : "false", curr.player_index
      );
    }
  }

  // printing USQ all strokes
  if (mask_flag == HM_USQ_ALL_STROKES_ONLY || mask_flag == HM_USQ_STATE ||
      mask_flag == HM_ALL_STATE) {
    printf("\n* USQ All Strokes:\n");
    for (uint32_t i = 0; i < hm->hm_state.usq_strokes.len; i++) {
      USQStroke curr = hm->hm_state.usq_strokes.all[i];
      printf(
          "{ identifier: %d, ucs_pts: %p, active: %s, player_index: %u }\n", curr.identifier,
          curr.ucs, curr.active ? "true" : "false", curr.player_index
      );
    }
  }

  // printing SM entries
  if (mask_flag == HM_SM_ENTRIES_ONLY || mask_flag == HM_SM_STATE || mask_flag == HM_ALL_STATE) {
    printf("\n* SM Entries:\n");
    for (uint32_t i = 0; i < hm->stroke_manager.active_strokes_list.count; i++) {
      SEntry entry = hm->stroke_manager.active_strokes_list.items[i];
      printf("{ stoke_index: %d, player_index: %u }\n", entry.data, entry.unique_player_index);
    }
  }

  // printing USQ entries
  if (mask_flag == HM_USQ_ENTRIES_ONLY || mask_flag == HM_USQ_STATE || mask_flag == HM_ALL_STATE) {
    printf("\n* USQ Entries:\n");
    for (uint32_t i = 0; i < hm->ucs_queue.active_strokes_list.count; i++) {
      UCSEntry entry = hm->ucs_queue.active_strokes_list.items[i];
      printf("{ ucs_ptr: %p, player_index: %u }\n", entry.data, entry.unique_player_index);
    }
  }

  printf("\n");
}

#define RED "\x1b[31m"
#define GREEN "\x1b[32m"
#define RESET "\x1b[0m"

void HM_print_refs(
    UncommittedStrokesQueue* q, StrokeManager* manager, int16_t unique_player_index
) {
  printf("SM\n");
  for (uint32_t i = 0; i < manager->strokes_len; i++) {
    Stroke curr = manager->strokes[i];

    SEntry* entry = SList_find_entry(&manager->active_strokes_list, unique_player_index);
    bool active = entry != NULL && i == entry->data;

    if (active) printf(GREEN);

    // for printing the player index
    // printf("[%d] ", unique_player_index);

    if (curr.previous_stroke_index == UINT16_MAX) printf("NULL <- ");
    else printf("%d <- ", curr.previous_stroke_index);

    printf("%d", i);

    if (curr.next_stroke_index == UINT16_MAX) printf(" -> NULL");
    else printf(" -> %d", curr.next_stroke_index);

    if (active) printf(RESET);

    printf("\n");
  }

  printf("USQ\n");
  for (int i = 0; i < q->len; i++) {
    UncommittedStroke* curr = q->array[(q->begin + i) % q->capacity];

    UCSEntry* entry = UCSList_find_entry(&q->active_strokes_list, unique_player_index);
    bool active = entry != NULL && curr == entry->data;

    if (active) printf(GREEN);

    // for printing the player index
    // printf("[%d] ", unique_player_index);

    if (curr->prev == NULL) printf("NULL <- ");
    else printf("%d <- ", HM_find_index(q, curr->prev));

    printf("%d", i);

    if (curr->next == NULL) printf(" -> NULL");
    else printf(" -> %d", HM_find_index(q, curr->next));

    if (active) printf(RESET);

    printf("\n");
  }
}
