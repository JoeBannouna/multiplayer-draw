#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include <stdint.h>

#include "types.h"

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

void HM_getAllState(HistoryManager* hm);
void HM_print_state(HistoryManager* hm, int mask_flag);
void HM_print_refs(UncommittedStrokesQueue* q, StrokeManager* manager, int16_t unique_player_index);

#endif
