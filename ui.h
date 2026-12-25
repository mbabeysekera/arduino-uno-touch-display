// Status board drawing. Only the parts that changed are repainted.
#pragma once

#include "jobs.h"

// Initialises the display. idle() is called between drawing steps so the
// caller can keep draining the serial port while the screen is being painted.
void uiBegin(void (*idle)());

void uiRender(const Board &board);
