# R0432 — Gate 4 validation report (host)

**Date:** 2026-09-04. **Branch:** `release/r0432-audio-quiescence-gate`
at b683db8 (three commits on main 689e5e2: d7e0a51 the goldens from the
unmodified engine, 70c02ed the gate, b683db8 mutations/sweep/ADR
annotations/notes). **Gate 4 performed by:** the orchestrating session,
independently of the Gate 3 subagent's run. **Model in force, read from
the settings files:** project `.claude/settings.json` — `permissions`
only; `~/.claude/settings.json` — `"model": "opus"`, no `fallbackModel`
or `effortLevel` key.

## Independent verification

```
cmake --build build --target verify        (Debug tree)
verify exit 0
28,324 [PASS]   0 [FAIL]
```

Baseline at main 689e5e2: 28,205 / 0. Delta +119 = `test_audio_quiescence`'s
own checks; no frozen suite moved (`test_audio_dma.c` unmodified, 230
green). Structural checks inside `verify` green (bus discipline, Denise
structure, blitter structure, no dynamic allocation, the RPi4 syntax
check that evaluates the `sizeof` assertion — the figure is unchanged
at 1,319,000, so `src/hal/rpi4/main.c` and `mmu.h` were correctly left
untouched: deviation D-2).

## The goldens (ADR-0041 D4, obligation 1)

Fifteen files under `tests/machine/frozen/audio_state_*.golden`,
101,300 records, committed in d7e0a51 whose parent 689e5e2 is the last
commit before any engine edit; generated twice and diffed identical;
reproduced byte for byte by the post-gate build (check mode inside the
suite). Gate 3's notes record the sha256 of each. The provenance
incident (an external checkout moved HEAD between the branch cut and
commit 1; the goldens were regenerated from 689e5e2 and diffed
identical) is recorded in the notes §2 and accepted: the committed
bytes are the unmodified engine's, shown by re-derivation.

## Obligations 1–10, checked against the suite

| obligation | checked |
|---|---|
| 1 goldens | as above |
| 2 invariant | soundness at every colour clock of every scenario; completeness at tick end when no write landed after `aud_tick`'s point; `aud_quiet == 0x0F` directly after `am_chipset_reset` (the test-authoring bug the notes §5 record: an earlier form measured after `am_machine_reset`'s eight clocks and could not see the reset mutation) |
| 3 R0413 suite | 230 green, file unmodified |
| 4 R0396 non-interference | 35,258 records per offset, two offsets, pre and post identical (blind to audio DMA, as re-labelled) |
| 5 DMA off mid-output | `audio_state_endis` golden |
| 6 direct mode incl. DMA enable after a refused write | `audio_state_direct`, `audio_state_directip` |
| 7 the three exits into 000 | `b1witness` scenario and the goldens |
| 8 host figure | Gate 3: 8.602 → 7.743 s median (63.82 → 57.45 ns/CCK, −10.0%). Gate 4 re-run, this session, Release, three runs: 8.018 / 7.964 / 7.854 s → median 7.964 s (59.1 ns/CCK; the session's own baseline earlier today was 8.46 s, so −6% here). Both are the host proxy; the spread between sessions (~3%) is the proxy's, not the gate's |
| 9 target figure | owed to RTF-3's shared campaign — Francesco's alone; not attempted |
| 10 mutations | twelve applied, all caught (notes §6); M8 (the `aud_percnt == aud_per` term) is caught by R0413's own frozen assertion as well |

## Bounds audit (Manifest §6.5)

`git diff --stat main..HEAD`: 23 files — the two engine files, the new
suite, fifteen goldens, `CMakeLists.txt`, ADR-0029 (D7 amended, D5 and
the tick reasoning annotated), ADR-0041 (Gate 3 annotation block), the
release folder (spec, notes). Every file is in D5's list. Deviations
D-1 (`am_chipset_init` gains the mask's line — one line, same field,
its own mutation), D-2 (HAL untouched by measurement), D-3 (state files
to Gate 5), D-4 (the goldens' home: `frozen/` per D4's reasoned text;
D5's two stale `golden/` mentions are Gate 5's clean-text step) accepted.
The core diff was read at Gate 4: the predicate's three terms in
`aud_requiet`, the per-iteration call after `aud_arc`, the DMACON clear
at the SET/CLR tail under `reg == DMACON`, the six-register clear, the
two 0x0F lines (reset and init), the early return on 0x0F.

## Verdict

**Gate 4 PASS.** The release proceeds to merge and Gate 5.
