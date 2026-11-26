#ifndef STROKE_MANAGER_H
#define STROKE_MANAGER_H

#include <pthread.h>
#include <stdint.h>

#include "types.h"

void SM_initalize(StrokeManager* manager, uint32_t initial_points_capacity);
void SM_destroy(StrokeManager* manager);

void SM_restore(
    StrokeManager* manager, Stroke* strokes, uint32_t strokes_len, StrokePoint* points,
    uint32_t points_len, SEntry* s_entries, uint32_t s_entries_len,
    uint16_t* starting_refs_players, int32_t* starting_refs_stroke_indexes,
    uint32_t starting_refs_size
);

void SM_undo_stroke(StrokeManager* manager, uint16_t player_index);
void SM_redo_stroke(StrokeManager* manager, UncommittedStrokesQueue* usq, uint16_t player_index);

void SM_recieve_stroke(StrokeManager* manager, uint16_t player_index, UncommittedStroke* ucs);

#endif
