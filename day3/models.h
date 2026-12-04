#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef struct {
  uint16_t *items;
  int count;
  int capacity;
} Indices;

typedef struct {
  int16_t index;
  uint8_t width;
} Instruction;

typedef struct {
  Instruction *items;
  int count;
  int capacity;
} Instructions;

typedef struct {
  int16_t x;
  int16_t y;
} Vector;

inline Vector vector_from_index(int16_t index, int width) {
  int16_t x = index % width;
  int16_t y = index / width;
  return (Vector){.x = x, .y = y};
}

inline int16_t vector_to_index(Vector vector, int width) {
  return vector.y * width + vector.x;
}

inline Vector vector_add(Vector v1, Vector v2) {
  return (Vector){.x = (int16_t)(v1.x + v2.x), .y = (int16_t)(v1.y + v2.y)};
}

inline Vector vector_sub(Vector v1, Vector v2) {
  return (Vector){.x = (int16_t)(v1.x - v2.x), .y = (int16_t)(v1.y - v2.y)};
}

inline Vector vector_rotate_90(Vector vector) {
  return (Vector){.x = (int16_t)-vector.y, .y = vector.x};
}

typedef struct {
  bool *items;
  int count;
  int capacity;
  int width;
  int height;
} Grid;

#endif // MODELS_H
