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

void print_grid(int grid[41][41]) {
  for (int y = 0; y < 41; y++) {
    for (int x = 0; x < 41; x++) {
      if (grid[y][x]) {
        printf(" %04d", grid[y][x]);
      } else {
        printf("     ");
      }
    }
    printf("\n");
  }
}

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
  int steps = 0;
  while (corners.count > 1) {
    // printf("Step: %d\n", ++steps);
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

typedef struct {
  int16_t id;
  int16_t from;
  int16_t steps;
} Instruction;

typedef struct {
  Instruction *items;
  int count;
  int capacity;
} Instructions;

Vector part2(Input input) {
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
  Connection *corner;

  for (int i = 0; i < 2048; i++) {
    Connection connection = connections[i];
    if (connection.count == 2) {
      corner = &connections[i];
      // print_connection(connection);
    }
  }

  int grid[41][41] = {0};
  // grid[47][30] = 1;
  // grid[29][59] = 2;
  // grid[56][35] = 3;

  grid[0][0] = corner->id;

  Vector p1 = {-1, -1};
  Vector p2 = {-1, -1};
  Vector p3 = {-1, -1};
  Vector p2026 = {-1, -1};

  Vector position = {0};
  Vector direction = {.x = 1, .y = 0};
  int next = corner->id;
  bool checked_ids[2048] = {0};
  checked_ids[next] = 1;
  int num_checks = 0;
  Numbers done = {0};
  do {
    Vector old_position = position;
    position = vector_add(position, direction);
    if (grid[position.y][position.x]) {
      // printf("Next: %d\n", next);
      direction = vector_rotate_90(direction);
      position = vector_add(old_position, direction);
      for (int i = 0; i < done.count; i++) {
        int id = done.items[i];
        if (id == next) {
          continue;
        }
        Connection connection = connections[id];
        for (int c = 0; c < connection.count; c++) {
          remove_id(&connections[connection.to_ids[c]], connection.id);
        }
      }
      done.items[0] = next;
      done.count = 1;
    }
    Connection *lamp = &connections[next];
    bool found = false;
    for (int i = 0; i < lamp->count; i++) {
      // is edge
      int other_id = lamp->to_ids[i];
      if (checked_ids[other_id]) {
        continue;
      }
      Connection *other = &connections[other_id];
      if (other->count < 4) {
        // printf("%d checked: %d\n", ++num_checks, other_id);
        next = other->id;
        grid[position.y][position.x] = other->id;
        switch (other_id) {
        case 1:
          p1 = position;
          break;
        case 2:
          p2 = position;
          break;
        case 3:
          p3 = position;
          break;
        case 2026:
          p2026 = position;
          break;
        }
        if (p1.x != -1 && p2026.x != -1) {
          goto done;
        }
        da_append(&done, other_id);
        checked_ids[other_id] = true;
        found = true;
        if (other->count == 2) {
          direction = vector_rotate_90(direction);
          // printf("Corner: %d\n", other_id);
        }
        break;
      }
    }
    // for (int c = 0; c < lamp->count; c++) {
    //   remove_id(&connections[lamp->to_ids[c]], lamp->id);
    // }
    if (!found) {
      break;
    }
  } while (1);

done:;
  // for (int y = 0; y < 41; y++) {
  //   for (int x = 0; x < 41; x++) {
  //     switch (grid[y][x]) {
  //     case 1:
  //       p1 = (Vector){x, y};
  //       break;
  //     case 2:
  //       p2 = (Vector){x, y};
  //       break;
  //     case 3:
  //       p3 = (Vector){x, y};
  //       break;
  //     case 2026:
  //       p2026 = (Vector){x, y};
  //       break;
  //     }
  //     // if (grid[y][x] >= 1 && grid[y][x] <= 3) {
  //     //   printf("%d: %d,%d\n", grid[y][x], x, y);
  //     // }
  //   }
  // }
  Vector realp1 = {47, 30};
  Vector realp2 = {29, 59};
  Vector realp3 = {56, 35};
  // Vector p1_2 = vector_sub(p2, p1);
  // Vector realp1_2 = vector_sub(realp2, realp1);
  // printf("1 -> 2: %d,%d\n", p1_2.x, p1_2.y);
  // printf("should: %d,%d\n", realp1_2.x, realp1_2.y);
  // Vector p2_3 = vector_sub(p3, p2);
  // Vector realp2_3 = vector_sub(realp3, realp2);
  // printf("2 -> 3: %d,%d\n", p2_3.x, p2_3.y);
  // printf("should: %d,%d\n", realp2_3.x, realp2_3.y);
  // Vector p1_3 = vector_sub(p3, p1);
  // Vector realp1_3 = vector_sub(realp3, realp1);
  // printf("1 -> 3: %d,%d\n", p1_3.x, p1_3.y);
  // printf("should: %d,%d\n", realp1_3.x, realp1_3.y);

  Vector diff = vector_sub(realp1, p1);
  // Vector checkp2 = vector_add(p2, diff);
  // // printf("checkp2: %d,%d\n", checkp2.x, checkp2.y);
  // assert(checkp2.x == realp2.x && checkp2.y == realp2.y);
  Vector real2026 = vector_add(p2026, diff);
  // printf("Answer: 2026 is at %d,%d\n", real2026.x, real2026.y);
  return real2026;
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
  uint32_t part1Result = part1(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 1 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 1 answer: %d\n", part1Result);
  printf("---------------------------------\n");

  Stopwatch_start(&stopwatch);
  Vector part2Result = part2(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 2 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 2 answer: 2026 is at %d,%d\n", part2Result.x, part2Result.y);
  printf("---------------------------------\n");

  // Let it leak os cleans up anyway ;)
  return 0;
}
