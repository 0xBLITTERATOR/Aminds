# R0373 — Source Changes

- `include/aminds/am_cpu.h` — `AM_CPU_SR_IMPLEMENTED` and
  `AM_CPU_CCR_IMPLEMENTED`, with the manual's wording quoted verbatim.
- `src/machine/am_cpu.c` — thirty status-register write sites masked:
  12 MOVE-to-CCR forms, 10 MOVE-to-SR forms, 3 ANDI/ORI/EORI to CCR,
  3 ANDI/ORI/EORI to SR (plus the Dn and An sources), RTR, RTE and STOP.

No dispatch row added or removed. `am_memory.*`, `am_machine.*` and
`am_status.h` are untouched.
