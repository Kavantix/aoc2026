#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef struct {
  String_View seed;
  int64_t start;
  int length;
} Input;

typedef struct {
  char *items;
  int count;
  int capacity;
} StringBuffer;

#endif // MODELS_H
