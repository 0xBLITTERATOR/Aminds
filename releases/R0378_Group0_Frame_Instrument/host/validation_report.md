# R0378 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — No CPU behaviour changed

`git status --porcelain` on `src/` and `include/`: **empty**.

## V-2 — Host floor held

`verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724 —
the ratchet ran and held.

The brief cites 25,437 as the floor. That was correct before R0373 added
four tests. Recorded so the difference is not mistaken for drift.

## V-3 — The whole corpus, swept

127 families, **317,500 cases**, in 73 seconds, reproducible from
committed artefacts:

```
    refused (NOT_IMPLEMENTED)                                      5530
    CONVENTION published WITHOUT a frame (STOP/MOVEM/RTR class)     3952
    both raise an address error                                   47524
    only the CORPUS raises one                                     8067
    both fault, but the frame lands at a DIFFERENT SSP              135
    both fault, same SSP - frame comparable                       47389
      SSW defined bits (R/W, I/N, FC)    agree   45389 ( 95.8%)   differ    2000
      access address                     agree   45695 ( 96.4%)   differ    1694
      status register                    agree   46342 ( 97.8%)   differ    1047
      instruction register               agree       0 (  0.0%)   differ   47389
      program counter                    agree       0 (  0.0%)   differ   47389
      SSW undefined bits (11)            agree       0 (  0.0%)   differ   47389
```

## V-4 — Two instrument defects, found and fixed before publishing

The runner's `MAX_RAM` was 64 and `MOVEM.l` needs more; five cases were
**silently dropped**, misaligning that family's whole stream. Caught by
counting: 315,000 swept against a corpus of 317,500.

Both fixed — the limit raised, and unparsable cases now emit a visible,
counted `UNPARSED` marker instead of vanishing.

## V-5 — What this validates

That the instrument exists, runs over the whole corpus, reproduces the
brief's structural claims exactly, and reports the three architecturally
undefined fields separately from the three defined ones.

It validates **nothing about the CPU**, which is unchanged, and it
decides nothing: every divergence it reports is a question for the
release that owns it.
