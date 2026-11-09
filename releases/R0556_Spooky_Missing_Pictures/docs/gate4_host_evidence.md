# R0556 Gate 4: the host evidence and the board images

**Model in use: Opus 5.5** (a recorded rule 14 deviation; his R5 a put Gate 4 on the session in use).

## Review of Gate 3

I read the machine diff of commits `d6e51d47` to `f1b7c804` (`src/machine/am_chipset.c`, `src/machine/am_denise.c`) against the ratified texts.
- **ADR-0036 A4:** `blt_pt[3] := blt_pt[2]` at the end of every pixel step, with the three earlier D moves kept as commented dead stores (R3 a).
- **ADR-0026 A2:** lores BPU = 7 is remapped to 4 at the head of `bpl_tick`, and in the event-class gate `am_ep_bpl_class`. Hires 7 stays shut by the existing gate.
- **ADR-0037 A2:** the `shown` mask is 6 in lores and 0 in hires, in both `den_shift_cck` and the self-test copy `den_shift_reference`. EHB also applies at lores 7 in `den_cpath` and its self-test copy; HAM's `bpu >= 5` already admits 7.

A grep of `src/` for the remaining BPU = 7 tests found no other site.

## Host evidence (Gate 4)

| check | result | file |
|---|---|---|
| verify on a clean clone of `5f3ff291` | PASS: exit 0, 33,108 `[PASS]` | `gate3_evidence/verify_summary.txt` |
| README step 6 with the patched Reference: F and END lines equal `golden/` (three titles) | PASS | `gate3_evidence/oracle_r0556.txt` |
| Oracle, machine against the patched Reference, frames and audio, four titles | PASS, epsilon = 0 | `gate3_evidence/oracle_r0556.txt` |
| R0541's `oracle_cores.sh` (serial = cores, barriers, two seeds, Oracle, three titles) | every check holds; exit 5 for the `rcm` host-measure finding only, as at R0553 (whose `rcm` readings were higher: 0.9-4.3 ms against 0.4-1.1 ms) | `gate4_evidence/oracle_cores.txt` |
| R0553's `oracle_spooky_r0553.sh` (serial and cores against the Reference, two seeds, `fqw` = 0, `ww` = F lines) | PASS, epsilon = 0; `rcm` finding, a host measure | `gate4_evidence/oracle_spooky_r0553.txt` |

## What changes on *Spooky Town*

Against the pre-R0556 machine (R0553 Gate 3's `base.manifest`), I compared field hashes only; no pixel was looked at.

**Frame changes:** 5,190 fields, in six runs:
- t ≈ 97.1-112.3 s
- t ≈ 120.1-135.4 s
- t ≈ 138.1-166.1 s
- t ≈ 197.2-212.2 s
- t ≈ 242.9-258.2 s
- t ≈ 280.4-295.7 s

**Audio changes:** 2,512 fields, in four runs:

| run | fields | what it is |
|---|---|---|
| t ≈ 97.1-114.5 s | 837 | a BPU = 7 stretch |
| t ≈ 127.9-134.3 s | 114 | inside the cathedral's line scene |
| t ≈ 150.8-166.4 s | 758 | a BPU = 7 stretch |
| t ≈ 197.2-214.5 s | 803 | a BPU = 7 stretch |

**Why the audio changes:**
- **The three BPU = 7 stretches:** expected. Agnus now fetches four planes where it fetched none, so the CPU and the memory timing change.
- **The cathedral run:** not foreseen. The blitter's timing is unchanged by construction.
  - **Hypothesis, not verified:** before A4, the line wrote its pixels from BLTDPT stepped by C's modulo, into memory that may hold the samples. Now it writes where C points.
  - Each changed field is exact against the patched Reference, so the change follows from the ratified rule.
  - It is disclosed to Francesco in the run sheet and added to what he listens to.

## The board images

`tests/target/build_r0556_images.sh` built the six images of his R6 (a) from `31713557`, a clean clone. All checks pass (`tests/target/build_r0556_images.out`, `r0556_images.txt`).
- **Machine diff:** exactly R0556's declared files, against the branch point `90871c78`.
- **The four F images:** the shipped configuration.
- **The two H images:** `board-hash=on id=31713557`.
- **The comparison tools** (`build-r0556-cmp`) carry the same identity.
- **Copied to** `/home/francesco/aminds-target-images/`, with `SHA256SUMS` refreshed. The previous research sitting's two kernels were removed; the shipped image and `config.txt` were kept.

The sitting is Francesco's alone: `tests/target/run_sheet_r0556_it.md`.
