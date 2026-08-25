# R0375 — R0362's Guest Binary on Target Hardware

**Status:** IMPLEMENTED — **awaiting Bare-Metal Target Validation,
which is Francesco's alone.**
**Date:** 2026-08-25 — **New ADR:** none.

## 1. Objective

R0362's frozen 68000 guest runs on the Raspberry Pi 4 and produces
**byte-identical output** to the host golden.

R0362 anticipated exactly this: *"the guest binary is exactly the kind
of artifact a future bare-metal release would reuse: it needs no host
services beyond the TRAP #15 hostcall, and its correctness criterion is
the machine's own clock rather than anything host-provided."*

**No new concept.** Same binary, same machine, different platform — so
any divergence is a **porting defect**, because nothing else changed.

## 2. The frozen artefact, which had to be created

The campaign brief §5.1 says the guest *"is not rebuilt … its hash
asserted at Gate 4 against the frozen artefact."*

**There was no frozen artefact.** R0362 committed `rulez.c` and its
build rule, not the binary. Raised before starting, and resolved rather
than worked around:

- The binary was still present in the build tree from R0362's own run,
  dated 24 August.
- **It rebuilds byte-identically.** A clean rebuild from
  `crt0.s` + `rulez.c` + `runtime68k.c` produces the same SHA-256,
  `b9137c74…`. The build is deterministic, so "not rebuilt" and "rebuilt"
  are the same 547 bytes.
- It is now committed at `tests/execution/frozen/rulez68k.bin` with its
  hash beside it, and embedded by `tools/embed_guest.py` into
  `guest_image.h`.

Two build-time checks assert the chain: the header carries the frozen
binary's hash, and the frozen binary still matches its recorded hash.
**That is what makes "the same binary" a fact rather than a claim.**

## 3. Both halves were ported, not just the obvious one

The brief §5.1 flags this and it is the substance of the release.

- **The hostcall service** — `TRAP #15`, watching for the stub at
  `$000FFC` — lives outside the machine model (Manifest §15.7). Its
  target counterpart is `src/hal/rpi4/guest.c`, and that separation
  survives the port.
- **The measuring half.** The host harness also reads `timing.cck` at
  each line and produces the per-interval figures that are this
  release's actual success criterion. Ported too. Without it the target
  would print twenty lines of text and prove almost nothing — R0375
  would degrade into "some text appeared".

The target's line format is byte-identical to the host's, deliberately,
so the two are diffable line for line.

## 4. The golden, and how the comparison is actually performed

The brief §5.2 insists this be specified rather than left to the moment,
and it is right: twenty lines plus twenty CCK intervals checked by eye
is an invitation to miss a digit.

`tests/execution/frozen/rulez68k.golden` is committed, generated from a
host Release run of the frozen binary. The validation procedure gives
the exact capture command, the exact `sed` that strips the UART's
carriage returns, and the `diff`.

**The success criterion is one line Francesco can read without
interpreting it: the diff is empty, or it is not.**

The host run reproduced R0362's recorded figures exactly — all twenty
intervals, 26,916,013 instructions, 134,782,605 colour clocks — so the
golden is R0362's result, not a fresh measurement that happens to look
similar.

## 5. Performance measurement

Wall clock from the ARM generic timer (`CNTPCT_EL0` / `CNTFRQ_EL0`,
enabled for EL1 in R0374's `boot.S` because EL2 is unreachable
afterwards), printed **with the build configuration on the same line** —
R0363's rule, which exists because R0362 once published `0.469×` without
saying it was a `-O0` build.

**An expected duration and an upper bound are stated**, because without
them a slow run and a hung machine are indistinguishable. The first
guest line arrives at `cck 625` — essentially instantly — and **is the
proof of life**; the bound for all twenty is 60 seconds, derived from
the host's 0.770 s at `-O3` scaled as if a Cortex-A72 were 20× slower
per core, and stated as deliberately generous rather than as a
prediction.

**This is a fact recorded, not a comparison run.** There is deliberately
no baseline: the configurations that would have provided one are
configurations this project will not ship. For context only, the host's
own figures are on record — 0.469× at `-O0`, 2.477× at `-O3`, and
**49.381× measured today** after R0365's dispatch index.

If the target figure is uncomfortable, that is a finding for Francesco
and the start of a separate performance release, **not something this
campaign fixes**.

## 6. One thing fixed while writing it

The Amiga-time figure was briefly hardcoded as `38.000`. It is now
computed from `timing.cck`. A hardcoded value would have kept printing
`38.000` while the `cck` beside it drifted — quietly wrong output, which
§7.2 forbids. The computed value matches the golden exactly.

## 7. Verification

- Bare-metal image checks: **16 of 16 `[PASS]`**, including the two new
  hash assertions.
- `kernel8.img` 390,075 bytes; zero undefined symbols.
- **§7 zero-diff: `git diff` on `src/machine/` and `include/aminds/` is
  literally empty.**
- Host floor held: **25,446 PASS, zero FAIL**.
- The host golden run reproduced R0362's recorded totals exactly.

## 8. HANDOFF

**This release stops here.** Running `kernel8.img` on physical Raspberry
Pi 4 hardware **is performed by Francesco alone**, per `CLAUDE.md`, and
is neither attempted nor simulated.

`target/validation_report_template.md` carries the procedure, the
capture-and-diff commands, the full expected output, the duration bound,
and a diagnosis table.
