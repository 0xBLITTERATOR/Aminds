# R0400 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — Suite

`verify`: **25,524 PASS across 124 suites, zero FAIL.** This is the
figure the prompt predicted; no adjustment was needed and none was made.

## V-2 — The no-code criterion

`git diff --stat src/ include/ tests/ CMakeLists.txt`: **empty.**

## V-3 — Prompt claims verified before acting

| claim | check | result |
|---|---|---|
| README names R0002 | read | confirmed |
| `CONCURRENT_RELEASE_PROTOCOL.md` at `docs/guides/` | `find` | confirmed |
| `.claude/settings.json` has no model pin | read | confirmed — `permissions` only |
| no memory-to-memory MOVE is decoded (D5) | **executed 4 opcodes** | **REFUTED** — all four decode |

## V-4 — Where the derivation disagreed with the prompt

The prompt's D3 table omitted **H-M1, H-M2, H-M3, H-M5, H-M6, H-M7**
entirely, and did not record **H-4** and **H-5** as discharged. The
derivation from the two closed state files wins, per the prompt's own
instruction, and §5.4 carries the fuller list.
