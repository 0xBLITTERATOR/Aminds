# R0395 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-26.

## V-1 — The grid against Figure 6-9's stated counts

| region | claimed | figure states |
|---|---|---|
| refresh `$00–$07` | 4 | four |
| disk `$08–$0F` | 3 | three |
| audio `$10–$17` | 4 | four |
| sprite `$18–$37` | 16 | sixteen |
| **total per line** | **27** | — |

## V-2 — The property that decides F-13

**27 fixed slots, 0 of them CPU-eligible.** Every even position across a
whole line is free of fixed claims.

Under Chapter 2's opposite labelling every one of the 27 would collide,
so this is a discriminating test rather than a restatement.

## V-3 — Scope, asserted rather than assumed

`$39` and `$0xD9` both report FREE: the table carries no fixed claim at
or beyond `$38`, where conditional bitplane DMA lives.

## V-4 — Coverage of both profiles

The grid answers for every CCK of the longest line either machine
profile produces (≥ 227). This test exists only because R0394 made an
NTSC machine composable.

## V-5 — Full suite

`verify`: **zero FAIL**, new suite included.

## V-6 — What is NOT validated

Nothing consumes the grid yet, so no behaviour is exercised through it.
Convention **H-M8** (disk's three-of-four) is deterministic but
unverified against the figure, by its own admission.
