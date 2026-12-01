#include "stopwatch.h"
#include <stdint.h>
#include <time.h>

void Stopwatch_start(Stopwatch *stopwatch) {
  clock_gettime(CLOCK_MONOTONIC_RAW, &stopwatch->start);
  stopwatch->end.tv_sec = 0;
}

bool Stopwatch_isRunning(Stopwatch *stopwatch) {
  return stopwatch->start.tv_sec != 0 && stopwatch->end.tv_sec == 0;
}

void Stopwatch_stop(Stopwatch *stopwatch) {
  clock_gettime(CLOCK_MONOTONIC_RAW, &stopwatch->end);
}

uint64_t Stopwatch_nanosElapsed(Stopwatch *stopwatch) {
  struct timespec end = stopwatch->end;
  if (stopwatch->end.tv_sec == 0) {
    clock_gettime(CLOCK_MONOTONIC_RAW, &end);
  }
  uint64_t diffsec = end.tv_sec - stopwatch->start.tv_sec;
  return diffsec * 1000000000 + (end.tv_nsec - stopwatch->start.tv_nsec);
}

double Stopwatch_floatMillisElapsed(Stopwatch *stopwatch) {
  uint64_t duration = Stopwatch_nanosElapsed(stopwatch);
  uint64_t millis = duration / 1000000;
  double nanos = (double)(duration % 1000000);
  return (double)millis + nanos / 1000000;
}
