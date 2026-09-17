# R0470 — Gate 3: the last wire, and two things the specification did not foresee

**2026-09-18.** Implemented against `specs/input_integration.md` on the tree at
`0532e1c6`. Every figure below was produced by running something; the runs'
outputs are named where they live.

---

## What changed

**One source file and one new header.**

| file | change |
|---|---|
| `src/hal/rpi4/main.c` | the include; `AM_KS_FIELD_US`; `g_kbd_model`'s declaration moved; the binding in `ks_on_start`; `ks_field`; one call site |
| `src/hal/rpi4/kbd_input.h` | **created** — see deviation 1 |
| `tests/check_input_integration.sh` | **created** — the structural guard for C1–C4 |
| `CMakeLists.txt` | the guard joins host `verify` |

`guest.c` is untouched, as Gate 0 required: no new parameter, no HAL-boundary
surface, no §6.3 question.

## The criteria, each with its measurement

| # | criterion | result |
|---|---|---|
| **C1** | `ks_on_start` inits, **then** binds to `&g_machine.chipset.cia_a`, then installs the driver, with nothing between init and bind | **PASS** — two clauses of the guard |
| **C2** | `ks_field`: governor first and complete, then poll, then tick | **PASS** |
| **C3** | exactly one call site passes `ks_field`; the other three still pass `gov_field_paced` | **PASS** — both clauses |
| **C4** | `AM_KS_FIELD_US` is 19967 and its comment derives it from the two timing constants | **PASS** — both clauses |
| **C5** | every clause **shown to bite** | **PASS — 6 mutations, 6 bites**, one per clause: the bind deleted; a statement inserted between init and bind; the poll moved before the governor; the call site reverted; 19967 rounded to 20000; the derivation line deleted. Each was verified to have actually changed the file before its result counted |
| **C6** | host `verify` green | **rc=0, 29,384 `[PASS]`, 0 `[FAIL]`** — eight more than the 29,376 before, which is exactly the guard's own `[PASS]` count, so the arithmetic shows it is **running** and not merely wired |
| **C7** | the cross image still builds | **rc=0, `kernel8.img` produced.** The `am_sha256.c` warnings in that log are pre-existing and belong to the storage path; they are not this release's and are not new |
| **C8** | the validation plan and captures template exist | **`host/validation_report.md`** — and the agent stops there, as R-e's brief instructs |

## Two deviations from the specification, recorded rather than slipped in

**1. `kbd_input.h` did not exist.** The spec said to call `kbd_input_init` and
`kbd_input_poll` from `main.c`; it did not say that **nothing declares them**.
`kbd_input.c` has shipped headerless since R0422 — alone among this directory's
units, where `uart0.h`, `guest.h`, `am_fb_rpi4.h`, `am_audio_rpi4.h`,
`am_sd_rpi4.h`, `am_storage_rpi4.h` and `am_sha256.h` all exist — because
nothing called it. This release creates the header, which is what every sibling
does. *I found this the bad way: I wrote `#include "kbd_input.h"` for a file I
had never opened, and only then checked. That is the same defect this release's
own Gate 0 record warns about, committed inside the release that warns about
it.*

**2. `g_kbd_model`'s declaration had to move.** It sat with the R0422 stage's
statics, **below** `#ifdef AMINDS_KICKSTART`, because that stage was its only
user. The binding and the tick live inside that block, which closes first, so
the file would not compile. The model moves above both conditionals; **only the
model** — `g_kbd_bridge` and `g_events` stay, the smoke stage still being their
only user, which was read off the call sites rather than assumed. It must stay
*outside* `#ifndef AM_ENGINE_PROFILE` too: the standard image's R0422 stage
needs it, so moving it inside would have fixed one image by breaking another.

## Two defects in the guard itself, found by running it

The guard failed **twice on a healthy tree**, and both times the code was right
and the clause was wrong:

1. *"1 statement sits between init and bind"* — a line-range count over the
   comment-stripped body, which counted what the stripper left behind. Rewritten
   to compare the two statements directly, with blank lines squeezed out.
2. *"2 run calls pass `gov_field_paced`, want 3"* — the pattern required the name
   alone on its line, and one call site is written `gov_field_paced, &g_machine);`
   with its next argument beside it. Rewritten to count by subtraction: every
   occurrence, minus the definition, minus `ks_field`'s own call.

**Both are recorded because a guard that fails on a healthy tree is a guard that
gets relaxed** — R0467's Gate 2 condition C4 made exactly that point about a
clause that would have failed on the unmutated tree, and the lesson is worth
more than a tidy account of this one.

## What this Gate does **not** establish

**R-KB1 stands.** `main.c`, `guest.c` and `kbd_input.c` are compiled in the
cross target only, so no host test can execute this path. Everything above is
structural — the code is shaped correctly and the guard says so, six ways. Whether
a keystroke actually crosses is a thing only the board can answer, and that is
Francesco's sitting.

**Next: Gate 4 — Francesco's alone.**
