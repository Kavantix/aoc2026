#ifndef MODELS_H
#define MODELS_H

#include <stdint.h>

#include "../common/common.h"

typedef enum : uint8_t {
  POSITION,
  OFFSET,
  BETWEEN,
} InstructionType;

typedef struct {
  String_View name; // These will always also be c strings
  InstructionType type;
  Vector vector;
  String_View name1;
  String_View name2;
} Instruction;

typedef struct {
  Instruction *items;
  int count;
  int capacity;
} Instructions;

typedef struct {
  int *items;
  int count;
  int capacity;
} Numbers;

typedef struct {
  int key;
  bool value;
} NumberMap;

typedef struct {
  char *key;
  Instruction value;
} NameToInstructionMap;

typedef struct {
  char *key;
  Vector value;
} PositionMap;

#endif // MODELS_H
