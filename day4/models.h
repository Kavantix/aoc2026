#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef struct {
  String_View *items;
  int count;
  int capacity;
} Lines;

typedef struct {
  int *items;
  int count;
  int capacity;
} Lengths;

#endif // MODELS_H
