#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>

#include "models.h"

#define COMMON_IMPLEMENTATION
#include "../common/common.h"

// #define DEBUG

typedef Buttons Input;

char *sprint_button(Button button) {
  switch (button.type) {
  case ADD:
    return temp_sprintf("%d", button.digit1);
  case BACKSPACE:
    return "bksp";
  case OCTAL:
    return "oct";
  case REPLACE:
    return temp_sprintf("%c->%c", button.target, button.replacement);
  case DIVIDE:
    return temp_sprintf("/%d", button.digit1);
  case MULTIPLY:
    return temp_sprintf("*%d", button.digit1);
    break;
  }
}

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);
  while (fileContent.count > 0) {
    String_View part = sv_chop_by_delim(&fileContent, ' ');
    if (part.count < 3) {
      continue;
    }
    part.data += 1;
    part.count -= 2;

    Button button = {0};
    if (part.count == 1) {
      button.type = ADD;
      button.digit1 = atoi(temp_sv_to_cstr(part));
    } else if (part.count == 2) {
      button.type = part.data[0] == '*' ? MULTIPLY : DIVIDE;
      part.data += 1;
      part.count -= 1;
      button.digit1 = atoi(temp_sv_to_cstr(part));
    } else if (part.count == 3) {
      button.type = OCTAL;
    } else if (part.data[0] >= '0' && part.data[0] <= '9') {
      assert(part.count == 4);
      button.type = REPLACE;
      button.target = part.data[0];
      button.replacement = part.data[3];
      // printf("replacement: %s\n", sprint_button(button));
    } else {
      assert(part.count == 4);
      button.type = BACKSPACE;
    }

    da_append(&result, button);
  }

  return result;
}

#define button_apply(button, value)                                            \
  do {                                                                         \
    char number[5] = {0};                                                      \
    switch (button.type) {                                                     \
    case ADD:                                                                  \
      value *= 10;                                                             \
      value += button.digit1;                                                  \
      break;                                                                   \
    case BACKSPACE:                                                            \
      value /= 10;                                                             \
      break;                                                                   \
    case OCTAL: {                                                              \
      int n = 0;                                                               \
      number[0] = '0';                                                         \
      number[1] = 0;                                                           \
      number[2] = 0;                                                           \
      number[3] = 0;                                                           \
      number[4] = 0;                                                           \
      int v = value;                                                           \
      while (v > 0) {                                                          \
        number[n++] = (v % 8) + '0';                                           \
        v /= 8;                                                                \
      }                                                                        \
      for (int c = 0; c < n / 2; c++) {                                        \
        char v = number[n - c - 1];                                            \
        number[n - c - 1] = number[c];                                         \
        number[c] = v;                                                         \
      }                                                                        \
      for (int c = 0; c < n; c++) {                                            \
        if (number[c] == button.target) {                                      \
          number[c] = button.replacement;                                      \
        }                                                                      \
      }                                                                        \
      value = atoi(number);                                                    \
    } break;                                                                   \
    case REPLACE: {                                                            \
      int n = 0;                                                               \
      number[0] = '0';                                                         \
      number[1] = 0;                                                           \
      number[2] = 0;                                                           \
      number[3] = 0;                                                           \
      number[4] = 0;                                                           \
      int v = value;                                                           \
      while (v > 0) {                                                          \
        number[n++] = (v % 10) + '0';                                          \
        v /= 10;                                                               \
      }                                                                        \
      for (int c = 0; c < n / 2; c++) {                                        \
        char v = number[n - c - 1];                                            \
        number[n - c - 1] = number[c];                                         \
        number[c] = v;                                                         \
      }                                                                        \
      for (int c = 0; c < n; c++) {                                            \
        if (number[c] == button.target) {                                      \
          number[c] = button.replacement;                                      \
        }                                                                      \
      }                                                                        \
      value = atoi(number);                                                    \
    } break;                                                                   \
    case DIVIDE:                                                               \
      value /= button.digit1;                                                  \
      break;                                                                   \
    case MULTIPLY:                                                             \
      value *= button.digit1;                                                  \
      break;                                                                   \
    }                                                                          \
  } while (0);

int execute(Button instructions[3]) {
  int value = 0;
  for (int i = 0; i < 3; i++) {
    Button button = instructions[i];
    button_apply(button, value);
  }
  return value;
}

void next_permutations(Buttons buttons, Button instructions[3],
                       uint8_t permutation, ValueButtonMap **results) {
  if (permutation == 3) {
    int value = execute(instructions);
    Instructions map_value = {0};
    map_value.buttons[0] = instructions[0];
    map_value.buttons[1] = instructions[1];
    map_value.buttons[2] = instructions[2];
    hmput(*results, value, map_value);
    int i = hmgeti(*results, value);
    // printf("%d: [%s][%s][%s]\n", (*results)[i].key,
    //        sprint_button((*results)[i].value.buttons[0]),
    //        sprint_button((*results)[i].value.buttons[1]),
    //        sprint_button((*results)[i].value.buttons[2]));
    return;
  }

  for (int i = 0; i < buttons.count; i++) {
    instructions[permutation] = buttons.items[i];
    next_permutations(buttons, instructions, permutation + 1, results);
  }
}

int32_t part1(Input input) {
  // for (int i = 0; i < input.count; i++) {
  //   printf("Button %d: [%s]\n", i + 1, sprint_button(input.items[i]));
  // }
  ValueButtonMap *results = NULL;
  Button instructions[3] = {0};
  next_permutations(input, instructions, 0, &results);
  int32_t sum = 0;
  for (ptrdiff_t i = 0; i < hmlen(results); ++i) {
    // printf("%d: [%s][%s][%s]\n", results[i].key,
    //        sprint_button(results[i].value.buttons[0]),
    //        sprint_button(results[i].value.buttons[1]),
    //        sprint_button(results[i].value.buttons[2]));
    sum += results[i].key;
  }
  return sum;
}

#define log_time(stopwatch, i)                                                 \
  do {                                                                         \
    Stopwatch_stop(&stopwatch);                                                \
    printf("Step %d computed in %.3f µs:\n", ++i,                              \
           Stopwatch_floatMicrosElapsed(&stopwatch));                          \
    Stopwatch_start(&stopwatch);                                               \
  } while (0);

int32_t part2(Input input) {
  bool reachable[10000] = {0};
  Numbers to_check = {0};
  da_append(&to_check, 0);
  reachable[0] = true;
  int32_t sum = 0;
  char number[5] = {0};

  for (int i = 0; i < to_check.count; i++) {
    int start_value = to_check.items[i];
    for (int i = 0; i < input.count; i++) {
      Button button = input.items[i];
      int value = start_value;
      button_apply(button, value);
      if (value <= 9999 && !reachable[value]) {
        reachable[value] = true;
        da_append(&to_check, value);
        sum += value;
      }
    }
  }

  return sum;
}

Input map_and_parse_input(int argc, char **argv) {
  char *fileName = "example.txt";
  if (argc > 1) {
    fileName = argv[1];
  }
  struct stat fileInfo;
  if (stat(fileName, &fileInfo) < 0) {
    printf("No %s found\n", fileName);
    exit(1);
  }
  int fd = open(fileName, O_RDONLY);
  size_t fileSize = fileInfo.st_size;
  char *fileStart = mmap(NULL, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
  if (fileStart == MAP_FAILED) {
    printf("Failed to open %s\n", fileName);
    exit(1);
  }
  printf("Parsing %s (%zu bytes)\n", fileName, fileSize);
  Stopwatch stopwatch = {0};
  Stopwatch_start(&stopwatch);
  Input input = parseInput(sv_from_parts(fileStart, fileSize));
  Stopwatch_stop(&stopwatch);
  printf("Parsed in %.3f µs\n", Stopwatch_floatMicrosElapsed(&stopwatch));
  return input;
}

int main(int argc, char **argv) {

  Input input = map_and_parse_input(argc, argv);
  printf("input has %d ids\n", input.count);

  Stopwatch stopwatch = {0};

  Stopwatch_start(&stopwatch);
  uint32_t part1Distance = part1(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 1 answer: %d\n", part1Distance);
  printf("---------------------------------\n");

  Stopwatch_start(&stopwatch);
  uint32_t part2Distance = part2(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 2 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 2 answer: %d\n", part2Distance);
  printf("---------------------------------\n");

  // Let it leak os cleans up anyway ;)
  return 0;
}
