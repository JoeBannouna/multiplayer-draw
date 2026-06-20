
#include "uncommitted_strokes_queue.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "startstrokemap.h"
#include "stroke_manager.h"
#include "types.h"

void USQ_initalize(UncommittedStrokesQueue* q, uint16_t capacity) {
  pthread_mutex_init(&q->mutex, NULL);
  pthread_cond_init(&q->cond, NULL);

  UCSList_init(&q->active_strokes_list);

  q->begin = 0;
  q->len = 0;

  q->array = malloc(capacity * sizeof(UncommittedStroke*));
  // TODO: These failed malloc handles are horrible
  // The drawing state gets immediately lost if we exit(1)
  // immediately. Need a graceful way to save the data and
  // the state. And a good message to display to the player.
  // Infact... malloc-ing like this will likely change when
  // a better way of managing memory is implemented.
  if (q->array == NULL) {
    printf("UncommittedStrokesQueue malloc failed!\n");
    exit(1);
  }

  q->capacity = capacity;

  USQM_init(&q->starting_refs);
}

void USQ_grow(UncommittedStrokesQueue* q) {
  uint16_t new_cap = q->capacity * 2;
  UncommittedStroke** new_buf = malloc(new_cap * sizeof(UncommittedStroke*));

  // Copy in logical order, unwrapping the ring
  for (int i = 0; i < q->len; i++) new_buf[i] = q->array[(q->begin + i) % q->capacity];

  free(q->array);
  q->array = new_buf;
  q->begin = 0;
  // q->end = q->len  (already the right position)
  q->capacity = new_cap;
}

void USQ_dequeue(
    StrokeManager* stroke_manager, UncommittedStrokesQueue* q, UncommittedStroke* ucs_ptr
) {
  uint16_t unique_player_index = ucs_ptr->unique_player_index;

  UncommittedStroke* starting_point = USQM_get(&q->starting_refs, unique_player_index);
  printf("%p is the starting point\n", starting_point);

  if (starting_point == ucs_ptr) {
    USQM_set(&q->starting_refs, unique_player_index, starting_point->next);

    SM_recieve_stroke(stroke_manager, unique_player_index, ucs_ptr);
  } else {
    printf("Discarding a usesless UCS\n");
    // discard it...
  }

  // must destroy the UCSEntry if it exists for this UCS...
  UCSEntry* ucs_entry = UCSList_find_entry(&q->active_strokes_list, unique_player_index);
  if (ucs_entry != NULL) { UCSList_remove_entry(&q->active_strokes_list, unique_player_index); }

  // free the memory
  free(ucs_ptr->points);
  free(ucs_ptr);
}

int USQ_drain(UncommittedStrokesQueue* q, StrokeManager* stroke_manager) {
  int strokes_drained = 0;

  while (q->len > 0 && q->array[q->begin]->finished == true) {
    UncommittedStroke* uncommitted_stroke_ptr = q->array[q->begin];

    q->begin = (uint16_t)(q->begin + 1) % q->capacity;
    q->len--;

    USQ_dequeue(stroke_manager, q, uncommitted_stroke_ptr);
    strokes_drained++;
  }

  return strokes_drained;
}

UncommittedStroke* USQ_enqueue(
    UncommittedStrokesQueue* q, Stroke stroke, int16_t unique_player_index
) {
  if (q->len == q->capacity) { USQ_grow(q); }

  // Find the next available slot using wrap-around
  int target_index = (q->begin + q->len) % q->capacity;

  // bounds checking
  if (target_index >= q->capacity || target_index < 0) {
    printf(
        "You tried to enqueue at an index=%d (outside the memory allocated). "
        "\nExiting.\n ",
        target_index
    );
    exit(1);
  }

  // ALLOCATES STROKE
  UncommittedStroke* new_ucs_ptr = malloc(sizeof(UncommittedStroke));
  new_ucs_ptr->stroke = stroke;
  uint32_t points_capacity = 32;
  new_ucs_ptr->points = malloc(points_capacity * sizeof(StrokePoint));
  new_ucs_ptr->points_capacity = points_capacity;
  new_ucs_ptr->finished = false;

  // TODO: need to do malloc NULL check here

  // PUTS STROKE IN QUEUE
  q->array[target_index] = new_ucs_ptr;
  q->len++;

  // keep track of the new stroke as the current active one

  UCSEntry* entry = UCSList_find_entry(&q->active_strokes_list, unique_player_index);
  bool entry_exists = entry != NULL;

  if (entry_exists) {
    entry->data->next = new_ucs_ptr;

    new_ucs_ptr->prev = entry->data;
    new_ucs_ptr->next = NULL;

    // advance the entry to the newly added ucs
    entry->data = new_ucs_ptr;
  } else {
    // set startingPoint(pid) reference to new_UCS
    USQM_set(&q->starting_refs, unique_player_index, new_ucs_ptr);
    printf("Set the starting point to be %p\n", USQM_get(&q->starting_refs, unique_player_index));

    new_ucs_ptr->prev = NULL;
    new_ucs_ptr->next = NULL;

    // create an entry
    UCSList_add_entry(&q->active_strokes_list, unique_player_index, new_ucs_ptr);
  }
  new_ucs_ptr->unique_player_index = unique_player_index;

  return new_ucs_ptr;
}

void USQ_add_point(UncommittedStroke* ucs_ptr, StrokePoint point) {
  if (ucs_ptr->stroke.points_len == ucs_ptr->points_capacity) {
    StrokePoint* res = realloc(ucs_ptr->points, ucs_ptr->points_capacity * 2 * sizeof(StrokePoint));
    if (res != NULL) {
      ucs_ptr->points = res;
      ucs_ptr->points_capacity *= 2;
    } else {
      printf("Realloc returned null???\n");
      exit(1);
    }
  }

  ucs_ptr->points[ucs_ptr->stroke.points_len] = point;
  ucs_ptr->stroke.points_len = ucs_ptr->stroke.points_len + 1;
}

void USQ_destroy(UncommittedStrokesQueue* q) {
  pthread_mutex_destroy(&q->mutex);
  pthread_cond_destroy(&q->cond);

  UCSList_destroy(&q->active_strokes_list);

  while (q->len > 0) {
    UncommittedStroke* uncommitted_stroke_ptr = q->array[q->begin];

    q->begin = (uint16_t)(q->begin + 1) % q->capacity;
    q->len--;

    free(uncommitted_stroke_ptr->points);
    free(uncommitted_stroke_ptr);
  }

  free(q->array);

  USQM_destroy(&q->starting_refs);
}

void USQ_undo_stroke(
    UncommittedStrokesQueue* q, StrokeManager* manager, uint16_t unique_player_index
) {
  UCSEntry* ucs_entry = UCSList_find_entry(&q->active_strokes_list, unique_player_index);

  bool entry_exists = ucs_entry != NULL;
  UncommittedStroke* ucs_ptr = entry_exists ? ucs_entry->data : NULL;

  if (entry_exists) {
    ucs_entry->data->stroke.undo = true;

    printf("An entry exists\n");
    bool beginning_of_path = entry_exists ? ucs_ptr->prev == NULL : false;

    if (beginning_of_path) {
      UCSList_remove_entry(&q->active_strokes_list, unique_player_index);
    } else {
      printf("Pointing it to the one previous to it\n");
      ucs_entry->data = ucs_entry->data->prev;
    }
  } else {
    // an entry doesn't exist
    printf("Found no entries in UCS, resorting to the stroke manager\n");
    SM_undo_stroke(manager, unique_player_index);
  }
}

void USQ_redo_stroke(UncommittedStrokesQueue* q, uint16_t unique_player_index) {
  UCSEntry* ucs_entry = UCSList_find_entry(&q->active_strokes_list, unique_player_index);

  bool entry_exists = ucs_entry != NULL;
  UncommittedStroke* ucs_ptr = entry_exists ? ucs_entry->data : NULL;

  if (entry_exists) {
    bool end_of_path = entry_exists ? ucs_ptr->next == NULL : false;

    if (!end_of_path) {
      ucs_ptr->next->stroke.undo = false;
      ucs_entry->data = ucs_ptr->next;
    }
  } else {
    UncommittedStroke* starting_stroke = USQM_get(&q->starting_refs, unique_player_index);

    if (starting_stroke != NULL) {
      starting_stroke->stroke.undo = false;
      UCSList_add_entry(&q->active_strokes_list, unique_player_index, starting_stroke);
    }
  }
}
