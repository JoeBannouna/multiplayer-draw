#ifndef STROKE_MANAGER_H
#define STROKE_MANAGER_H

#include <pthread.h>
#include <stdint.h>

#include "types.h"

void SM_initalize(StrokeManager* manager, uint32_t initial_points_capacity);
void SM_destroy(StrokeManager* manager);

void SM_undo_stroke(StrokeManager* manager, uint16_t player_index);
void SM_redo_stroke(StrokeManager* manager, UncommittedStrokesQueue* usq, uint16_t player_index);

void SM_recieve_stroke(StrokeManager* manager, uint16_t player_index, UncommittedStroke* ucs);

#endif
