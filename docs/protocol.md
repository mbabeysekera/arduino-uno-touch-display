# Serial protocol (version 1)

USB serial, **9600 baud**, 8N1. One command per line, ending in CR, LF or both.

Send one command at a time and wait for `OK` or `ERROR` before the next. The
Uno can only buffer 64 bytes, so commands sent back to back may be lost.

## Commands

| Command | Meaning |
|---|---|
| `AT` | Heartbeat |
| `AT+VER?` | Replies `+VER:1`, then `OK` |
| `AT+TASK=<id>,"<name>",<state>,<pct>,<elapsed>,"<msg>"` | Add or update a job |
| `AT+DEL=<id>` | Remove a job |
| `AT+CLR` | Remove all jobs |
| `AT+TIME="HH:MM"` | Set the clock shown in the header |

`AT+TASK` fields, all required:

| Field | Values |
|---|---|
| `id` | 1-99 |
| `name` | 1 or more printable ASCII characters, 16 shown |
| `state` | `RUN`, `DONE` or `FAIL` |
| `pct` | 0-100, or -1 if unknown |
| `elapsed` | Seconds the job has been running |
| `msg` | May be empty, 18 characters shown |

Strings cannot contain `"`. A whole line is limited to 95 characters. Longer
names and messages are cut off, as long as the line fits.

## Replies

- `OK`: the command was applied and drawn.
- `+ERR:<reason>` followed by `ERROR`: nothing changed.
- `+READY`: sent once after a reset. The board has no jobs; send them again.

## Behaviour

- Up to 8 jobs are stored and 4 are shown: failed, then running, then done.
- The clock only changes when `AT+TIME` is received.
- With no valid command for 30 seconds the footer shows `NO LINK` and running
  timers freeze. Send `AT` about every 10 seconds to prevent this.
