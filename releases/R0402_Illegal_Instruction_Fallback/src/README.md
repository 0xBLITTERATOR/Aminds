# R0402 — Source Changes

- `src/machine/am_cpu.c` — the dispatcher's `row == 0` branch raises
  vector 4 through `am_cpu_raise_exception`. Four lines of code and a
  long comment, because the comment carries what it costs.
- `src/bootstrap/amcheck.c` — rewritten again, one day after R0401
  rewrote it. It checks BEHAVIOUR now, because "how many opcodes are
  decoded" is no longer a question the dispatcher can answer.

**`AM_ERROR_OPCODE_NOT_IMPLEMENTED` is kept** in `am_status.h` as a
public contract; nothing produces it any more.
