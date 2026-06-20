#ifndef H_STARTSTROKEMAP
#define H_STARTSTROKEMAP

#include <stdint.h>
#include <stdlib.h>

#include "types.h"

void USQM_init(USQMap* map) {
  map->capacity = 5;
  map->size = 0;
  map->players = malloc(map->capacity * sizeof(uint16_t));
  map->strokes = malloc(map->capacity * sizeof(UncommittedStroke*));
}

void USQM_set(USQMap* map, uint16_t player_index, UncommittedStroke* ucs_ref) {
  if (map->size == map->capacity) {
    map->capacity *= 2;
    map->players = realloc(map->players, map->capacity * sizeof(uint16_t));
    map->strokes = realloc(map->strokes, map->capacity * sizeof(UncommittedStroke*));
  }

  bool player_mapping_exists = false;
  int target_index = map->size;

  for (int i = 0; i < map->size; i++) {
    if (map->players[i] == player_index) {
      player_mapping_exists = true;
      target_index = i;
      break;
    }
  }

  map->players[target_index] = player_index;
  map->strokes[target_index] = ucs_ref;

  if (!player_mapping_exists) map->size++;
}

UncommittedStroke* USQM_get(USQMap* map, uint16_t player_index) {
  bool player_mapping_exists = false;
  int target_index = map->size;

  for (int i = 0; i < map->size; i++) {
    if (map->players[i] == player_index) {
      player_mapping_exists = true;
      target_index = i;
      break;
    }
  }

  if (player_mapping_exists) return map->strokes[target_index];
  else return NULL;
}

void USQM_destroy(USQMap* map) {
  free(map->players);
  free(map->strokes);
}

void SMM_init(SMMap* map) {
  map->capacity = 5;
  map->size = 0;
  map->players = malloc(map->capacity * sizeof(uint16_t));
  map->stroke_indexes = malloc(map->capacity * sizeof(UncommittedStroke*));
}

void SMM_set(SMMap* map, uint16_t player_index, int32_t stroke_index) {
  if (map->size == map->capacity) {
    map->capacity *= 2;
    map->players = realloc(map->players, map->capacity * sizeof(uint16_t));
    map->stroke_indexes = realloc(map->stroke_indexes, map->capacity * sizeof(UncommittedStroke*));
  }

  bool player_mapping_exists = false;
  int target_index = map->size;

  for (int i = 0; i < map->size; i++) {
    if (map->players[i] == player_index) {
      player_mapping_exists = true;
      target_index = i;
      break;
    }
  }

  map->players[target_index] = player_index;
  map->stroke_indexes[target_index] = stroke_index;

  if (!player_mapping_exists) map->size++;
}

int32_t SMM_get(SMMap* map, uint16_t player_index) {
  bool player_mapping_exists = false;
  int target_index = map->size;

  for (int i = 0; i < map->size; i++) {
    if (map->players[i] == player_index) {
      player_mapping_exists = true;
      target_index = i;
      break;
    }
  }

  if (player_mapping_exists) return map->stroke_indexes[target_index];
  else return -1;
}

void SMM_destroy(SMMap* map) {
  free(map->players);
  free(map->stroke_indexes);
}

#endif

