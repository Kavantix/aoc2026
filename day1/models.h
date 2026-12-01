#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef uint16_t InventoryId;

typedef struct {
  InventoryId *items;
  int count;
  int capacity;
} InventoryIds;

typedef struct {
  InventoryId id;
  uint16_t count;
} InventoryIdCount;

typedef struct {
  InventoryIdCount *items; 
  int count;
  int capacity;
} Counts;

typedef struct {
  uint16_t *items;
  int count;
  int capacity;
} Indices;

#endif // MODELS_H
