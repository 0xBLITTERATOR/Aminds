# R0430 — Keymap Reachability Corrective

**Status: FROZEN (Gate 5) 2026-09-03.** Host-complete and **confirmed on
the device by Francesco the same day — End → HELP `0x5F`, Insert →
numpad `(` `0x5A`, Home → numpad `)` `0x5B`, all three PASS**
(`host/validation_report.md`). **Date:** 2026-09-03. **ADR:** none — no new architecture, no new
state; ADR-0034 D5 (the keymap runs on the RP2040) is unchanged.
**Corrective to R0424** (frozen 2026-09-03), which is not edited: its
record stands and this release carries the repair, per §10.1.

## Why this release exists

Francesco asked where the HELP key was mapped. It was mapped to HID
usage `0x75` — which *is* named "Keyboard Help" in the HID usage page,
and which no PC keyboard has or sends. **Amiga HELP was unreachable**,
exactly as Right Amiga had been the same day. An audit of the whole
table against the A500 key set then found two more: the numpad `(` and
`)` had no HID source at all, because the PC numpad's top row is
NumLock `/ * -` where the Amiga's is `( ) / *`.

Three defects, one shape, and it is the shape worth naming: **the
keymap had been checked exhaustively for saying the right thing, and
never once for being typable.** Every assertion in `test_am_keymap`
compared entries against the AHRM. None asked whether a physical key
could reach them, so a name-matching usage no keyboard carries passed
all of them — and so did an Amiga key with no entry at all.

## Scope

**IN:** the reachability invariant (`specs/keymap_reachability.md`) and
its enforcement in `test_am_keymap`; the three assignments Francesco
chose — HELP → **End**, KP `(` → **Insert**, KP `)` → **Home**.

**OUT:** everything else. The state machine, packetizer, HID report
module and Pi decoder are untouched; residuals R0424-KM-1 (the
0x00–0x3F figure-only block) and R0424-KM-2 (the unfolded Right Amiga
alias) are unchanged and keep their triggers.

## Gate history

- **Gate 0 (2026-09-03):** `docs/research_gate0.md`. The Amiga side is
  ground truth already swept at R0424 (`0x5A`/`0x5B`/`0x5F`, node019B);
  the PC side has no ground truth and is declared an adapter decision
  with an owner, not a sourced value (§6.4).
- **Gate 1 (2026-09-03):** `specs/keymap_reachability.md` — the
  invariant, its two conservative definitions, the ANSI/ISO variant
  rule, and the three assignments.
- **Gate 3 (2026-09-03):** `firmware/rp2040/src/am_keymap.c` (three
  entries; `{0x75, 0x5F}` deleted, since `am_keymap_validate` forbids
  two HID positions on one Amiga code, so HELP *moves*);
  `firmware/rp2040/tests/test_am_keymap.c` (the invariant, the A500 key
  set as test data, and the four named cases).
- **Gate 4 (2026-09-03):** `verify` green — **143/143 ctest, 0
  failures**. Mutation-checked, four mutations, each caught:
  restoring `{0x75, 0x5F}` → HELP unreachable; removing Insert → KP `(`
  unreachable; removing Home → KP `)` unreachable; removing the Menu
  entry → **Right Amiga unreachable**, i.e. the invariant catches
  R0424's original on-device defect as well, which is the test this
  release is really for.
- **Gate 5 (2026-09-03): FROZEN.** Francesco flashed the rebuilt image
  and confirmed all three keys on the board. `verify` re-run green at
  the freeze on a **clean checkout of `main` in a separate worktree**
  — a fresh configure and build, not the incremental tree the work was
  done in — **143/143 ctest, 0 failures**.

## The judgement worth recording

The invariant refuses to count HID modifier bit 7 (Right GUI) as a
source, while counting bits 0–6. That asymmetry is not tidiness: it is
the difference between a test that would have caught R0424's reset-combo
defect and one that would have blessed it. Every other modifier
position is on every PC keyboard; the right Windows key is missing from
a large class of them, including the reference validation keyboard. So
any Amiga key that must be typable needs a key-slot position, not just
a modifier bit.

## Honest limitations

1. **The invariant is about PC keyboards in general, not about one
   keyboard.** *(Closed for the reference keyboard by the on-device
   check above; the general limitation stands for any other board.)* It cannot know whether the board on the desk has a
   numeric keypad, an Insert key, or a Menu key; a compact keyboard
   that shares them behind Fn will still reach them, but one that omits
   a block entirely loses those Amiga keys and the suite cannot see it.
   The three on-device checks in `host/validation_report.md` are what
   close that gap for the keyboard actually in use.
2. **The three assignments are conventions, not fidelity**, and are
   Francesco's to change at any time; changing them is a one-line edit
   plus the same three on-device checks.
3. **No cross-check of the 0x00–0x3F values** was re-run; that is
   R0424-KM-1's business and its trigger is unchanged.
