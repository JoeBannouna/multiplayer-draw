#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include <stdint.h>

#include "types.h"

// ------------ HELPER STRUCTS ------------
// Theses structs are there to define the array
// storing all the committed and uncommitted
// strokes when HM_getAllState() is called so
// that testing functions can access them and
// verify the internal state of all strokes
typedef struct {
  Stroke stroke;
  uint16_t player_index;
  bool active;
  uint32_t identifier;
} SMStroke;

typedef struct {
  SMStroke* all;
  uint32_t len;
} SMStrokes;

typedef struct {
  UncommittedStroke* ucs;
  uint16_t player_index;
  bool active;
  uint32_t identifier;
} USQStroke;

typedef struct {
  USQStroke* all;
  uint32_t len;
} USQStrokes;

typedef struct {
  SMStrokes sm_strokes;
  USQStrokes usq_strokes;
  uint32_t capacity;
} HMState;
// ------------ END OF HELPER STRUCTS ------------

typedef struct {
  StrokeManager stroke_manager;
  UncommittedStrokesQueue ucs_queue;
  HMState hm_state;
} HistoryManager;

void HM_init(HistoryManager* hm);
void HM_destroy(HistoryManager* hm);

void HM_undo(HistoryManager* hm, uint16_t player_index);
void HM_redo(HistoryManager* hm, uint16_t player_index);

UncommittedStroke* HM_start_stroke(HistoryManager* hm, uint16_t player_index);
void HM_add_points(UncommittedStroke* ucs_ptr, StrokePoint* points, int points_num);
void HM_end_stroke(HistoryManager* hm, UncommittedStroke** ucs_ptr);

void HM_restore_state(
    HistoryManager* hm, Stroke* strokes, uint32_t strokes_len, StrokePoint* points,
    uint32_t points_len, SEntry* s_entries, uint32_t s_entries_len,
    uint16_t* starting_refs_players, int32_t* starting_refs_stroke_indexes,
    uint32_t starting_refs_size
);

void HM_getAllState(HistoryManager* hm);
void HM_print_state(HistoryManager* hm, int mask_flag);
void HM_print_refs(UncommittedStrokesQueue* q, StrokeManager* manager, int16_t unique_player_index);

#endif
