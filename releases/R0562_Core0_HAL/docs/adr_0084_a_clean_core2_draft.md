# ADR-0084 Amendment (next free letter, fixed at Gate 1) - the publication's clean on core 2 (DRAFT, revision 1, NOT RATIFIED)

- **Status:** DRAFT by R0562 Gate 0 (Sonnet 5.5), 2026-11-15. Gate 2 not run: **it runs blind on Opus (`gate-architecture-review`) and Gate 3 on Opus** (new cross-core memory-ordering contract; an amendment of a protocol he ratified). **Amends (by name):** ADR-0084 **D4.7** (*"The clean stays on core 0, before the publication... core 2 does not clean"*), **F6** (cache maintenance in the worker's range: `dc civac` only, only in `fw_mbox_call`), F9 (the worker's source rules); **annotates** ADR-0084 Alternative 5 (*"Core 2 does the clean... a later optimisation with its own measurement"*), ADR-0052 A1 (the contract is kept: the clean precedes the post), ADR-0056 D7 / R0548 (the hook in the clean: the shipped image has none).
- **Release:** R0562. **His ratified answer this touches:** R0546 Q1 (a) (the draw and the clean stay on core 0).
- **Sizing:** the clean is computed at 6.0-8.3 k cycles a line of core 0 (a floor from R0456's board reading on a non-drawing stage); **the instrument of R0562 reads it before Gate 2 if he asks** (`docs/domande_ratifica.md` Q2).

## Context

`am_fb_rpi4_fc_publish_closing` runs `fb_clean_lines_nohook` over each closing buffer on core 0 (21,504 `dc cvac` of 64 bytes, 4 instructions each, `objdump_clean_loop.txt`), then stores `pub.head` (release). Core 2 takes the newest slot at its target (`fc2_take_read`, acquire), stores `back`, then posts the offset. RAM is mapped Normal Inner Shareable (`mmu.c:86-87`) and a `DC CVAC` by VA reaches *"All PEs in the same Inner Shareable shareability domain"* (DDI 0487 D7.5.9.5, Table D7-3, quoted in `releases/R0546_Flip_Core/docs/gate0_research.md:151`) **[read]**: core 2 can clean what core 0 wrote.

## Decision (proposed)

1. Core 0 publishes the closing buffer **without** cleaning it (the release store of `pub.head` follows core 0's last pixel store; its `dsb` before it is the only barrier core 0 keeps).
2. Core 2, **on seeing a new `head` (acquire)** (not at its target), runs the `dc cvac` loop over the slot's buffer (the stride, `height` and `pitch_bytes` from `ctl`: `ctl` gains the cache-line stride, written once before `start`), then a `dsb sy`, and marks the slot *cleaned* in its private state. At a target it takes **the newest cleaned slot**; a newer uncleaned one waits for the next target (counted: a new counter `fnc`). Order kept: **clean, then `back` store, then the post** (ADR-0052 A1).
3. A publication with less than the clean's duration (about 1.3-1.8 ms) before the target is a repeat for that target, as a publication within the jitter of a target is today (ADR-0084 D4.6); `frep`, `fskip`, `fnc` count it. **The floor of the time available:** `fage` mean 10.2 ms, max 19.8 ms in the F capture of *Spooky Town* at t = 40 (`r0557_f_spooky.log`).
4. F6 is amended to allow `dc cvac` in the worker, **only** in one named inlined function, only against addresses formed from `ctl` and a slot's buffer index, and F9's `mrs` rule is unchanged (the stride is read by core 0 from `CTR_EL0` and passed in `ctl`).
5. **No wait is added to core 0** and core 0 still never waits for core 2 (D15.1). The cell protocol of D4 (`pub`, `back`, `ctl`, `stat`) is unchanged but for `ctl`'s one word.

## Determinism (Manifest 4.4)

Presentation output only: `src/machine`, `include/` and `reference/` unchanged; D15.3's argument stands (core 2 reads nothing the machine computes and writes nothing it reads). The board Oracle (the H image, flip OFF) does not cover this path, as at R0546; the evidence is the explorer, the thread tests, `mix`, `fstall` and his sitting.

## Proofs owed

The stateful explorer of R0546 extended with the clean as a step with its own yield points (mutants: the post before the clean; `back` stored before the clean; a publication taken before its clean); host thread tests; `check_smp_flip.sh` with the amended F6 and its mutants; `check_publish_clean.sh` retargeted; the host Oracle with cores at epsilon = 0; one board sitting (his): picture and sound as usual, no streaks (R0456's symptom), `fstall` = 0, `late`, `fnc`.

## Risks

A dirty line shown (tearing or streaks): R0456's own symptom, caught by his eyes and the instrument; a clean that cannot finish inside the publication-to-target age on a slow field (a repeat, counted); core 2's duty cycle rises from a spin to about 7-9 % of a period of work.

## Alternatives

(a) Keep the clean on core 0 and shorten it (clean only the rows drawn: all 512 are drawn on a non-LACE field). (b) A non-cacheable framebuffer mapping (no clean; slower stores; unsourced for this firmware). (c) The whole presentation on core 3 (R0562 findings section 7 C). (d) Nothing.

## Question for Francesco

`docs/domande_ratifica.md` Q1 and Q2.
