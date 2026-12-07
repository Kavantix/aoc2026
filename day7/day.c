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

typedef NameToInstructionMap *Input;

Input parseInput(String_View fileContent) {
  Input result = NULL;

  fileContent = sv_trim(fileContent);

  String_View at = {.count = 2, "at"};
  String_View between = {.count = 7, "between"};

  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }
    Instruction instruction;
    String_View namepart = sv_chop_by_delim(&line, ' ');
    instruction.name = (String_View){.count = namepart.count,
                                     .data = temp_sv_to_cstr(namepart)};

    sv_chop_by_delim(&line, ' '); // skip 'is'

    String_View type = sv_chop_by_delim(&line, ' ');
    if (sv_starts_with(type, at)) {
      instruction.type = POSITION;
      String_View svx = sv_chop_by_delim(&line, ',');
      size_t checkpoint = temp_save();
      instruction.vector.y = atoi(temp_sv_to_cstr(line));
      instruction.vector.x = atoi(temp_sv_to_cstr(svx));
      temp_rewind(checkpoint);
    } else if (sv_starts_with(type, between)) {
      instruction.type = BETWEEN;
      String_View namepart = sv_chop_by_delim(&line, ' ');
      instruction.name1 = (String_View){.count = namepart.count,
                                        .data = temp_sv_to_cstr(namepart)};

      sv_chop_by_delim(&line, ' '); // skip 'and'

      namepart = sv_chop_by_delim(&line, ' ');
      instruction.name2 = (String_View){.count = namepart.count,
                                        .data = temp_sv_to_cstr(namepart)};
    } else {
      instruction.type = OFFSET;
      String_View svx = sv_chop_by_delim(&type, ',');
      size_t checkpoint = temp_save();
      instruction.vector.x = atoi(temp_sv_to_cstr(svx));
      instruction.vector.y = atoi(temp_sv_to_cstr(type));
      temp_rewind(checkpoint);

      sv_chop_by_delim(&line, ' '); // skip 'from'

      String_View namepart = sv_chop_by_delim(&line, ' ');
      instruction.name1 = (String_View){.count = namepart.count,
                                        .data = temp_sv_to_cstr(namepart)};
    }

    shput(result, instruction.name.data, instruction);
  }

  return result;
}

Vector part1(Input input) {
  Instruction shovel_instruction = shget(input, "SHOVEL");
  PositionMap *positions = NULL;
  Instructions unresolved_instructions = {0};
  for (int i = 0; i < shlen(input); i++) {
    Instruction instruction = input[i].value;
    if (instruction.type == POSITION) {
      shput(positions, instruction.name.data, instruction.vector);
    } else {
      int from_index1 = shgeti(input, instruction.name1.data);
      if (from_index1 == -1) {
        // printf("Skipping %s\n", instruction.name.data);
        continue;
      }
      if (instruction.type == BETWEEN) {
        int from_index2 = shgeti(input, instruction.name2.data);
        if (from_index2 == -1) {
          // printf("Skipping %s\n", instruction.name.data);
          continue;
        }
      }
      da_append(&unresolved_instructions, instruction);
    }
  }
  while (unresolved_instructions.count > 0) {
    // printf("Left: %d\n", unresolved_instructions.count);
    if (shgeti(positions, "SHOVEL") != -1) {
      break;
    }
    for (int i = unresolved_instructions.count - 1;
         i < unresolved_instructions.count && i >= 0; i--) {
      Instruction instruction = unresolved_instructions.items[i];
      if (instruction.type == OFFSET) {
        int from_index = shgeti(positions, instruction.name1.data);
        if (from_index == -1) {
          continue;
        }
        Vector position =
            vector_add(positions[from_index].value, instruction.vector);
        shput(positions, instruction.name.data, position);
      } else {
        if (instruction.type != BETWEEN) {
          printf("type: %d %d,%d\n", instruction.type, instruction.vector.x,
                 instruction.vector.y);
        }
        assert(instruction.type == BETWEEN);
        int from_index1 = shgeti(positions, instruction.name1.data);
        if (from_index1 == -1) {
          continue;
        }
        int from_index2 = shgeti(positions, instruction.name2.data);
        if (from_index2 == -1) {
          continue;
        }
        Vector v1_2 = vector_sub(positions[from_index2].value,
                                 positions[from_index1].value);
        Vector halfv1_2 = vector_div(v1_2, 2);
        Vector position = vector_add(positions[from_index1].value, halfv1_2);
        shput(positions, instruction.name.data, position);
      }

      unresolved_instructions.count -= 1;
      if (unresolved_instructions.count > 0) {
        unresolved_instructions.items[i] =
            unresolved_instructions.items[unresolved_instructions.count];
      }
    }
  }
  // for (int i = 0; i < shlen(input); i++) {
  //   Instruction instruction = input[i].value;
  //   if (instruction.type == OFFSET) {
  //     int from_index = shgeti(positions, instruction.name1.data);
  //     if (from_index == -1) {
  //       continue;
  //     }
  //     Vector position =
  //         vector_add(positions[from_index].value, instruction.vector);
  //     shput(positions, instruction.name.data, position);
  //   }
  // }

  return shget(positions, "SHOVEL");
}

#define log_time(stopwatch, i)                                                 \
  do {                                                                         \
    Stopwatch_stop(&stopwatch);                                                \
    printf("Step %d computed in %.3f µs:\n", ++i,                              \
           Stopwatch_floatMicrosElapsed(&stopwatch));                          \
    Stopwatch_start(&stopwatch);                                               \
  } while (0);

int32_t part2(Input input) {
  return -1; //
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
  Vector part1Result = part1(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 1 answer: %d,%d\n", part1Result.x, part1Result.y);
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
