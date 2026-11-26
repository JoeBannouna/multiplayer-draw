#include "stroke_manager.h"

#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "startstrokemap.h"
#include "types.h"
#include "uncommitted_strokes_queue.h"

void SM_restore(
    StrokeManager* manager, Stroke* strokes, uint32_t strokes_len, StrokePoint* points,
    uint32_t points_len, SEntry* s_entries, uint32_t s_entries_len, uint16_t* starting_refs_players,
    int32_t* starting_refs_stroke_indexes, uint32_t starting_refs_size
) {
  SM_destroy(manager);

  pthread_mutex_init(&manager->mutex, NULL);
  pthread_cond_init(&manager->cond, NULL);

  manager->strokes_len = strokes_len;
  manager->points_len = points_len;
  manager->strokes_capacity = strokes_len + 128;
  manager->points_capacity = points_len + 500;

  manager->strokes = malloc(manager->strokes_capacity * sizeof(Stroke));
  if (manager->strokes == NULL) {
    printf("Strokes manager malloc failed!\n");
    exit(1);
  }

  manager->points = malloc(manager->points_capacity * sizeof(StrokePoint));
  if (manager->points == NULL) {
    printf("Strokes manager malloc failed!\n");
    exit(1);
  }

  // ---- copy the stroke data ----
  // TODO: memcpy might not be the fastest way.
  // Conduct testing for different methods in the future.
  // https://stackoverflow.com/questions/2963898/faster-alternative-to-memcpy
  memcpy(manager->strokes, strokes, strokes_len * sizeof(Stroke));
  memcpy(manager->points, points, points_len * sizeof(StrokePoint));

  SList_restore(&manager->active_strokes_list, s_entries_len, s_entries);

  SMM_restore(
      &manager->starting_refs, starting_refs_players, starting_refs_stroke_indexes,
      starting_refs_size
  );
}

void SM_initalize(StrokeManager* manager, uint32_t initial_points_capacity) {
  pthread_mutex_init(&manager->mutex, NULL);
  pthread_cond_init(&manager->cond, NULL);

  SList_init(&manager->active_strokes_list);

  manager->strokes_len = 0;
  manager->points_len = 0;
  manager->strokes_capacity = 128;
  manager->points_capacity = initial_points_capacity;

  manager->strokes = malloc(manager->strokes_capacity * sizeof(Stroke));
  if (manager->strokes == NULL) {
    printf("Strokes manager malloc failed!\n");
    exit(1);
  }

  manager->points = malloc(manager->points_capacity * sizeof(StrokePoint));
  if (manager->points == NULL) {
    printf("Strokes manager malloc failed!\n");
    exit(1);
  }

  SMM_init(&manager->starting_refs);
}

void double_strokes_capacity(StrokeManager* manager) {
  Stroke* tmp_allocated_strokes =
      realloc(manager->strokes, manager->strokes_capacity * 2 * sizeof(Stroke));
  if (tmp_allocated_strokes != NULL) {
    manager->strokes_capacity = manager->strokes_capacity * 2;
    manager->strokes = tmp_allocated_strokes;
  } else {
    printf("Strokes manager realloc failed!\n");
    exit(1);
  }
}

void double_points_capacity(StrokeManager* manager) {
  // Resize to hold 10 integers
  StrokePoint* tmp_points =
      realloc(manager->points, manager->points_capacity * 2 * sizeof(StrokePoint));
  if (tmp_points != NULL) {
    manager->points_capacity = manager->points_capacity * 2;
    manager->points = tmp_points;
  } else {
    printf("Strokes manager points realloc failed!\n");
    exit(1);
  }
}

void SM_destroy(StrokeManager* manager) {
  pthread_mutex_destroy(&manager->mutex);
  pthread_cond_destroy(&manager->cond);

  free(manager->strokes);
  free(manager->points);

  SList_destroy(&manager->active_strokes_list);
  SMM_destroy(&manager->starting_refs);
}

void SM_undo_stroke(StrokeManager* manager, uint16_t unique_player_index) {
  SEntry* entry = SList_find_entry(&manager->active_strokes_list, unique_player_index);

  if (entry != NULL) {
    manager->strokes[entry->data].undo = true;

    uint16_t prev_index = manager->strokes[entry->data].previous_stroke_index;

    if (prev_index == UINT16_MAX) {
      printf("prev_index == NULL, destroying the entry\n");
      SList_remove_entry(&manager->active_strokes_list, unique_player_index);
    } else {
      printf("prev_index is valid, pointing entry to prev stroke\n");
      entry->data = prev_index;
    }
  }
}

// active entry from that pointer
void SM_redo_stroke(
    StrokeManager* manager, UncommittedStrokesQueue* usq, uint16_t unique_player_index
) {
  SEntry* entry = SList_find_entry(&manager->active_strokes_list, unique_player_index);

  if (entry == NULL) {
    int32_t starting_index = SMM_get(&manager->starting_refs, unique_player_index);
    if (starting_index == -1) {
      USQ_redo_stroke(usq, unique_player_index);
    } else {
      SList_add_entry(&manager->active_strokes_list, unique_player_index, starting_index);

      manager->strokes[starting_index].undo = false;
    }
  } else {
    uint16_t next_index = manager->strokes[entry->data].next_stroke_index;

    if (next_index == UINT16_MAX) {
      USQ_redo_stroke(usq, unique_player_index);
    } else {
      entry->data = next_index;
      manager->strokes[next_index].undo = false;
    }
  }
}

void SM_recieve_stroke(StrokeManager* manager, uint16_t player_index, UncommittedStroke* ucs) {
  // ----- sanity asserts ----
  // I'm honestly not sure
  // what purpose they serve currently
  // TODO: consider removing those when its safe to do so
  // or gracefully handling these cases
  {
    assert(ucs != NULL);
    assert(ucs->points != NULL);
    assert(ucs->stroke.points_len > 0);
  }

  // ---- memory allocation -----
  // this section is likely to change/get removed
  // when a smarter and faster way of managing memory is
  // architected
  {
    if (manager->strokes_len == manager->strokes_capacity) { double_strokes_capacity(manager); }
    while (manager->points_len + ucs->stroke.points_len > manager->points_capacity) {
      double_points_capacity(manager);
    }
  }

  // ---- copy the stroke data ----
  // TODO: memcpy might not be the fastest way.
  // Conduct testing for different methods in the future.
  // https://stackoverflow.com/questions/2963898/faster-alternative-to-memcpy
  {
    manager->strokes[manager->strokes_len] = ucs->stroke;
    memcpy(
        manager->points + manager->points_len, ucs->points,
        ucs->stroke.points_len * sizeof(StrokePoint)
    );
  }

  // updating the lengths and obtaining the
  // newly added stroke's index
  manager->strokes_len++;
  manager->points_len += ucs->stroke.points_len;
  uint32_t index = manager->strokes_len - 1;

  // ---- updating the player entry ----
  // This keeps track of the head stroke for each
  // player. Also appropriately sets the starting
  // stroke reference if necessary.
  SEntry* entry = SList_find_entry(&manager->active_strokes_list, player_index);

  if (entry != NULL) {
    manager->strokes[index].previous_stroke_index = entry->data;
    manager->strokes[entry->data].next_stroke_index = index;

    entry->data = index;
  } else {
    SList_add_entry(&manager->active_strokes_list, player_index, index);

    SMM_set(&manager->starting_refs, player_index, index);
  }
}
