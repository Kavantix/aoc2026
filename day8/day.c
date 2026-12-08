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

// typedef NameToInstructionMap *Input;

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);

  String_View seed_line = sv_chop_by_delim(&fileContent, '\n');
  sv_chop_by_delim(&seed_line, ':');
  String_View start_line = sv_chop_by_delim(&fileContent, '\n');
  sv_chop_by_delim(&start_line, ':');
  String_View length_line = sv_chop_by_delim(&fileContent, '\n');
  sv_chop_by_delim(&length_line, ':');

  result.seed = sv_trim(seed_line);
  result.start = atoi(temp_sv_to_cstr(start_line));
  result.length = atoi(temp_sv_to_cstr(length_line));

  return result;
}

String_View part1(Input input) {
  int64_t steps = 0;
  int64_t size = input.seed.count;
  while (size < input.start + input.length) {
    size += ++steps;
  }
  StringBuffer buffer = {0};
  int64_t to_generate = steps * 2 - 1;
  da_resize(&buffer, to_generate);
  String_View sv = {.count = to_generate, .data = buffer.items};
  for (int i = 0; i < input.seed.count; i++) {
    buffer.items[i] = input.seed.data[i];
  }
  buffer.count = input.seed.count;
  int step = 1;
  while (buffer.count < to_generate) {
    for (int i = 0; i < step; i++) {
      int index = step * 2 - 2 - i;
      da_append(&buffer, buffer.items[index]);
      if (buffer.count == to_generate) {
        break;
      }
    }
    step += 1;
  }
  StringBuffer output = {0};
  assert(input.length < steps);
  {
    int64_t start_step = 0;
    int64_t start_offset = 0;
    int64_t start_size = 0;
    int64_t steps = 0;
    int64_t size = input.seed.count;
    while (size < input.start + input.length) {
      // printf("Size: %d\n", size);
      size += ++steps;
      if (size > input.start && start_step == 0) {
        int64_t old_size = size - steps;
        start_size = old_size;
        int64_t needed_values_from_start = old_size - input.start + 1;
        start_step = steps - 1;
        start_offset = start_step - needed_values_from_start;
        // printf("%lld (%lld) %lld\n", start_step, old_size, start_offset);
      }
    }
    int skipped = 0;
    for (int step = start_step; step <= steps; step++) {
      for (int i = 0; i < step; i++) {
        // printf("S: %d\n", start_size++);
        if (skipped < start_offset) {
          skipped += 1;
          continue;
        }
        int index = step * 2 - 2 - i;
        // printf("Index: %d\n", index);
        da_append(&output, buffer.items[index]);
        if (output.count == input.length) {
          break;
        }
      }
      if (output.count == input.length) {
        break;
      }
    }
    // printf("Needs %d to %d\n", start_step, steps);
  }
  // printf("Need %d steps\n", steps);
  // printf("Sequence: " SV_Fmt "\n", SV_Arg(sv));
  return (String_View){.count = input.length, .data = output.items}; //
}

#define log_time(stopwatch, i)                                                 \
  do {                                                                         \
    Stopwatch_stop(&stopwatch);                                                \
    printf("Step %d computed in %.3f µs:\n", ++i,                              \
           Stopwatch_floatMicrosElapsed(&stopwatch));                          \
    Stopwatch_start(&stopwatch);                                               \
  } while (0);

String_View part2(Input input) {
  input.start += 100000000000000;
  return part1(input); //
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

  Stopwatch stopwatch = {0};

  Stopwatch_start(&stopwatch);
  String_View part1Result = part1(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 1 answer: " SV_Fmt "\n", SV_Arg(part1Result));
  printf("---------------------------------\n");

  Stopwatch_start(&stopwatch);
  String_View part2Result = part2(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 2 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 2 answer: " SV_Fmt "\n", SV_Arg(part2Result));
  printf("---------------------------------\n");

  // Let it leak os cleans up anyway ;)
  return 0;
}
