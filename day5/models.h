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
  ButtonType type;
  uint8_t digit1;
  char target;
  char replacement;
} Button;

typedef struct {
  Button *items;
  int count;
  int capacity;
} Buttons;

typedef struct {
  Button buttons[3];
} Instructions;

typedef struct {
  int key;
  Instructions value;
} ValueButtonMap;

#endif // MODELS_H
