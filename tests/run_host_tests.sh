#!/bin/sh
set -eu
c++ -std=c++17 -Wall -Wextra -Werror \
  tests/timer_manager_test.cpp src/TimerManager.cpp \
  -o /tmp/stackchan_timer_test
/tmp/stackchan_timer_test
echo "Host logic tests passed."

