#ifndef LISTS_H
#define LISTS_H

#include <stdlib.h>

#include "sv.h"

typedef struct {
  String_View *data;
  int count;
  int capacity;
} StringList;

void StringList_append(StringList *list, String_View sv);

typedef struct {
  int *data;
  int count;
  int capacity;
} IntList;

void IntList_append(IntList *list, int v);

#ifndef LISTS_IMPLEMENTATION
#ifndef LISTS_IMPLEMENTATION_C
#define LISTS_IMPLEMENTATION_C

void StringList_append(StringList *list, String_View sv) {
  if (list->count >= list->capacity) {
    int newCapacity = list->capacity * 2;
    if (newCapacity == 0) {
      newCapacity = 64;
    }
    list->data =
        (String_View *)realloc(list->data, sizeof(String_View) * newCapacity);
    list->capacity = newCapacity;
  }
  list->data[list->count] = sv;
  list->count += 1;
}

void IntList_append(IntList *list, int v) {
  if (list->count >= list->capacity) {
    int newCapacity = list->capacity * 2;
    if (newCapacity == 0) {
      newCapacity = 64;
    }
    list->data = (int *)realloc(list->data, sizeof(int) * newCapacity);
    list->capacity = newCapacity;
  }
  list->data[list->count] = v;
  list->count += 1;
}

#endif // LISTS_IMPLEMENTATION_C
#endif // LISTS_IMPLEMENTATION

#endif // LISTS_H
