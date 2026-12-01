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
#include "stopwatch.h"

#define COMMON_IMPLEMENTATION
#include "../common/common.h"

// #define DEBUG

typedef InventoryIds Input;

void print_counts(Counts counts) {
  printf("%d counts:\n", counts.count);
  for (int i = 0; i < counts.count; i++) {
    printf("%d %dx \n", counts.items[i].id, counts.items[i].count);
  }
}

Input parseInput(String_View fileContent) {
  Input result = {0};
  int i = 0;
  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }
    size_t checkpoint = temp_save();
    InventoryId id = atoi(temp_sv_to_cstr(line));
    temp_rewind(checkpoint);

    assert(line.count == 2 || line.count == 3);
    da_append(&result, id);
  }

  return result;
}

#define MAX_ID 1000

Counts count_ids(Input input) {
  uint16_t perId[MAX_ID] = {0};
  for (int i = 0; i < input.count; i++) {
    assert(input.items[i] < MAX_ID);
    perId[input.items[i]] += 1;
  }

  Counts counts = {0};
  for (int id = 0; id < MAX_ID; id++) {
    if (perId[id] > 0) {
      InventoryIdCount newCount = {.id = id, .count = perId[id]};
      da_append(&counts, newCount);
    }
  }
  return counts;
}

Counts part1(Input input) {
  Counts counts = count_ids(input);

  Counts result = {0};
  do {
    int largestIndex = -1;
    uint16_t largestCount = 0;
    for (int i = 0; i < counts.count; i++) {
      if (counts.items[i].count > largestCount) {
        largestIndex = i;
        largestCount = counts.items[i].count;
      }
    }
    if (largestIndex == -1) {
      break;
    }

    da_append(&result, counts.items[largestIndex]);
    if (counts.count > 1) {
      counts.items[largestIndex] = counts.items[counts.count - 1];
    }
    counts.count -= 1;

  } while (counts.count > 0 && result.count < 3);

  da_free(counts);
  return result;
}

Counts part2(Input input) {
  Counts counts = count_ids(input);

  Counts result = {0};
  do {
    int smallestIndex = -1;
    uint16_t smallestCount = -1;
    for (int i = 0; i < counts.count; i++) {
      if (counts.items[i].count < smallestCount) {
        smallestIndex = i;
        smallestCount = counts.items[i].count;
      }
    }
    if (smallestIndex == -1) {
      break;
    }

    da_append(&result, counts.items[smallestIndex]);
    if (counts.count > 1) {
      counts.items[smallestIndex] = counts.items[counts.count - 1];
    }
    counts.count -= 1;

  } while (counts.count > 0 && result.count < 3);

  da_free(counts);
  return result;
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
  printf("Parsed in %.3f ms\n", Stopwatch_floatMillisElapsed(&stopwatch));
  return input;
}

int main(int argc, char **argv) {

  Input input = map_and_parse_input(argc, argv);
  printf("input has %d ids\n", input.count);

  Stopwatch stopwatch = {0};

  Stopwatch_start(&stopwatch);
  Counts counts = count_ids(input);
  Stopwatch_stop(&stopwatch);
  printf("Counted ids in %.3f ms\n", Stopwatch_floatMillisElapsed(&stopwatch));

  Stopwatch_start(&stopwatch);
  Counts part1Counts = part1(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 found largest counts in %.3f ms:\n",
         Stopwatch_floatMillisElapsed(&stopwatch));
  print_counts(part1Counts);
  printf("---------------------------------\n");
  int multiple = 1;
  for (int i = 0; i < part1Counts.count; i++) {
    multiple *= part1Counts.items[i].id;
  }
  printf("Part 1 answer: %d\n", multiple);
  printf("---------------------------------\n");

  Stopwatch_start(&stopwatch);
  Counts part2Counts = part2(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 2 found smallest counts in %.3f ms:\n",
         Stopwatch_floatMillisElapsed(&stopwatch));
  print_counts(part2Counts);
  printf("---------------------------------\n");
  int multiple2 = 1;
  for (int i = 0; i < part2Counts.count; i++) {
    multiple2 *= part2Counts.items[i].id;
  }
  printf("Part 2 answer: %d\n", multiple2);
  printf("---------------------------------\n");

  // Let it leak os cleans up anyway ;)
  return 0;
}
