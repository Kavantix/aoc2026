#ifndef STOPWATCH_H
#define STOPWATCH_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

typedef struct {
  struct timespec start;
  struct timespec end;
} Stopwatch;

void Stopwatch_start(Stopwatch *stopwatch);

bool Stopwatch_isRunning(Stopwatch *stopwatch);

void Stopwatch_stop(Stopwatch *stopwatch);

uint64_t Stopwatch_nanosElapsed(Stopwatch *stopwatch);

double Stopwatch_floatMillisElapsed(Stopwatch *stopwatch);

#endif // STOPWATCH_H
