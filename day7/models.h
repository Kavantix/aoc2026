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
  String_View *items;
  int count;
  int capacity;
} Names;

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

typedef struct {
  char *key;
  Names value;
} NamesMap;

typedef struct {
  bool is_name;
  union {
    Vector as_vector;
    String_View as_name;
  } value;
} VectorOrName;

typedef enum : uint8_t {
  PLUS,
  MINUS,
  DIV2,
  VECTOR,
  VARIABLE,
} ExpressionType;

typedef struct Expression {
  ExpressionType type;
  union {
    Vector as_vector;
    String_View as_var;
    struct {
      struct Expression *lhs;
      struct Expression *rhs;
    } as_binary;
  } value;
} Expression;

typedef struct {
  Expression *lhs;
  Expression *rhs;
  bool solved;
} Equation;

typedef struct {
  Equation *items;
  int count;
  int capacity;
} Equations;

#endif // MODELS_H
