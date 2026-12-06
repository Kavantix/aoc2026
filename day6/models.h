#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef enum : uint8_t {
  ADD,
  BACKSPACE,
  OCTAL,
  REPLACE,
  DIVIDE,
  MULTIPLY,
} ButtonType;

typedef struct {
  int16_t id;
  int16_t count;
  int16_t to_ids[4];
} Connection;

typedef struct {
  Connection *items;
  int count;
  int capacity;
} Connections;

typedef struct {
  int *items;
  int count;
  int capacity;
} Numbers;

#endif // MODELS_H
