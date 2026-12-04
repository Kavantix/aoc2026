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

typedef Lines Input;

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);
  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }
    da_append(&result, line);
  }

  return result;
}

bool instructions_work(String_View instructions, String_View result) {
  for (int i = 0; i < result.count; i++) {
    if (result.data[i] != '?' &&
        instructions.data[i % instructions.count] != result.data[i]) {
      return false;
    }
  }
  return true;
}

char options[] = {'r', 'o', 'y', 'g', 'b', 'v'};
Lengths lengths = {0};

int32_t try_letters(String_View start, String_View line, char *instruction_data,
                    int length) {
  if (start.count == length) {
    return -1;
  }
  for (int c = 0; c < 6; c++) {
    String_View instructions = sv_from_parts(instruction_data, start.count + 1);
    instruction_data[start.count] = options[c];
    if (instructions_work(instructions, line)) {
      // printf("works: " SV_Fmt "\n", SV_Arg(instructions));
      da_append(&lengths, length);
      return length;
    } else {
      // printf("tried: " SV_Fmt "\n", SV_Arg(instructions));
    }
  }
  for (int c = 0; c < 6; c++) {
    String_View instructions = sv_from_parts(instruction_data, start.count + 1);
    instruction_data[start.count] = options[c];
    int32_t result = try_letters(instructions, line, instruction_data, length);

    if (result > 0) {
      return result;
    }
  }
  return -1;
}

int32_t part1(Input input) {
  for (int i = 0; i < input.count; i++) {
    String_View line = input.items[i];
    char *instruction_data = temp_alloc(line.count);
    String_View empty = {0};
    for (int i = 1; i < input.count; i++) {
      int32_t length = try_letters(empty, line, instruction_data, i);
      if (length > 0) {
        break;
      }
    }
  }
  int sum = 0;
  for (int i = 0; i < lengths.count; i++) {
    sum += lengths.items[i];
  }
  return sum;
}

int32_t part2(Input input) {
  char *line_data = temp_alloc(1000000);
  int l = 0;
  for (int i = 0; i < input.count; i++) {
    for (int j = 0; j < input.items[i].count; j++) {
      line_data[l++] = input.items[i].data[j];
    }
  }
  String_View line = sv_from_parts(line_data, l);
  char *instruction_data = temp_alloc(line.count);
  String_View empty = {0};
  for (int length = 1; length < line.count; length++) {
    for (int j = 0; j < length; j++) {
      instruction_data[j] = '?';
    }

    String_View instructions = sv_from_parts(instruction_data, length);
    for (int i = 0; i < line.count; i++) {
      // printf("tried: " SV_Fmt "\n", SV_Arg(instructions));
      if (line.data[i] != '?' && instruction_data[i % length] != line.data[i]) {
        if (instruction_data[i % length] == '?') {
          instruction_data[i % length] = line.data[i];
        } else {
          break;
        }
      }
    }
    if (instructions_work(instructions, line)) {
      printf("works: " SV_Fmt "\n", SV_Arg(instructions));
      return length;
    }
  }
  return -1;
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
