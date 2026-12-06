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
  bool *items;
  int count;
  int capacity;
  int width;
  int height;
} Grid;

#endif // MODELS_H
