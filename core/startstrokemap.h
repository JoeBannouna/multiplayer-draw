#ifndef H_STARTSTROKEMAP
#define H_STARTSTROKEMAP

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
  map->stroke_indexes = malloc(map->capacity * sizeof(int32_t));
}

void SMM_set(SMMap* map, uint16_t player_index, int32_t stroke_index) {
  if (map->size == map->capacity) {
    map->capacity *= 2;
    map->players = realloc(map->players, map->capacity * sizeof(uint16_t));
    map->stroke_indexes = realloc(map->stroke_indexes, map->capacity * sizeof(int32_t));
  }

  bool player_mapping_exists = false;
  int target_index = map->size;

  for (uint32_t i = 0; i < map->size; i++) {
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

  for (uint32_t i = 0; i < map->size; i++) {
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

void SMM_restore(
    SMMap* map, uint16_t* starting_refs_players, int32_t* starting_refs_stroke_indexes,
    uint32_t starting_refs_size
) {
  map->size = starting_refs_size;
  map->capacity = starting_refs_size + 5;

  map->players = malloc(map->capacity * sizeof(uint16_t));
  map->stroke_indexes = malloc(map->capacity * sizeof(int32_t));

  printf("stroke_indexes_pointer: %p\n", starting_refs_stroke_indexes);
  printf("map->stroke_indexes: %p\n", map->stroke_indexes);
  if (starting_refs_size > 0) {
    memcpy(map->players, starting_refs_players, map->size * sizeof(uint16_t));
    memcpy(map->stroke_indexes, starting_refs_stroke_indexes, map->size * sizeof(uint32_t));
  }
}

#endif

