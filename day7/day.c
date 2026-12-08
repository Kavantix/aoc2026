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

typedef Instructions Input;

Input parseInput(String_View fileContent) {
  Input result = {0};

  fileContent = sv_trim(fileContent);

  String_View at = {.count = 2, "at"};
  String_View between = {.count = 7, "between"};

  while (fileContent.count > 0) {
    String_View line = sv_chop_by_delim(&fileContent, '\n');
    if (line.count == 0) {
      continue;
    }
    Instruction instruction = {0};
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

    // if (shgeti(result, instruction.name.data) != -1) {
    //   printf("duplicate: %s (%d)\n", instruction.name.data,
    //   instruction.type); Instruction other = shget(result,
    //   instruction.name.data); printf("other: %s (%d)\n", other.name.data,
    //   other.type);
    // }
    // // assert(shgeti(result, instruction.name.data) == -1);
    // shput(result, instruction.name.data, instruction);
    da_append(&result, instruction);
  }

  return result;
}

Vector part1(Input _input) {
  NameToInstructionMap *input = NULL;
  for (int i = 0; i < _input.count; i++) {
    shput(input, _input.items[i].name.data, _input.items[i]);
  }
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
  int previous_count = -1;
  while (unresolved_instructions.count > 0) {
    // printf("Left: %d\n", unresolved_instructions.count);
    // if (shgeti(positions, "SHOVEL") != -1) {
    //   break;
    // }
    if (previous_count == unresolved_instructions.count) {
      break;
    }
    previous_count = unresolved_instructions.count;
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

  // printf("Unresolved: \n");
  // for (int i = 0; i < unresolved_instructions.count; i++) {
  //   printf("%s\n", unresolved_instructions.items[i].name.data);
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

void print_instruction(Instruction instruction) {
  printf("%s is ", instruction.name.data);
  switch (instruction.type) {
  case POSITION:
    printf("at %d,%d", instruction.vector.x, instruction.vector.y);
    break;
  case OFFSET:
    printf("%d,%d from %s", instruction.vector.x, instruction.vector.y,
           instruction.name1.data);
    break;
  case BETWEEN:
    printf("between %s and %s", instruction.name1.data, instruction.name2.data);
    break;
  }
  printf("\n");
}

void print_expression(Expression *expr) {
  switch (expr->type) {
  case PLUS:
    printf("(");
    print_expression(expr->value.as_binary.lhs);
    printf(" + ");
    print_expression(expr->value.as_binary.rhs);
    printf(")");
    break;
  case MINUS:
    printf("(");
    print_expression(expr->value.as_binary.lhs);
    printf(" - ");
    print_expression(expr->value.as_binary.rhs);
    printf(")");
    break;
  case DIV2:
    printf("(");
    print_expression(expr->value.as_binary.lhs);
    printf(" / 2");
    printf(")");
    break;
  case VECTOR:
    printf("%d, %d", expr->value.as_vector.x, expr->value.as_vector.y);
    break;
  case VARIABLE:
    printf(SV_Fmt, SV_Arg(expr->value.as_var));
    break;
  }
}

void print_equation(Equation equation) {
  print_expression(equation.lhs);
  printf(" = ");
  print_expression(equation.rhs);
  printf("\n");
}

Expression *alloc_vector_expr(Vector vector) {
  Expression *result = temp_alloc(sizeof(Expression));
  result->type = VECTOR;
  result->value.as_vector = vector;
  return result;
}

Expression *alloc_var_expr(String_View name) {
  Expression *result = temp_alloc(sizeof(Expression));
  result->type = VARIABLE;
  result->value.as_var = name;
  return result;
}

Expression *alloc_binary_expr(ExpressionType type, Expression *lhs,
                              Expression *rhs) {
  Expression *result = temp_alloc(sizeof(Expression));
  result->type = type;
  result->value.as_binary.lhs = lhs;
  result->value.as_binary.rhs = rhs;
  return result;
}

Equation instruction_as_equation(Instruction instruction) {
  Equation result = {0};
  switch (instruction.type) {
  case POSITION:
    result.lhs = alloc_var_expr(instruction.name);
    result.rhs = alloc_vector_expr(instruction.vector);
    break;
  case OFFSET:
    result.lhs = alloc_var_expr(instruction.name);
    result.rhs = alloc_binary_expr(PLUS, alloc_var_expr(instruction.name1),
                                   alloc_vector_expr(instruction.vector));
    break;
  case BETWEEN:
    result.lhs = alloc_var_expr(instruction.name);
    Expression *name1 = alloc_var_expr(instruction.name1);
    Expression *name2 = alloc_var_expr(instruction.name2);
    result.rhs = alloc_binary_expr(
        PLUS, name1,
        alloc_binary_expr(DIV2, alloc_binary_expr(MINUS, name2, name1), NULL));
    if (instruction.name2.data[0] == 'X') {
      printf("Equation with X:\n");
      print_instruction(instruction);
      print_equation(result);
    }
    break;
  }
  return result;
}

void expression_substitute(Expression **expr, String_View var,
                           Expression *sub) {
  switch ((*expr)->type) {
  case VARIABLE:
    if (sv_eq((*expr)->value.as_var, var)) {
      // printf("Substitute:\n");
      // print_expression(*expr);
      // printf(" for ");
      // print_expression(sub);
      // printf("\n");
      *expr = sub;
    }
    break;
  case VECTOR:
    break;
  case PLUS:
  case MINUS:
    expression_substitute(&(*expr)->value.as_binary.lhs, var, sub);
    expression_substitute(&(*expr)->value.as_binary.rhs, var, sub);
  case DIV2:
    expression_substitute(&(*expr)->value.as_binary.lhs, var, sub);
  }
}

void equation_substitute(Equation *equation, String_View var, Expression *sub) {
  expression_substitute(&equation->lhs, var, sub);
  expression_substitute(&equation->rhs, var, sub);
}

void expression_simplify(Expression *expression) {
  switch (expression->type) {
  case VECTOR:
  case VARIABLE:
    break;
  case DIV2: {
    Expression *lhs = expression->value.as_binary.lhs;
    if (lhs->type == VECTOR) {
      // Let it leak :P
      *expression = *lhs;
      expression->value.as_vector = vector_div(lhs->value.as_vector, 2);
    } else {
      expression_simplify(expression->value.as_binary.lhs);
    }
  } break;
  case PLUS:
  case MINUS: {
    Expression *lhs = expression->value.as_binary.lhs;
    Expression *rhs = expression->value.as_binary.rhs;
    if (lhs->type == VECTOR && rhs->type == VECTOR) {
      if (expression->type == PLUS) {
        // Let it leak :P
        expression->type = VECTOR;
        expression->value.as_vector =
            vector_add(lhs->value.as_vector, rhs->value.as_vector);
      } else {
        // Let it leak :P
        expression->type = VECTOR;
        expression->value.as_vector =
            vector_sub(lhs->value.as_vector, rhs->value.as_vector);
      }
    } else {
      expression_simplify(expression->value.as_binary.lhs);
      expression_simplify(expression->value.as_binary.rhs);
    }
  } break;
  }
}

bool equation_solve(Equation *equation) {
  if (equation->solved) {
    return false;
  }
  switch (equation->lhs->type) {
  case PLUS:
  case MINUS:
  case DIV2:
    expression_simplify(equation->lhs);
  case VECTOR:
  case VARIABLE:
    break;
  }
  switch (equation->rhs->type) {
  case PLUS:
  case MINUS:
  case DIV2:
    expression_simplify(equation->lhs);
  case VECTOR:
  case VARIABLE:
    break;
  }
  expression_simplify(equation->rhs);
  if (equation->lhs->type == VECTOR && equation->rhs->type != VECTOR) {
    Expression *lhs = equation->lhs;
    equation->lhs = equation->rhs;
    equation->rhs = lhs;
  }
  if (equation->rhs->type == VECTOR && equation->lhs->type == PLUS) {
    Expression *lhs = equation->lhs->value.as_binary.lhs;
    Expression *rhs = equation->lhs->value.as_binary.rhs;
    if (lhs->type == VARIABLE && rhs->type == VARIABLE &&
        sv_eq(lhs->value.as_var, rhs->value.as_var)) {
      Expression *vector = equation->rhs;
      equation->rhs = equation->lhs;
      equation->lhs = lhs;
      equation->rhs->type = DIV2;
      equation->rhs->value.as_binary.lhs = vector;
      expression_simplify(equation->rhs);
    } else if (lhs->type == VECTOR) {
      Expression *vector1 = equation->rhs;
      Expression *vector2 = lhs;
      // vector2 + rhs = vector1
      // rhs = vector1 - vector2
      equation->rhs = equation->lhs;
      equation->lhs = rhs;
      equation->rhs->type = MINUS;
      equation->rhs->value.as_binary.lhs = vector1;
      equation->rhs->value.as_binary.lhs = vector2;
    } else if (rhs->type == VECTOR) {
      Expression *vector1 = equation->rhs;
      Expression *vector2 = rhs;
      // vector2 + lhs = vector1
      // lhs = vector1 - vector2
      equation->rhs = equation->lhs;
      equation->lhs = lhs;
      equation->rhs->type = MINUS;
      equation->rhs->value.as_binary.lhs = vector1;
      equation->rhs->value.as_binary.lhs = vector2;
    }
  }
  if (equation->lhs->type == VARIABLE && equation->rhs->type == VECTOR) {
    equation->solved = true;
    return true;
  }
  if (equation->rhs->type == VARIABLE && equation->lhs->type == VECTOR) {
    Expression *lhs = equation->lhs;
    equation->lhs = equation->rhs;
    equation->rhs = lhs;
    equation->solved = true;
    return true;
  }
  return false;
}

Vector part2(Input input) {
  Vector result = {0};
  String_View x = {.count = 1, .data = "X"};

  Equations solved_equations = {0};
  Equations equations = {0};
  for (int i = 0; i < input.count; i++) {
    Equation equation = instruction_as_equation(input.items[i]);
    if (equation_solve(&equation)) {
      da_append(&solved_equations, equation);
    }
    da_append(&equations, equation);
  }
  String_View to_print = sv_from_cstr("");
  for (int i = 0; i < solved_equations.count; i++) {
    Equation solved = solved_equations.items[i];
    assert(solved.lhs->type == VARIABLE && solved.rhs->type == VECTOR);
    for (int j = 0; j < equations.count; j++) {
      equation_substitute(&equations.items[j], solved.lhs->value.as_var,
                          solved.rhs);
      if (equations.items[j].lhs->type == VARIABLE &&
          sv_eq(equations.items[j].lhs->value.as_var, to_print)) {
        print_equation(equations.items[j]);
      }
      if (equation_solve(&equations.items[j])) {
        Equation equation = equations.items[j];
        assert(equation.lhs->type == VARIABLE && equation.rhs->type == VECTOR);
        if (sv_eq(equation.lhs->value.as_var, x)) {
          printf("Found: %d, %d", equation.rhs->value.as_vector.x,
                 equation.rhs->value.as_vector.y);
        }
        da_append(&solved_equations, equation);
      }
    }
  }

  printf("------------------------------\n");
  printf("------------------------------\n");
  printf("------------------------------\n");
  printf("Unsolved equations: \n");
  for (int i = 0; i < equations.count; i++) {
    Equation equation = equations.items[i];
    if (!equation.solved) {
      print_equation(equation);
    }
  }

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
  Vector part2Result = part2(input);
  Stopwatch_stop(&stopwatch);
  printf("Part 2 computed in %.3f µs:\n",
         Stopwatch_floatMicrosElapsed(&stopwatch));
  printf("---------------------------------\n");
  printf("Part 2 answer: %d,%d\n", part2Result.x, part2Result.y);
  printf("---------------------------------\n");

  // Let it leak os cleans up anyway ;)
  return 0;
}
