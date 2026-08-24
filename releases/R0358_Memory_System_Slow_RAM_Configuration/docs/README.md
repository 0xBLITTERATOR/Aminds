# R0358 — Release-Specific Documentation

A configuration release: one window, already normed, activated on
written authority. Three notes for the record.

## The provision pattern paid off

ADR-0016 D1 did not just mark $C00000–$D7FFFF unmapped; it wrote the
configured variant into the same row ("SLOW storage, ARBITRATED, when
configured"). Activating it therefore needed no ADR, no amendment and
no re-review — only Francesco's written decision and a release that
cites it. R0355's row probe expired exactly the way the timing
expiries of R0355→R0356 did, with its history kept above the new
assertion.

## Why ARBITRATED, and why that matters to the motivation

Trapdoor slow RAM sits behind Agnus's arbitration (it contends for the
bus like chip RAM) while remaining invisible to the custom chips. Both
halves are load-bearing: the arbitration half is ADR-0016's class
column, pinned at an odd slot by test; the invisibility half is the
ratification's own reason for choosing the trapdoor over 1 MB of
contiguous chip — 1.3-era software that assumes 512 KB chip RAM keeps
its assumption true.

## Kickstart 1.3 (v34.5) — a declared target, nothing more

Recorded here as context for the future Historical Boot milestone, per
the ratification's §2: the widest compatible software library in A500
OCS land. No code in this release anticipates that milestone's scope;
the ROM window and overlay it will load into were built by R0355/R0357.
