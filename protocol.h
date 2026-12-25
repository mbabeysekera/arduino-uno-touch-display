// AT command handling. See docs/protocol.md.
#pragma once

#include "jobs.h"

// Executes one command line against the board. Returns nullptr on success,
// otherwise a short reason for the failure.
const __FlashStringHelper *handleCommand(const char *line, Board &board);
