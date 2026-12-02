#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef struct {
  uint16_t *items;
  int count;
  int capacity;
} Indices;

#endif // MODELS_H
