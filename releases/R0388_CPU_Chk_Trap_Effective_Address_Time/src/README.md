# R0388 — Source Changes

One function.

`src/machine/am_cpu.c`, `chk_check_bounds`: after
`am_cpu_raise_exception` succeeds, the handler publishes the completed
cell — the base the central publisher just wrote, plus the form's
effective-address time, per ADR-0014 Decision 2. The derivation
(`no-trap + (30, 3, 3)`, and why no second table is transcribed) is
stated at the point of use.

Nothing else changed. The flag logic, the pushed PC and the
untouched-on-failure restore were all measured correct and were left
alone (§6.5).
