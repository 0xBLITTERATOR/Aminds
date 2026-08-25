# R0382 — Documentation

## No new ADR

No mechanism, no boundary, no CPU state. Two wrappers and three call
sites, all inside `am_cpu.c`.

ADR-0019 stays withdrawn. This release settles which of two bus cycles a
frame names, which is a different question from when state is committed
— the one R0371 investigated and R0381 confirmed remains open.
