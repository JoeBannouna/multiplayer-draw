#ifndef DYNAMIC_ARR_H
#define DYNAMIC_ARR_H

#include <stdlib.h>

// TODO: Rename this file and data structure.
// Also optimize the find function via the use of a hashmap.
#define DECLARE_LIST(Name, PayloadType)                                                 \
  typedef struct {                                                                      \
    uint16_t unique_player_index;                                                       \
    PayloadType data;                                                                   \
  } Name##Entry;                                                                        \
                                                                                        \
  typedef struct {                                                                      \
    Name##Entry* items;                                                                 \
    int count;                                                                          \
    int capacity;                                                                       \
  } Name##List;                                                                         \
                                                                                        \
  void Name##List_init(Name##List* l) {                                                 \
    l->capacity = 8;                                                                    \
    l->count = 0;                                                                       \
    l->items = malloc(l->capacity * sizeof(Name##Entry));                               \
  }                                                                                     \
                                                                                        \
  void Name##List_destroy(Name##List* l) { free(l->items); }                            \
                                                                                        \
  void Name##List_add_entry(Name##List* l, int unique_player_index, PayloadType data) { \
    if (l->count == l->capacity) {                                                      \
      l->capacity *= 2;                                                                 \
      l->items = realloc(l->items, l->capacity * sizeof(Name##Entry));                  \
    }                                                                                   \
    l->items[l->count++] =                                                              \
        (Name##Entry){.unique_player_index = unique_player_index, .data = data};        \
  }                                                                                     \
                                                                                        \
  void Name##List_remove_entry(Name##List* l, int unique_player_index) {                \
    for (int i = 0; i < l->count; i++) {                                                \
      if (l->items[i].unique_player_index == unique_player_index) {                     \
        l->items[i] = l->items[--l->count];                                             \
        return;                                                                         \
      }                                                                                 \
    }                                                                                   \
  }                                                                                     \
                                                                                        \
  Name##Entry* Name##List_find_entry(Name##List* l, int unique_player_index) {          \
    for (int i = 0; i < l->count; i++) {                                                \
      if (l->items[i].unique_player_index == unique_player_index) return &l->items[i];  \
    }                                                                                   \
    return NULL;                                                                        \
  }

#endif
