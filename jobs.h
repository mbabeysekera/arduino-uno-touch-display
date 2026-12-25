// Shared data model: the jobs shown on the status board.
#pragma once

#include <Arduino.h>

const uint8_t MAX_JOBS = 8;   // stored; only the first few fit on screen
const uint8_t NAME_LEN = 16;  // longer names are truncated
const uint8_t MSG_LEN = 18;   // longer messages are truncated

// Declared in display order: failures first, finished jobs last.
enum JobState : uint8_t { JOB_FAIL, JOB_RUN, JOB_DONE };

struct Job {
  uint8_t id;  // 1-99, 0 marks a free slot
  JobState state;
  int8_t pct;  // 0-100, or -1 when unknown
  uint32_t elapsed;     // seconds, as reported by the PC
  uint32_t receivedAt;  // millis() when it was reported
  char name[NAME_LEN + 1];
  char msg[MSG_LEN + 1];
};

struct Board {
  Job jobs[MAX_JOBS];
  char clock[6];    // "HH:MM", empty until the PC sends it
  bool linkSeen;    // at least one valid command since boot
  bool linkUp;      // a valid command arrived recently
  uint32_t lastRx;  // millis() of the last valid command
};
