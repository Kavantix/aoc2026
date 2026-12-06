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

typedef Connections Input;

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);
  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }

    Connection connection = {0};
    size_t checkpoint = temp_save();

    connection.id = atoi(temp_sv_to_cstr(sv_chop_by_delim(&line, '-')));
    do {
      String_View to_id_sv = sv_chop_by_delim(&line, ',');
      connection.to_ids[connection.count] = atoi(temp_sv_to_cstr(to_id_sv));
      connection.count += 1;
    } while (line.count > 0);

    temp_rewind(checkpoint);
    da_append(&result, connection);
  }

  return result;
}

void add_id_if_needed(Connection *connection, int id) {
  if (connection->count == 4) {
    for (int i = 0; i < 4; i++) {
      if (connection->to_ids[i] == id) {
        return;
      }
    }
    assert(false && "connection full while inserting");
  }
  connection->to_ids[connection->count] = id;
  connection->count += 1;
}

void remove_id(Connection *connection, int id) {
  for (int i = 0; i < 4; i++) {
    if (connection->to_ids[i] == id) {
      connection->to_ids[i] = connection->to_ids[connection->count - 1];
      connection->to_ids[connection->count - 1] = 0;
      connection->count -= 1;
      break;
    }
  }
}

void print_connection(Connection connection) {
  printf("%d ->", connection.id);
  for (int c = 0; c < connection.count; c++) {
    printf(" %d", connection.to_ids[c]);
  }
  printf("\n");
}

void print_grid(Connection connections[2048]) {}

int32_t part1(Input input) {
  Connection connections[2048] = {0};
  for (int i = 0; i < 2048; i++) {
    connections[i].id = i;
  }
  for (int i = 0; i < input.count; i++) {
    Connection connection = input.items[i];

    for (int c = 0; c < connection.count; c++) {
      int to_id = connection.to_ids[c];
      add_id_if_needed(&connections[connection.id], to_id);
      add_id_if_needed(&connections[to_id], connection.id);
    }
  }

  Numbers corners = {0};
  Numbers new_corners = {0};

  for (int i = 0; i < 2048; i++) {
    Connection connection = connections[i];
    if (connection.count == 2) {
      da_append(&corners, connection.id);
      // print_connection(connection);
    }
  }
  while (corners.count > 1) {
    assert(corners.count == 4);
    for (int c = 0; c < corners.count; c++) {
      Connection corner = connections[corners.items[c]];
      assert(corner.count == 2);
      Connection *c1 = &connections[corner.to_ids[0]];
      Connection *c2 = &connections[corner.to_ids[1]];
      remove_id(c1, corner.id);
      remove_id(c2, corner.id);
      bool found = false;
      for (int i = 0; !found && i < c1->count; i++) {
        for (int j = 0; j < c2->count; j++) {
          if (c1->to_ids[i] == c2->to_ids[j]) {
            found = true;
            bool exists = false;
            for (int k = 0; k < new_corners.count; k++) {
              if (new_corners.items[k] == c1->to_ids[i]) {
                exists = true;
              }
            }
            if (!exists) {
              Connection *nc = &connections[c1->to_ids[i]];
              da_append(&new_corners, nc->id);
              remove_id(nc, c1->id);
              remove_id(nc, c2->id);
              // print_connection(*nc);
            }
            break;
          }
        }
      }
    }
    Numbers old = corners;
    corners = new_corners;
    new_corners = corners;
    new_corners.count = 0;
  }

  assert(corners.count == 1);
  return corners.items[0];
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
