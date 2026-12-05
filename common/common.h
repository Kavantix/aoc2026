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

#endif // COMMON_IMPLEMENTATION
