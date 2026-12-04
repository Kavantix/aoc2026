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

typedef Grid Input;

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);
  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }
    assert(result.height == 0 || result.width == line.count);
    result.height += 1;
    result.width = line.count;
    int ri = result.count;
    da_resize(&result, result.count + line.count);
    for (int i = 0; i < line.count; i++) {
      result.items[ri] = line.data[i] == '#';
      ri += 1;
    }
  }

  return result;
}

void print_input(Input input) {
  printf("Grid of %dx%d\n", input.width, input.height);
  for (int i = 0; i < input.count; i++) {
    putchar(input.items[i] + ' ');
    if (i % input.width == input.width - 1) {
      putchar('\n');
    }
  }
}

uint32_t part1(Input input) {
  Instructions right_instructions = {0};
  for (int i = 0; i < input.count; i++) {
    if (input.items[i]) {
      da_append(&right_instructions, ((Instruction){.index = i}));
    }
  }
  Instructions down_instructions = {0};
  uint16_t squares = 0;
  for (int ii = 0; ii < right_instructions.count; ii++) {
    Instruction instruction = right_instructions.items[ii];
    int x = instruction.index % input.width;
    for (int i = instruction.index + 1; i < instruction.index + input.width - x;
         i += 1) {
      instruction.width += 1;
      if (input.items[i]) {
        da_append(&down_instructions,
                  ((Instruction){.index = i, .width = instruction.width}));
      }
    }
  }

  for (int ii = 0; ii < down_instructions.count; ii++) {
    Instruction instruction = down_instructions.items[ii];
    int i = instruction.index + input.width * instruction.width;
    if (i < input.count) {
      if (input.items[i] && input.items[i - instruction.width]) {
        squares += 1;
      }
    }
  }
  return squares;
}

int compare_uint16_desc_0_first(const void *a, const void *b) {
  uint16_t x = *(const uint16_t *)a;
  uint16_t y = *(const uint16_t *)b;
  if (x == 0 && y != 0)
    return -1;
  if (y == 0 && x != 0)
    return 1;
  if (x < y)
    return 1;
  if (x > y)
    return -1;
  return 0;
}

uint32_t part1vec(Input input) {
  Instructions right_instructions = {0};
  for (int i = 0; i < input.count; i++) {
    if (input.items[i]) {
      da_append(&right_instructions, ((Instruction){.index = i}));
    }
  }
  uint16_t squares = 0;
  for (int ii = 0; ii < right_instructions.count; ii++) {
    Instruction instruction = right_instructions.items[ii];
    Vector tl = vector_from_index(instruction.index, input.width);
    for (int x2 = tl.x + 1; x2 < input.width; x2++) {
      Vector tr = {.x = x2, .y = tl.y};
      Vector right = vector_sub(tr, tl);
      if (input.items[vector_to_index(tr, input.width)]) {
        Vector down = vector_rotate_90(right);
        Vector br = vector_add(tr, down);
        if (br.x >= 0 && br.y < input.height) {
          Vector left = vector_rotate_90(down);
          Vector bl = vector_add(br, left);
          if (bl.x >= 0 && bl.y < input.height &&
              input.items[vector_to_index(bl, input.width)] &&
              input.items[vector_to_index(br, input.width)]) {
            squares += 1;
          }
        }
      }
    }
  }

  return squares;
}

uint32_t part2(Input input) {
  Instructions right_instructions = {0};
  for (int i = 0; i < input.count; i++) {
    if (input.items[i]) {
      da_append(&right_instructions, ((Instruction){.index = i}));
    }
  }
  uint16_t squares = 0;
  for (int ii = 0; ii < right_instructions.count; ii++) {
    Instruction instruction = right_instructions.items[ii];
    Vector tl = vector_from_index(instruction.index, input.width);
    for (int x2 = tl.x + 1; x2 < input.width; x2++) {
      for (int y2 = tl.y; y2 < input.height - 1; y2++) {
        Vector tr = {.x = x2, .y = y2};
        Vector right = vector_sub(tr, tl);
        if (input.items[vector_to_index(tr, input.width)]) {
          Vector down = vector_rotate_90(right);
          Vector br = vector_add(tr, down);
          if (br.x >= 0 && br.y < input.height) {
            Vector left = vector_rotate_90(down);
            Vector bl = vector_add(br, left);
            if (bl.x >= 0 && bl.y < input.height &&
                input.items[vector_to_index(bl, input.width)] &&
                input.items[vector_to_index(br, input.width)]) {
              squares += 1;
            }
          }
        }
      }
    }
  }

  return squares;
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
  part1Distance = part1vec(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 (vec) computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 1 (vec) answer: %d\n", part1Distance);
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
