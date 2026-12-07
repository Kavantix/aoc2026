#define NOB_DA_INIT_CAP 1024
#define NOB_STRIP_PREFIX

#ifdef COMMON_IMPLEMENTATION
#define COMMON_IMPLEMENTATION

#define NOB_IMPLEMENTATION
#include "nob.h"
#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"
#define STOPWATCH_IMPLEMENTATION
#include "stopwatch.h"

char sv_chop_left(String_View *sv) {
  if (sv->count == 0) {
    return 0;
  }
  char result = *(sv->data);
  sv->data += 1;
  sv->count -= 1;
  return result;
}

#else
#include "nob.h"
#include "stb_ds.h"
#include "stopwatch.h"

char sv_chop_left(String_View *sv);

typedef struct {
  int16_t x;
  int16_t y;
} Vector;

inline Vector vector_from_index(int16_t index, int width) {
  int16_t x = index % width;
  int16_t y = index / width;
  return (Vector){.x = x, .y = y};
}

inline int16_t vector_to_index(Vector vector, int width) {
  return vector.y * width + vector.x;
}

inline Vector vector_add(Vector v1, Vector v2) {
  return (Vector){.x = (int16_t)(v1.x + v2.x), .y = (int16_t)(v1.y + v2.y)};
}

inline Vector vector_sub(Vector v1, Vector v2) {
  return (Vector){.x = (int16_t)(v1.x - v2.x), .y = (int16_t)(v1.y - v2.y)};
}

inline Vector vector_div(Vector v1, int divider) {
  return (Vector){.x = (int16_t)(v1.x / divider),
                  .y = (int16_t)(v1.y / divider)};
}

inline Vector vector_rotate_90(Vector vector) {
  return (Vector){.x = (int16_t)-vector.y, .y = vector.x};
}

#endif // COMMON_IMPLEMENTATION
