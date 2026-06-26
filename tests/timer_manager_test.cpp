#include <cassert>
#include <cstdint>
#include "../src/TimerManager.h"

int main() {
  TimerManager timer;
  timer.start(5000, 1000);
  assert(timer.isRunning());
  assert(timer.remainingMs(1000) == 5000);
  assert(timer.remainingMs(3500) == 2500);
  assert(timer.progressPercent(3500) == 50);
  assert(!timer.update(5999));
  assert(timer.update(6000));
  assert(!timer.isRunning());

  // uint32_t subtraction keeps millis() rollover safe.
  timer.start(1000, UINT32_MAX - 499);
  assert(timer.remainingMs(250) == 250);
  assert(timer.update(500));

  timer.start(1000, 42);
  timer.cancel();
  assert(!timer.isRunning());
  assert(timer.remainingMs(100) == 0);
}

