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

String_View waypoints = {.data = "roygbv", .count = 6};

typedef Indices Input;

Input parseInput(String_View fileContent) {
  Input result = {0};
  fileContent = sv_trim(fileContent);
  while (fileContent.count > 0) {
    char c = sv_chop_left(&fileContent);

    int i = -1;
    switch (c) {
    case 'r':
      i = 0;
      break;
    case 'o':
      i = 1;
      break;
    case 'y':
      i = 2;
      break;
    case 'g':
      i = 3;
      break;
    case 'b':
      i = 4;
      break;
    case 'v':
      i = 5;
      break;
    }
    assert(i >= -1 && i < 6 && "Invalid waypoint character");
    da_append(&result, i);
  }

  return result;
}

void print_indexed_waypoints(Indices indices) {
  for (int i = 0; i < indices.count; i++) {
    uint16_t index = indices.items[i];
    assert(index < waypoints.count);
    putchar(waypoints.data[index]);
  }
  putchar('\n');
}

#define MAX_ID 1000

uint32_t part1(Input input) {
  uint32_t distance = 0;
  uint16_t currentIndex = 0;
  for (int i = 0; i < input.count; i++) {
    uint16_t instruction = input.items[i];
    if (instruction <= currentIndex) {
      instruction += 6;
    }
    distance += instruction - currentIndex;
    currentIndex = input.items[i];
  }
  return distance;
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

uint32_t part2(Input input) {
  qsort(input.items, input.count, sizeof(input.items[0]),
        compare_uint16_desc_0_first);

  return part1(input);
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
