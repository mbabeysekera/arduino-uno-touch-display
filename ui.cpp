#include "ui.h"

#include <MCUFRIEND_kbv.h>

namespace {

// RGB565 colours
const uint16_t BLACK = 0x0000;
const uint16_t WHITE = 0xFFFF;
const uint16_t GREY = 0x8410;
const uint16_t DARK = 0x2104;
const uint16_t RED = 0xF800;
const uint16_t GREEN = 0x07E0;
const uint16_t BLUE = 0x34BF;

// Portrait, with the Uno's USB port at the bottom so the cable hangs down.
// Use 2 instead if the picture is upside down on your shield.
const uint8_t ROTATION = 0;

// Layout for 240x320 portrait, using text size 2 (12x16 per character).
const int16_t SCREEN_W = 240;
const int16_t CHAR_W = 12;
const uint8_t ROWS = 4;
const int16_t HEADER_H = 24;
const int16_t ROW_H = 68;
const int16_t FOOTER_Y = HEADER_H + ROWS * ROW_H;
const int16_t FOOTER_H = 24;
const int16_t TEXT_X = 12;
const int16_t BAR_W = SCREEN_W - TEXT_X - 8;

// What is currently painted in a row, used to skip unchanged parts.
struct RowView {
  uint8_t id;  // 0 = empty row
  JobState state;
  int8_t pct;
  uint32_t elapsed;
  char name[NAME_LEN + 1];
  char msg[MSG_LEN + 1];
};

MCUFRIEND_kbv tft;
void (*idleHook)();

RowView shown[ROWS];
char shownHeader[20];
char shownFooter[20];
uint16_t shownFooterColor;
bool shownEmptyNotice;

// Filled in thin strips so that idle() runs often enough.
void fill(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  while (h > 0) {
    int16_t strip = h < 8 ? h : 8;
    tft.fillRect(x, y, w, strip, color);
    y += strip;
    h -= strip;
    idleHook();
  }
}

// Draws text padded with spaces to a fixed width, overwriting what was there.
void field(int16_t x, int16_t y, const char *text, uint8_t width,
           uint16_t color, uint16_t background = BLACK) {
  for (uint8_t i = 0; i < width; i++) {
    char c = *text ? *text++ : ' ';
    tft.drawChar(x + i * CHAR_W, y, c, color, background, 2);
    idleHook();
  }
}

uint16_t stateColor(JobState state) {
  if (state == JOB_FAIL) return RED;
  return state == JOB_RUN ? BLUE : GREEN;
}

void formatElapsed(uint32_t seconds, char *out, size_t size) {
  if (seconds < 60) {
    snprintf_P(out, size, PSTR("%5us"), (unsigned)seconds);
  } else if (seconds < 3600) {
    snprintf_P(out, size, PSTR("%2um%02u"), (unsigned)(seconds / 60),
               (unsigned)(seconds % 60));
  } else if (seconds < 100UL * 3600) {
    snprintf_P(out, size, PSTR("%2uh%02u"), (unsigned)(seconds / 3600),
               (unsigned)(seconds / 60 % 60));
  } else {
    strncpy_P(out, PSTR("  99h+"), size);
  }
}

// Running jobs keep counting while the link is up and freeze when it drops.
uint32_t elapsedNow(const Job &job, const Board &board) {
  if (job.state != JOB_RUN) return job.elapsed;
  uint32_t until = board.linkUp ? millis() : board.lastRx;
  return job.elapsed + (until - job.receivedAt) / 1000;
}

void drawRow(uint8_t row, const Job *job, uint32_t elapsed) {
  RowView &view = shown[row];
  int16_t y = HEADER_H + row * ROW_H;

  if (!job) {
    if (view.id) {
      fill(0, y, SCREEN_W, ROW_H, BLACK);
      view.id = 0;
    }
    return;
  }

  bool fresh = view.id != job->id;
  if (fresh) fill(0, y, SCREEN_W, ROW_H, BLACK);
  bool stateChanged = fresh || view.state != job->state;
  uint16_t color = stateColor(job->state);
  char text[12];

  if (stateChanged) fill(0, y + 2, 6, ROW_H - 4, color);

  if (fresh || strcmp(view.name, job->name) != 0) {
    field(TEXT_X, y + 6, job->name, NAME_LEN, WHITE);
  }

  if (stateChanged || view.pct != job->pct) {
    if (job->state == JOB_FAIL) {
      strcpy_P(text, PSTR("FAIL"));
    } else if (job->state == JOB_DONE) {
      strcpy_P(text, PSTR("DONE"));
    } else if (job->pct < 0) {
      strcpy_P(text, PSTR("RUN"));
    } else {
      snprintf_P(text, sizeof(text), PSTR("RUN %3d%%"), job->pct);
    }
    field(TEXT_X, y + 25, text, 8, color);

    // Progress bar, hidden when the percentage is unknown.
    int16_t done = job->pct > 0 ? (int32_t)BAR_W * job->pct / 100 : 0;
    fill(TEXT_X, y + 61, done, 5, color);
    fill(TEXT_X + done, y + 61, BAR_W - done, 5, job->pct < 0 ? BLACK : DARK);
  }

  if (fresh || strcmp(view.msg, job->msg) != 0) {
    field(TEXT_X, y + 44, job->msg, MSG_LEN, GREY);
  }

  if (fresh || view.elapsed != elapsed) {
    formatElapsed(elapsed, text, sizeof(text));
    field(SCREEN_W - 8 - 6 * CHAR_W, y + 25, text, 6, GREY);
  }

  view.id = job->id;
  view.state = job->state;
  view.pct = job->pct;
  view.elapsed = elapsed;
  strcpy(view.name, job->name);
  strcpy(view.msg, job->msg);
}

void drawHeader(const Board &board, uint8_t running, uint8_t failed) {
  char text[sizeof(shownHeader)];
  char counts[15];
  snprintf_P(counts, sizeof(counts), PSTR("%u run %u fail"), running, failed);
  snprintf_P(text, sizeof(text), PSTR("%-14s%5s"), counts, board.clock);
  if (strcmp(text, shownHeader) == 0) return;
  strcpy(shownHeader, text);
  field(6, 4, text, 19, WHITE, DARK);
}

void drawFooter(const Board &board, uint8_t hidden) {
  char more[10] = "";
  if (hidden) snprintf_P(more, sizeof(more), PSTR("+%u more"), hidden);

  PGM_P link = board.linkUp     ? PSTR("link OK")
               : board.linkSeen ? PSTR("NO LINK")
                                : PSTR("waiting");
  char text[sizeof(shownFooter)];
  snprintf_P(text, sizeof(text), PSTR("%-12s%7S"), more, link);

  // A lost link turns the whole footer red so stale data is obvious.
  uint16_t background = board.linkSeen && !board.linkUp ? RED : BLACK;
  if (background != shownFooterColor) {
    fill(0, FOOTER_Y, SCREEN_W, FOOTER_H, background);
    shownFooterColor = background;
  } else if (strcmp(text, shownFooter) == 0) {
    return;
  }
  strcpy(shownFooter, text);
  field(6, FOOTER_Y + 4, text, 19, background == RED ? WHITE : GREY, background);
}

}  // namespace

void uiBegin(void (*idle)()) {
  idleHook = idle;

  uint16_t id = tft.readID();
  // Some shields cannot be read back. ILI9341 is the usual 2.4" controller.
  if (id == 0x0000 || id == 0xFFFF || id == 0xD3D3) id = 0x9341;

  tft.begin(id);
  tft.setRotation(ROTATION);
  tft.fillScreen(BLACK);
  tft.fillRect(0, 0, SCREEN_W, HEADER_H, DARK);
  shownFooterColor = BLACK;
}

void uiRender(const Board &board) {
  // Pick the jobs to show: by state, then by id so rows stay put.
  const Job *visible[ROWS] = {};
  uint8_t count = 0, running = 0, failed = 0;

  for (const Job &job : board.jobs) {
    if (!job.id) continue;
    count++;
    if (job.state == JOB_RUN) running++;
    if (job.state == JOB_FAIL) failed++;

    const Job *candidate = &job;
    for (uint8_t i = 0; i < ROWS && candidate; i++) {
      const Job *other = visible[i];
      if (!other || candidate->state < other->state ||
          (candidate->state == other->state && candidate->id < other->id)) {
        visible[i] = candidate;
        candidate = other;
      }
    }
  }

  drawHeader(board, running, failed);

  if (shownEmptyNotice && count) {
    fill(0, HEADER_H, SCREEN_W, ROW_H, BLACK);
    shownEmptyNotice = false;
  }

  for (uint8_t row = 0; row < ROWS; row++) {
    const Job *job = visible[row];
    drawRow(row, job, job ? elapsedNow(*job, board) : 0);
  }

  if (!shownEmptyNotice && !count) {
    field(TEXT_X, HEADER_H + 16, "No jobs", 7, GREY);
    shownEmptyNotice = true;
  }

  drawFooter(board, count > ROWS ? count - ROWS : 0);
}
