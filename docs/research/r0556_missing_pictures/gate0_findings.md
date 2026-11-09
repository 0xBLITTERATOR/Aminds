# R0556 Gate 0 — findings

Research record (Opus 5.5 session; F1 investigated by the `gate-deep-investigation` agent on Fable 5.1, no fallback observed). No `src/` or `reference/` change has been made. Scratch artefacts are outside the repository (`/home/francesco/aminds-build/r0556-research/`: an instrumented worktree, two builds, the blit trace, PPM frames and comparison sheets). No ADF-derived pixel is committed.

## F1 — Family B's cause: LINE-mode blits with BLTCPT ≠ BLTDPT (convention C-BL21)

**The blits, per scene** [measured; an instrumented scratch copy of `main` at `509dc636`, trace of 77,058 blit starts in four windows]:

| scene (fields) | LINE blits (`ACD`, LF $4A, SING=1, the AHRM's fill-outline recipe) | other blits |
|---|---|---|
| crystal 6800–7500 | 12,301; **1 distinct BLTDPT, 997 distinct BLTCPT** | 4,156 area fills (`AD` $F0 DESC+EFE); clears; 16,000 `ABD` tile copies |
| runner 12600–13250 | 16,506; **1 distinct BLTDPT, 4,529 distinct BLTCPT** | 156 fills (DESC+IFE 20×256); clears; copies |
| dancer 14150–14800 | 19,943; **1 distinct BLTDPT, 8,818 distinct BLTCPT** | 317 fills (DESC+IFE 20×180); clears; text |
| credits 15000–15400 | none | 2,000 font-cell copies only |

- The demo writes BLTDPTL before every line, always to **one fixed scratch word per scene**, and writes BLTCPT to the line's real start.
- No BLTSIZE was written while the blitter was busy.

**What the sources say:**
- **The AHRM is prescriptive and silent on the divergent case** [read]:
  - node0020: "BLTCPT and BLTDPT (both H and L) must be preloaded with the starting address of the line";
  - node0128: "The C and D pointer registers should be initialized to the word containing the first pixel of the line";
  - node0129: the same.
  - Nothing states where the pixels go when the two differ.
- **The model** [read] writes every pixel at `blt_pt[3]` and moves C and D together (convention C-BL21, ADR-0036 A1): `src/machine/am_chipset.c:7009`, `:7053-7069`, `:7084-7090`; the Reference mirrors it at `reference/src/machine/am_chipset.c:7111`, `:7160`, `:7175`. With BLTDPT a scratch word, the whole outline is drawn around the scratch word, and the area fill that follows fills nothing.
- **ADR-0036 A1 itself names the alternative** (`docs/adr/0036-blitter.md:1140`, `:1198-1206`, `:1232-1238`): "D pointer — pixel 0 at BLTDPT, later pixels at C's address", and sets C-BL21's trigger as "a hardware pixel dump of a LINE blit with BLTDMOD ≠ BLTCMOD, **or with BLTCPT ≠ BLTDPT at setup**" (register row `HISTORICAL_BOOT_MILESTONE_STATE.md:247`). The probe `tests/machine/test_blitter_line_kickstart.c:830-860` asserts the convention and names this alternative as the one it excludes.
- **Hypothesis-grade cross-checks agree** on that shape [hypothesis-grade; pinned]:
  - WinUAE `975a167c`: `blitter.cpp:727-733`, `:804-847`, `:933`, `:1680`;
  - vAmiga `7ae95310`: `SlowBlitter.cpp:1404`, `:1474`, `Blitter.cpp:435-441`.
  - In both, pixel 0 is written at BLTDPT, only BLTCPT moves, and after each pixel D takes C's value.

**The candidate, tested on the host** [measured]. Scratch patch at the end of `blt_line_pixel`, behind a scratch define: `chipset->blt_pt[3] = chipset->blt_pt[2];` (D takes C after each LINE pixel). Blit timing is untouched: 77,058 starts in both runs.
- **The dancer** (his picture 1), **the crystal** (picture 8), **the runner** (picture 2) and **the cathedral** (picture 7, located at t ≈ 121–127, f 6050–6350, where the base is black) all appear.
- **The skull columns' gaps are unchanged.** They are present and animating from the scene's start; [inferred] the demo's own animation.
- **The credits** are byte-identical, base against fix (only font copies run there). **R-SPOOKY-CREDITS is not this cause.**
- **The acceptance titles:** the patched exporter's F lines are identical to the base's, and the base's to the goldens, on *Capricorn One* (12,000 fields), *Workbench 1.3* (6,000) and *State of the Art* (12,800). The row-level Oracle was not run; the per-field frame hashes it reads are equal.

**What it rules in and out:**
- **The cause** is C-BL21's "D steps from BLTDPT" rendering. *Spooky Town* fires C-BL21's own trigger condition (BLTCPT ≠ BLTDPT at setup) in 48,750 lines over three scenes.
- R-BL-IDLE rule 2 is not needed for any of the four pictures; it stays HELD.
- Family A (BPU = 7) is separate.

**What it would be.** A Reference correction (ADR-0023 A1, base plus patch, as R0549 and R0551), which amends ADR-0036 (C-BL21 re-decided: the A1 alternative adopted), the register row, and the C-BL21 probe (rewritten to assert the new rendering, as R0549 rewrote C-BL1's).
- **The evidence class** is R0504's and R0450's: a program's intent plus two agreeing hypothesis-grade cross-checks, with no primary statement. **Accepting it is Francesco's decision.**
- **Residue, not decided by this title:** whether pixel 0 goes to BLTDPT (the cross-checks' shape, adopted by the patch) or is dropped. The demo's scratch word absorbs either. A hardware pixel dump stays C-BL21's trigger for that residue.

## F2 — Family A (BPU = 7): his decision taken; the rule to write

His *"1.si"* accepts `docs/research/spooky_town/bpu7_sources.md`'s evidence (see the Release Document). Gate 0 still owes:
- the sweep of the acceptance set for BPU = 7 writes;
- the planes 5/6 path in the machine's Denise;
- the tests that pin CC-14 and C-DN3.

## Open

- R-SPOOKY-CREDITS and the skull-column gaps: not explained.
- The scratch worktree `/home/francesco/aminds-build/r0556-research/wt` is registered in the project's `.git/worktrees`; it is removed with `git worktree remove` when R0556 no longer needs it.

## His decision on F1 (2026-11-08), verbatim

*"Accetto questa base per cambiare la regola C-BL21"*

- The evidence class of F1 is accepted as the basis to re-decide C-BL21: the program's intent plus WinUAE and vAmiga agreeing, with no primary statement.
- The rule to write: pixel 0 at BLTDPT, then D takes C's value after each pixel.
- The residue (whether pixel 0 is written at all) stays C-BL21's open trigger: a hardware pixel dump.

## F3 — Family A (BPU = 7): the rule prototyped; the three black stretches come back; the acceptance titles unchanged

A scratch prototype, by a `general-purpose` agent (Opus 5.5), in the research worktree, behind `-DR0556_BPU7`. Patch: `/home/francesco/aminds-build/r0556-research/bpu7_rule_only_vs_HEAD.patch`, not in the repository.

**The decision sites** [read; machine at `509dc636`, Reference mirror in brackets]:

| site | machine | Reference |
|---|---|---|
| CC-14's comment | `am_chipset.c:4069` | `:4154` |
| the Agnus gate | `:4131` | `:4216` |
| the fetch | `:4153` | `:4238` |
| the modulo | `:4241` | `:4343` |
| Denise's colour path | `am_denise.c:1058` (HAM at `:1068` already admits 7; EHB at `:1071`) | `:8736` |
| C-DN3 | `:1236` | `:8914` |

- **Planes 5 and 6 need no new data path.** One latch per plane, `bpl_dat[6]`, is written by DMA, the CPU and the Copper. Every plane-1 landing and every `BPL1DAT` write copies all six words into Denise's line record (`am_chipset.c:1509-1540`, `:4226`; `den_load_words`, `am_denise.c:24`).

**The rule as prototyped** (four guarded edits):
- **Agnus:** with BPU = 7 in lores, fetch with BPU = 4; one line drives the gate, the fetch and the modulo.
- **Denise:**
  - the plane count shown is 6 for BPU = 7 in lores (0 in hires, as today);
  - EHB also with BPU = 7 in lores;
  - HAM unchanged (its condition already admits 7).
- Hires BPU = 7 is unchanged.

**What the demo writes** [measured, a scratch trace]:
- at fields 4852 and 7538, one CPU write each of `BPLCON0 = $7A00`, `BPL5DAT = $7777` and `BPL6DAT = $CCCC`. That is the HAM control sequence R, G, B, B every 4 lores pixels, "HAM7"; a pixel scan of field 7700 shows the cycle;
- no Copper writes;
- the third stretch's write was not logged (the trace's last field is not flushed); it is [inferred] from the frames.

**The frames** (unpatched: black in all three):
- t ≈ 97–112: the burning-castle silhouette, red then blue (his picture 9);
- t ≈ 151–166: dark skull faces in red, white and blue (his pictures 5 and 6, plausibly);
- t ≈ 197–212: a blue/red swirl and tunnel (his picture 4).

**Audio** changes only inside the three stretches. [inferred] The four-plane fetch now takes DMA slots, which shifts the 68000's timing, as on the hardware.

**The acceptance titles** [measured]: full runs (12,800 / 12,000 / 6,000 fields) give F lines byte-identical to `golden/*/manifest.txt`, END equal. None of the three writes BPU = 7.

**Left open (declared hypotheses):**
- mid-line BPU changes to or from 7, which follow the existing per-clock decode;
- the pointers and modulo of planes 5 and 6 stay frozen, as both emulators do; no hardware source exists;
- OCS = ECS (the one photograph is ECS-Agnus);
- the HAM case is inferred, never observed.

**Tests that pin the old conventions:** `test_bitplane_dma.c` group 8, `test_denise_playfield.c`, and the self-test copies (`am_denise.c:293`, `:331`, `:1420`). They are amended where they live.

**Next:** Gate 1, one Reference-correction ADR for both families (amending ADR-0036 for C-BL21, and CC-14 and C-DN3).
