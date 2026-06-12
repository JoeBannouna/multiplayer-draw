#include "history_manager.h"

#include <stdint.h>
#include <stdio.h>

#include "stroke_manager.h"
#include "types.h"
#include "uncommitted_strokes_queue.h"

void HM_init(HistoryManager* hm) {
  SM_initalize(&hm->stroke_manager, 128);
  USQ_initalize(&hm->ucs_queue, 32);

  hm->players_list = NULL;

  hm->hm_state.sm_strokes.all = NULL;
  //  hm->hm_state.sm_strokes.active_path_strokes = NULL;
  hm->hm_state.usq_strokes.all = NULL;
  //  hm->hm_state.usq_strokes.active_path_strokes = NULL;
}
void HM_destroy(HistoryManager* hm) {
  SM_destroy(&hm->stroke_manager);
  USQ_destroy(&hm->ucs_queue);
  HM_state_destroy(&hm->hm_state);

  PlayerIndexNode* curr = hm->players_list;

  while (curr != NULL) {
    PlayerIndexNode* temp = curr;
    curr = curr->next;
    free(temp);
  }
}

void HM_add_player_index(HistoryManager* hm, uint16_t player_index) {
  PlayerIndexNode* temp = malloc(sizeof(PlayerIndexNode));
  PlayerIndexNode* curr = temp;
  curr->next = hm->players_list;

  while (curr != NULL) {
    if (curr->next == NULL) break;
    else curr = curr->next;
  }

  curr->next = malloc(sizeof(PlayerIndexNode));
  if (curr == temp) hm->players_list = curr->next;
  curr->next->next = NULL;
  curr->next->player_index = player_index;

  free(temp);
}
void HM_remove_player_index(HistoryManager* hm, uint16_t player_index) {
  PlayerIndexNode* temp = malloc(sizeof(PlayerIndexNode));
  PlayerIndexNode* curr = temp;
  curr->next = hm->players_list;

  bool found = false;

  while (curr->next != NULL) {
    if (curr->next->player_index == player_index) {
      found = true;
      break;
    }
    curr = curr->next;
  }

  if (found) {
    PlayerIndexNode* to_be_deleted = curr->next;
    if (curr->next->next != NULL) {
      curr->next = curr->next->next;
    } else {
      curr->next = NULL;
    }
    free(to_be_deleted);
  }

  free(temp);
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
      player_index, &hm->stroke_manager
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

void HM_state_destroy(HMState* state) {
  free(state->sm_strokes.all);
  //  free(state->sm_strokes.active_path_strokes);

  free(state->usq_strokes.all);
  //  free(state->usq_strokes.active_path_strokes);
}

int HM_find_index(UncommittedStrokesQueue* q, UncommittedStroke* target) {
  for (int i = 0; i < q->len; i++) {
    UncommittedStroke* curr = q->array[(q->begin + i) % q->capacity];
    if (target == curr) return i;
  }
  return -1;
}

void HM_getAllState(HistoryManager* hm) {
  // PlayerIndexNode* curr = hm->players_list;
  // int player_len = 0;
  // while (curr != NULL) {
  //   // stuff???
  //   player_len++;

  //   curr = curr->next;
  // }
  //
  //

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
    for (int j = 0; j < hm->stroke_manager.active_strokes_list.count; j++) {
      if (entries[j].data.stroke_index == i) {
        active = true;
        player_index = entries[j].unique_player_index;
      }
    }

    // SEntry* entry = SList_find_entry(&hm->stroke_manager.active_strokes_list);
    // bool active = entry != NULL && i == entry->data.stroke_index;

    hm->hm_state.sm_strokes.all[i] =
        (SMStroke){.stroke = curr, .active = active, .player_index = player_index, .identifier = i};

    // if (curr.previous_stroke_index == UINT16_MAX) printf("NULL <- ");
    // else printf("%d <- ", curr.previous_stroke_index);

    // printf("%d", i);

    // if (curr.next_stroke_index == UINT16_MAX) printf(" -> NULL");
    // else printf(" -> %d", curr.next_stroke_index);

    //    printf("\n");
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
    for (int j = 0; j < hm->ucs_queue.active_strokes_list.count; j++) {
      if (entries[j].data.uncommitted_stroke_ptr == curr) {
        active = true;
        player_index = entries[j].unique_player_index;
      }
    }

    //    UCSEntry* entry = UCSList_find_entry(&q->active_strokes_list, player_index);
    //    bool active = entry != NULL && curr == entry->data.uncommitted_stroke_ptr;

    hm->hm_state.usq_strokes.all[i] =
        (USQStroke){.ucs = curr, .active = active, .player_index = player_index, .identifier = i};

    //   if (active) printf(GREEN);

    //   // for printing the player index
    //   // printf("[%d] ", unique_player_index);

    //   if (curr->prev == NULL) printf("NULL <- ");
    //   else printf("%d <- ", HM_find_index(q, curr->prev));

    //   printf("%d", i);

    //   if (curr->next == NULL) printf(" -> NULL");
    //   else printf(" -> %d", HM_find_index(q, curr->next));

    //   if (active) printf(RESET);

    //   printf("\n");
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
    for (int i = 0; i < hm->stroke_manager.active_strokes_list.count; i++) {
      SEntry entry = hm->stroke_manager.active_strokes_list.items[i];
      printf(
          "{ stoke_index: %d, ucs_link: %s, player_index: %u }\n", entry.data.stroke_index,
          entry.data.uncommitted_stroke_link == NULL ? "NULL" : "somewhere",
          entry.unique_player_index
      );
    }
  }

  // printing USQ entries
  if (mask_flag == HM_USQ_ENTRIES_ONLY || mask_flag == HM_USQ_STATE || mask_flag == HM_ALL_STATE) {
    printf("\n* USQ Entries:\n");
    for (int i = 0; i < hm->ucs_queue.active_strokes_list.count; i++) {
      UCSEntry entry = hm->ucs_queue.active_strokes_list.items[i];
      printf(
          "{ ucs_ptr: %p, player_index: %u }\n", entry.data.uncommitted_stroke_ptr,
          entry.unique_player_index
      );
    }
  }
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
    bool active = entry != NULL && i == entry->data.stroke_index;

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
    bool active = entry != NULL && curr == entry->data.uncommitted_stroke_ptr;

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
