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
  //  SMStroke* active_path_strokes;
  uint32_t len;
  //  uint32_t active_path_strokes_len;
} SMStrokes;

typedef struct {
  UncommittedStroke* ucs;
  uint16_t player_index;
  bool active;
  uint32_t identifier;
} USQStroke;

typedef struct {
  USQStroke* all;
  //  USQStroke* active_path_strokes;
  uint32_t len;
  //  uint32_t active_path_strokes_len;
} USQStrokes;

typedef struct {
  SMStrokes sm_strokes;
  USQStrokes usq_strokes;
  uint32_t capacity;
} HMState;

struct PlayerIndexNode {
  uint16_t player_index;
  struct PlayerIndexNode* next;
};

typedef struct PlayerIndexNode PlayerIndexNode;

typedef struct {
  StrokeManager stroke_manager;
  UncommittedStrokesQueue ucs_queue;
  HMState hm_state;
  PlayerIndexNode* players_list;
} HistoryManager;

void HM_init(HistoryManager* hm);
void HM_destroy(HistoryManager* hm);

void HM_add_player_index(HistoryManager* hm, uint16_t player_index);
void HM_remove_player_index(HistoryManager* hm, uint16_t player_index);

void HM_undo(HistoryManager* hm, uint16_t player_index);
void HM_redo(HistoryManager* hm, uint16_t player_index);

UncommittedStroke* HM_start_stroke(HistoryManager* hm, uint16_t player_index);
void HM_add_points(UncommittedStroke* ucs_ptr, StrokePoint* points, int points_num);
void HM_end_stroke(HistoryManager* hm, UncommittedStroke** ucs_ptr);

void HM_state_destroy(HMState* state);

#endif
