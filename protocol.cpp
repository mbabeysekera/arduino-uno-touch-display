#include "protocol.h"

namespace {

// Each parser advances p past what it consumed and returns false on bad input.

bool literal(const char *&p, PGM_P text) {
  size_t length = strlen_P(text);
  if (strncmp_P(p, text, length) != 0) return false;
  p += length;
  return true;
}

bool number(const char *&p, uint32_t max, uint32_t &out) {
  if (!isDigit(*p)) return false;
  uint32_t value = 0;
  while (isDigit(*p)) {
    uint8_t digit = *p++ - '0';
    if (value > (max - digit) / 10) return false;
    value = value * 10 + digit;
  }
  out = value;
  return true;
}

// A double-quoted string, truncated to fit size - 1 characters.
bool quoted(const char *&p, char *out, size_t size) {
  if (*p++ != '"') return false;
  size_t used = 0;
  while (*p != '"') {
    if (*p < ' ' || *p > '~') return false;
    if (used + 1 < size) out[used++] = *p;
    p++;
  }
  p++;
  out[used] = '\0';
  return true;
}

bool comma(const char *&p) { return *p++ == ','; }

Job *findJob(Board &board, uint8_t id) {
  for (Job &job : board.jobs) {
    if (job.id == id) return &job;
  }
  return nullptr;
}

// AT+TASK=<id>,"<name>",<RUN|DONE|FAIL>,<pct>,<elapsed>,"<msg>"
const __FlashStringHelper *setTask(const char *p, Board &board) {
  Job job;
  uint32_t id, pct;

  if (!number(p, 99, id) || id == 0 || !comma(p)) return F("id");
  if (!quoted(p, job.name, sizeof(job.name)) || !job.name[0] || !comma(p)) {
    return F("name");
  }

  if (literal(p, PSTR("RUN"))) job.state = JOB_RUN;
  else if (literal(p, PSTR("DONE"))) job.state = JOB_DONE;
  else if (literal(p, PSTR("FAIL"))) job.state = JOB_FAIL;
  else return F("state");
  if (!comma(p)) return F("state");

  if (literal(p, PSTR("-1"))) job.pct = -1;
  else if (number(p, 100, pct)) job.pct = pct;
  else return F("pct");
  if (!comma(p)) return F("pct");

  if (!number(p, 0xFFFFFFFFUL, job.elapsed) || !comma(p)) return F("elapsed");
  if (!quoted(p, job.msg, sizeof(job.msg)) || *p) return F("msg");

  Job *slot = findJob(board, id);
  if (!slot) slot = findJob(board, 0);
  if (!slot) return F("full");

  job.id = id;
  job.receivedAt = millis();
  *slot = job;
  return nullptr;
}

const __FlashStringHelper *deleteTask(const char *p, Board &board) {
  uint32_t id;
  if (!number(p, 99, id) || id == 0 || *p) return F("id");
  Job *job = findJob(board, id);
  if (!job) return F("unknown id");
  job->id = 0;
  return nullptr;
}

// AT+TIME="HH:MM"
const __FlashStringHelper *setClock(const char *p, Board &board) {
  char text[7];  // one spare character so that over-long input is detected
  if (!quoted(p, text, sizeof(text)) || *p || strlen(text) != 5 ||
      !isDigit(text[0]) || !isDigit(text[1]) || text[2] != ':' ||
      !isDigit(text[3]) || !isDigit(text[4])) {
    return F("time");
  }
  memcpy(board.clock, text, sizeof(board.clock));
  return nullptr;
}

}  // namespace

const __FlashStringHelper *handleCommand(const char *line, Board &board) {
  const char *p = line;

  if (strcmp_P(p, PSTR("AT")) == 0) return nullptr;
  if (strcmp_P(p, PSTR("AT+VER?")) == 0) {
    Serial.println(F("+VER:1"));
    return nullptr;
  }
  if (strcmp_P(p, PSTR("AT+CLR")) == 0) {
    for (Job &job : board.jobs) job.id = 0;
    return nullptr;
  }
  if (literal(p, PSTR("AT+TASK="))) return setTask(p, board);
  if (literal(p, PSTR("AT+DEL="))) return deleteTask(p, board);
  if (literal(p, PSTR("AT+TIME="))) return setClock(p, board);

  return F("unknown command");
}
