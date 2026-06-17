#ifndef STROKE_MANAGER_H
#define STROKE_MANAGER_H

#include <pthread.h>
#include <stdint.h>

#include "types.h"

void SM_initalize(StrokeManager* manager, uint32_t initial_points_capacity);
void SM_destroy(StrokeManager* manager);
bool SM_is_empty(StrokeManager* manager);
// returns the index of the newly added stroke
int32_t SM_add_uncommitted_stroke(StrokeManager* manager, UncommittedStroke* uncommitted_stroke_ptr);
void SM_undo_stroke(StrokeManager* manager, uint16_t player_index);
void SM_redo_stroke(StrokeManager* manager, UncommittedStrokesQueue* usq, uint16_t player_index);
void SM_point_active_stroke_to(StrokeManager* manager, UncommittedStroke* new_uncommitted_stroke_ptr, int16_t unique_player_index);
void SM_recieve_stroke(StrokeManager* manager, uint16_t player_index, UncommittedStroke* ucs);


// add_player_to_last_stroke_buffer();
// remove_player_from_shared_stroke_buffer();

#endif
