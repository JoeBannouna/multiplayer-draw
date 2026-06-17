#ifndef TYPES_H
#define TYPES_H

#include "dynamic_arr.h"
#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>
#include <stdio.h>

typedef enum : uint16_t {
  MOVE_ACTION,
  CHAT,
  PLAYER_MOVE_UPDATE,
  PLAYER_JOIN_EVENT,
  PLAYER_LEAVE_EVENT,
  PLAYER_STROKE_START,
  PLAYER_STROKE_END,
  PLAYER_POINT_ADD,
  PLAYER_INDEX_ASSIGNMENT,
  PLAYER_USERNAME_ASSIGNMENT,
} HeaderType;

typedef struct __attribute__((packed)) {
  uint16_t type;
  uint16_t length;
} HeaderMessage;

typedef struct __attribute__((packed)) {
  int16_t x;
  int16_t y;
} MoveAction;

typedef struct __attribute__((packed)) {
  int16_t x;
  int16_t y;
  int16_t player_index;
} PlayerPositionUpdatePacket;

// typedef struct __attribute__((packed)) {
//   int16_t x;
//   int16_t y;
//   uint16_t radius;
//   uint8_t opacity;
// } StrokePoint;

// typedef struct __attribute__((packed)) {
//   uint16_t points_len;
//   uint16_t previous_stroke_index; // for undos and redos
//   uint16_t next_stroke_index; // for undos and redos
//   uint16_t shape;  // allows for different brush types in the future ig
//   uint8_t color_r;
//   uint8_t color_b;
//   uint8_t color_g;
//   bool undo;
// } Stroke;

typedef struct {
  int16_t x;
  int16_t y;
  uint16_t radius;
  uint8_t opacity;
  uint8_t _pad;  // explicit, documents intent
} StrokePoint;

typedef struct {
  uint16_t points_len;
  uint16_t previous_stroke_index;
  uint16_t next_stroke_index;
  uint16_t shape;
  uint8_t color_r;
  uint8_t color_g;
  uint8_t color_b;
  bool undo;
} Stroke;

// Wire format — packed, explicit, only used at the serialization boundary
typedef struct __attribute__((packed)) {
  int16_t x;
  int16_t y;
  uint16_t radius;
  uint8_t opacity;
} WireStrokePoint;

typedef struct __attribute__((packed)) {
  uint16_t points_len;
  uint16_t previous_stroke_index;
  uint16_t next_stroke_index;
  uint16_t shape;
  uint8_t color_r;
  uint8_t color_g;
  uint8_t color_b;
  uint8_t undo;  // bool → uint8_t for portability
} WireStroke;

typedef struct UncommittedStroke UncommittedStroke;

struct UncommittedStroke {
  StrokePoint* points;
  UncommittedStroke* next;
  UncommittedStroke* prev;
  Stroke stroke;  // contains the points_len number here
  uint32_t points_capacity;
  uint16_t unique_player_index;
  bool finished;
};

typedef struct {
  UncommittedStroke* uncommitted_stroke_ptr;
} UncommittedStrokeContainer;

typedef struct {
  uint32_t stroke_index;
  UncommittedStroke* uncommitted_stroke_link;
} StrokeContainer;

DECLARE_LIST(UCS, UncommittedStrokeContainer)
DECLARE_LIST(S, StrokeContainer)

typedef struct USQMap {
  int size;
  int capacity;
  uint16_t* players;
  UncommittedStroke** strokes;
} USQMap;

typedef struct SMMap {
  int size;
  int capacity;
  uint16_t* players;
  int32_t* stroke_indexes;
} SMMap;

typedef struct {
  // an array of pointers to uncommittedStroke objects in fragmented memory
  UncommittedStroke** array;
  pthread_mutex_t mutex;
  pthread_cond_t cond;
  uint16_t capacity;  // 2 bytes
  uint16_t len;       // 2 bytes
  uint16_t begin;     // 2 bytes
  UCSList active_strokes_list;
  USQMap starting_refs;
} UncommittedStrokesQueue;

// manages strokes for a single layer in an art work
// strokes from multiple players are stored
// an artwork has a stroke manager for every layer it contains
typedef struct {
  Stroke* strokes;
  StrokePoint* points;
  pthread_mutex_t mutex;
  pthread_cond_t cond;
  uint32_t strokes_capacity;  // 4 bytes
  uint32_t points_capacity;   // 4 bytes
  uint32_t strokes_len;       // 4 bytes
  uint32_t points_len;        // 4 bytes
  // uint16_t* last_stroke_index_for_players;
  SMMap starting_refs;
  SList active_strokes_list;
} StrokeManager;

#define MAX_HEADER_LENGTH sizeof(PlayerPositionUpdatePacket)
#define MAX_CHAT_SIZE 500

#endif
