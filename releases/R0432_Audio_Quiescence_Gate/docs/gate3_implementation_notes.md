# R0432 — Gate 3 implementation notes (the audio quiescence gate)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0432-audio-quiescence-gate`, cut from `main` at
`689e5e2`. **Two commits, the shape ADR-0041 D4 and Gate 2 attempt 2's
C-6/C-7 make mandatory. Not merged, not pushed.**

| commit | what | parent |
|---|---|---|
| `d7e0a51` | the suite and the fifteen goldens, **generated from the pre-change engine** | **`689e5e2`** — the last commit before any engine edit |
| `70c02ed` | the gate (ADR-0041 D1–D5) | `d7e0a51` |
| (this commit) | mutations, sweep, ADR annotations, these notes | `70c02ed` |

**Authority followed (§11.1):** Manifest → `R0432_Audio_Quiescence_Gate.md`
→ **ADR-0041, RATIFIED by Francesco 2026-09-04 ("i ratificate, go
ahed"), together with the AMENDMENT to ADR-0029 D7 the same act
ratified** → the acceptance tests → the code. ADR-0041 is the
specification; nothing here overrides it, and where it could not be
followed literally the departure is named in §3.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0432,
decided once by Gate 0's dependency analysis. Both settings files were
read, not assumed: this repository's `.claude/settings.json` carries a
`permissions` block and **no model pin**; the user-level
`~/.claude/settings.json` carries exactly three keys — `permissions`,
`"model": "opus"` and `agentPushNotifEnabled` — and **no `fallbackModel`
and no `effortLevel`**, so the effort actually applied cannot be
observed from inside the session and is recorded as **unobserved**
rather than claimed. This is the twelfth consecutive record of it, and
it means `CLAUDE.md`'s claim that the user file "already forces
`effortLevel: max` globally" remains untrue of the files as they stand
(attempt 1's O-1 / attempt 2's O-4, still outside this release's
bounds). No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone, and ADR-0041 D5 obligation 9's target figure is
explicitly owed to RTF-3's shared campaign, his session. **The release
is NOT declared frozen**: Gates 4 and 5 remain separate, explicit steps.
The branch is not merged and not pushed.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any test or implementation code:
   `releases/R0432_Audio_Quiescence_Gate/specs/audio_quiescence_implementation.md`.
   It restates ADR-0041 D1–D5 by D-number, adds only the code-level
   rendering, marks **[READING]** every place the ADR was silent, and
   its §S-7 defines the acceptance groups G1–G11 and names the
   Bare-Metal Target Validation this release will eventually need
   without performing it.
2. **Acceptance tests and the goldens next** (commit `d7e0a51`),
   against a surface that did not exist yet. That commit **does not
   build on its own, deliberately** — the check mode reads a field the
   engine does not have — and its message says so; the R0428/R0429/R0431
   precedent.
3. **Implementation** (commit `70c02ed`), inside D5's bounds.
4. **Mutation testing, the test-authoring bug it found, the sweep, the
   ADR-0029 amendment and ADR-0041 annotation, and these notes** (this
   commit).

## 2. The goldens: provenance, determinism, hashes

**Parent of the goldens' commit: `689e5e2`** — the ADR ratification
commit, with `src/` and `include/` untouched. The generator is the
suite itself compiled with `-DAM_R0432_PREGATE`, which makes the one
mask accessor return 0 and refuses check mode; nothing else differs, no
caller of that accessor writes machine state, and no check-mode group
runs under `--generate`. So the record stream cannot depend on the
macro, and the goldens are re-derivable by anyone:

```
git checkout 689e5e2
gcc -std=c17 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -O1 \
    -Iinclude -DAM_R0432_PREGATE -DAM_SOURCE_DIR='"<repo>"' \
    tests/machine/test_audio_quiescence.c src/machine/*.c -o gen
./gen --generate <dir>
```

**Determinism, shown before anything was frozen:** generated twice into
two directories from the same build and diffed — identical, byte for
byte.

**An anomaly worth recording, because it nearly poisoned the
provenance.** Between the `git checkout -b` of the release branch and
the first commit, something outside this session checked out
`research/rt-fidelity` (visible in `git reflog` as *"checkout: moving
from release/r0432-audio-quiescence-gate to research/rt-fidelity"*), so
the first commit landed on that branch. `research/rt-fidelity` is not a
pure superset of `main`: it carries **39 lines of engine
instrumentation in `src/machine/am_chipset.c`** — the
`AM_RESEARCH_SKIP_<ENGINE>` guards the attribution builds use. The
commit was moved onto the release branch by cherry-pick,
`research/rt-fidelity` was reset to its own tip `abe75b2`, and **the
goldens were regenerated from the ratified `689e5e2` engine (which
contains zero `AM_RESEARCH_SKIP` occurrences) and diffed against the
committed files: identical.** The guards are inert with no
`AM_RESEARCH_SKIP_*` defined, so nothing was wrong — but the provenance
claim now rests on a re-derivation rather than on an assumption.

**sha256 of the fifteen frozen goldens:**

```
d023469ca299627db2181029b5f8b9c7d0cf79098610eccf3784b46fb5f71278  audio_state_attach.golden
5dc602d110215c15d670a34c4b3909b8d4742f12c183973c136a4466c3ca81ee  audio_state_attachquiet.golden
c1cf04614b38345e7ba1e50a7d31af0aece265bf9fd864eb53089350a342242e  audio_state_b1witness.golden
8322c03b6be56535410e2ac8ec40df6a1797031f4b736cfedc69bbd4c8348c3d  audio_state_cadence.golden
ed08c6bef5136f25ad62f9075d71b57460f5f2f2646fe86742e0810a666fac83  audio_state_chaining.golden
22bc651f498b65808d58ec918eed7252648f3ddb8904951fff597b61da2df3de  audio_state_direct.golden
843783feade8d1cd59851ceaa7ad3168a6febe481fe1b84f608095bb8f5e69f7  audio_state_directip.golden
9c943f062de85d853f2f4a5782f46f1965bc34522b09cb4fcfeffc83f8adaf6e  audio_state_dmatoggle.golden
cfe04e3ab91d24923baba69147ac5eae440ef8b64cd1cdbeb13d7041078bb9ed  audio_state_drpending.golden
b4069436f2832084562c0f8c2c2523386f3bda8309564ab5486986c3ed7b580a  audio_state_endis.golden
81a34f3e2347b70af6c761624138ed49d44f3f2f545deafbba7effe2220a034e  audio_state_idle100.golden
2f2e885a644ae35b3540e7c8b02ce37a1d6ce98fa57693dae5b4ed4dc451e3e1  audio_state_mainloop.golden
8a2b7b192a0a09695c8a6f2017b36f718e07c2daa0d3c8c2e0b735d776eea778  audio_state_peridle.golden
0d6921333b6fc99bdd298497942a6df150a8d698084cbb84bb7756b689f14d52  audio_state_sinewave.golden
eda549af3de17795458a0a7fec058aacc73c793aef484f1a76df692096749cca  audio_state_start.golden
```

101,300 records in total, 14 MB of text, every one 62 fields in D4's
fixed order. Every scenario is far inside D4's two-PAL-frame bound
(141,648 records); `idle100` is the 100-frame run sampled once per line,
31,200 records, as D4 requires.

Two witnesses worth quoting from the frozen bytes, because they are the
facts the ADR's two Gate 2 attempts turned on:

* **B-1** (`audio_state_b1witness`, cck `616c` then `616d`): channel 0
  in state 0 with `percnt` = 1 and `per` = `c8`; one colour clock later
  `percnt` = `c8`. A channel enters 000 with a stale counter, and the
  idle self-arc's reload is real work.
* **W4** (`audio_state_attachquiet`, cck `5ac8`): `per[1]` and
  `percnt[1]` BOTH take `a002`, the value `dat[0]` holds, **on the
  delivery clock itself** — the receiving channel's 000 self-arc
  consumes the delivery in the same colour clock. That is what makes
  the ascending order load-bearing.

## 3. Deviations (rule 14)

**D-1 — `am_chipset_init` gains the mask's line, although ADR-0041 D2
names reset only.** `am_chipset_init` does not call `am_chipset_reset`;
it memsets the struct and then writes every field whose canonical value
is not zero (`pot_open`, `pot_pin`, `joy_pins`, `ser_rxd`,
`ser_rx_prev` — the R0418 block says so in its own comment). A mask of
0 after init would still be sound and would converge after one colour
clock, but D1's placement argument — *two machines in the same state
must carry the same mask* — is exactly what the sibling line exists
for. One line, same file, same field; its own mutation (M7) is in §6.

**D-2 — `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` are NOT
edited.** D5 puts them in bounds so that the **measured** figure,
whatever it is, is what they state. Measured, three ways:

| toolchain | `sizeof(am_machine_t)` | `sizeof(am_chipset_t)` |
|---|---|---|
| host `gcc` | **1,319,000** (unchanged) | **8,056** |
| `aarch64-linux-gnu-gcc` | 1,319,000 (`_Static_assert`) | 8,056 (`_Static_assert`) |
| `aarch64-none-elf` (`build-rpi4`) | 1,319,000 — `main.c`'s own assertion compiles green | — |

The byte lands in existing padding, confirming Gate 2 attempt 2's C-4a
measurement. There was nothing in those two files to correct, and
editing them would have been a change with no reason (§6.5). This is
the first of these releases since R0428 for which the answer is "do not
touch the HAL", and it is only known because it was measured.

**D-3 — the two state files are NOT touched at Gate 3.** D5 lists
`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d as R0432's interim live
register, and Consequences specifies the rows (the ascending-order
convention row; the RTF-3 campaign row gaining "R0432 — target figure
owed"). The release document's own Gate plan assigns those to **Gate
5**. Writing them now would duplicate or pre-empt that step. Recorded
so Gate 5 does not find them already done, or half done.

**D-4 — ADR-0041 contradicts itself about the goldens' home, and Gate 3
chose rather than resolved.** D4 says `tests/machine/frozen/` twice,
with the reason that closes attempt 2's O-2; D5's file list and
Consequences still say `tests/machine/golden/`. Gate 3 used
`tests/machine/frozen/` — the later, reasoned text, and the name the
project's one existing golden already uses
(`tests/execution/frozen/rulez68k.golden`). The two stale mentions are
Gate 5's clean-text step, not a Gate 3 edit to ratified text.

**No MC68000 behaviour was uncertain at any point.** This release
touches no CPU instruction, no addressing mode, no CCR and no exception;
the only 68000 code involved is Commodore's own sinewave listing, used
as data. §6.4's stop-and-flag rule was not triggered. Every hardware
fact used is one of F-AQ1–F-AQ6 or ADR-0029 D2's ratified arc table.

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

* **R-1 — where the field sits.** `uint8_t aud_quiet` goes after
  `aud_datpend[4]`, at the end of the audio block. Every existing field
  keeps its offset (the cross-instance `memcmp` determinism suites
  compare whole structs), and it is where the reviewer measured it.
* **R-2 — the DMACON guard is ONE clause, not R0417's three.**
  node01A3 makes the OVRUN clear specific to a CLEAR of one named bit,
  so its guard is three clauses. Every DMACON write of either polarity
  can change `aud_on`, so narrowing this one would invent a rule the
  source does not state. The `reg ==` clause itself IS load-bearing:
  INTENA, INTREQ and ADKCON reach the same tail and must leave the mask
  alone.
* **R-3 — the AUDx clear sits BEFORE the inner `switch`.** It is the
  only position that is one statement for all six registers: AUDxDAT's
  branch `return`s from inside the switch (it owns its own
  `derive_ipl`), so a clear after the switch would miss the one
  register that can change the channel's state inside the write.
  Clearing early is always sound.
* **R-4 — `aud_requiet` is a function.** The predicate then exists
  exactly once, and "the re-derivation placed before the arc" is a
  one-line mutation rather than a rewrite.
* **R-5 — the goldens' home** (D-4 above).
* **R-6 — where a scripted register write lands.** Each scenario's
  script runs BEFORE the colour clock's `am_bus_elapse` and writes
  through `am_chipset_custom_write`, which costs no machine time
  (R0413's `chip_write` idiom, the only one that can write a register
  at an exactly known colour clock); the record is taken AFTER the
  elapse. Stated because the alternative would shift every scripted
  write by one clock and change every golden.
* **R-7 — the init line** (D-1 above).
* **R-8 — `-DAM_R0432_PREGATE`.** One accessor, one `#if`, and check
  mode refuses to run under it. It is what makes the goldens
  re-derivable from the parent commit by anyone, which under §7.3 is
  Reproducibility taking precedence over the tidiness of a file with no
  conditional in it. Returning 0 from check mode under the macro would
  have been a green run that asserted nothing; it returns 2 and says
  why.

## 5. Test-authoring bugs found and fixed — recorded, never silently corrected

**One, and mutation testing found it rather than a failing run — which
is the more useful half of this section.**

**The reset assertion could not see the reset line.** The first
mutation pass applied all ten of D5 obligation 10's mutations and
**nine were caught. "Reset leaving the mask 0" survived with ZERO
failures.** The reason is not the mutation and not the implementation:
the check was taken after `am_machine_reset`, and `am_machine_reset`
ends with `am_cpu_reset`, whose four reset-vector bus cycles cost
**eight colour clocks**. On each of those the mask is not `0x0F`, so
`aud_tick` does not take its early return, every channel's arc runs and
`aud_requiet` re-derives all four bits — repairing the mutated reset
before any assertion could observe it.

The fix is the ADR's own word: obligation 2 asks for the value
`aud_quiet == 0x0F` **after `am_chipset_reset`**, *directly*. The group
now calls `am_chipset_reset(&m.chipset)` on a deliberately dirty
machine and asserts with **no colour clock in between**; the mutation
then fails exactly one check, and the check's message says why the
instant matters. The `am_machine_reset` assertion is kept as a separate,
weaker claim, with a message that no longer implies more than it tests.

This is the same class R0431 recorded ("the reset assertion ran on an
already-clean clock") in a new disguise — there the state was already
correct, here the machine repaired itself before the assertion — and it
is precisely what Gate 2 attempt 2's C-2 anticipated when it said the
soundness direction alone would not catch this and asked for a direct
post-reset check.

**No implementation defect was found by the suite.** That is a claim
that deserves suspicion rather than credit, which is what §6 is for.

## 6. Mutation testing

Each mutation was applied to a working tree, the affected suites
rebuilt and run, the failing counts recorded, and the source restored
and verified byte-identical afterwards (`md5sum -c`: OK for all three
touched sources, before and after every pass).

| # | mutation | caught by | failing checks |
|---|---|---|---|
| **M1** | the DMACON invalidation removed | the goldens, soundness, **and R0413's own suite** | quiescence **55**, audio_dma **98** |
| **M2** | the AUDxPER invalidation removed (six-register rule made conditional on `index % 6 != 3`) | `audio_state_peridle` + soundness | quiescence **11** |
| **M3** | the AUDxDAT invalidation removed (`!= 5`) | `audio_state_direct`/`directip` + R0413's per-word interrupt group | quiescence **8**, audio_dma **8** |
| **M4** | the re-derivation placed BEFORE the arc | **completeness** on `endis` and `b1witness` | quiescence **8** |
| **M5** | the early return keyed on DMAEN instead of the mask (node00E1's case) | the goldens + R0413's direct-mode group | quiescence **13**, audio_dma **8** |
| **M6** | reset leaving the mask 0 | the DIRECT post-`am_chipset_reset` check — **and nothing else**; see §5 | quiescence **1** |
| **M7** | init leaving the mask 0 (D-1's own line) | the freshly-composed check | quiescence **1** |
| **M8** | the `aud_percnt == aud_per` term dropped from the predicate | the goldens, soundness, **and R0413's frozen assertion** *"the idle self-arc's [percntrld] keeps the period counter loaded"* | quiescence **11**, audio_dma **1** |
| **M9** | the mask snapshotted before the loop instead of read per iteration | `audio_state_attachquiet` + completeness | quiescence **4** |
| **M10** | `aud_attach` short-circuited to a direct store into `aud_per` | `audio_state_attachquiet` + soundness | quiescence **5** |
| **M11** | *(covered by M1/M5 — no separate DMAEN-shape variant survives)* | — | — |
| **M12** | the HAL `sizeof` figure edited without measuring (1,319,000 → 1,319,008) | **the compiler**, twice: `tools/check_rpi4_driver_syntax.sh` (inside `verify`) and the `build-rpi4` cross build | build failure |

**M8 is the one worth reading rather than counting.** Dropping the
third term of the predicate is caught not only by this release's own
instruments but by **an assertion R0413 froze two releases ago** — *"the
idle self-arc's [percntrld] keeps the period counter loaded, ready for
the next entry"*. That is the strongest available evidence that
attempt 1's B-1 was a real finding and not a theoretical one: the
ungated model's suite already knew.

**M1 is the second.** Removing the DMACON invalidation turns 98 of
R0413's own 230 checks red. A gate that missed the enable would not
have been a subtle regression.

## 7. The sweep, and what it found

ADR-0041 D5's full term list, run at the implementation commit across
`src/`, `include/`, `tests/`, `docs/adr/` and both state files:

```
LC_ALL=C grep -rn -aE "aud_tick|aud_quiet|no enable gate|freeze switch|AUDxON|percntrld|every colour clock|fifty-seven|FIFTY-SEVEN|order among" \
  --include=*.c --include=*.h --include=*.sh --include=*.md \
  src include tests docs/adr CUSTOM_CHIPSET_MILESTONE_STATE.md CORRECTNESS_CAMPAIGN_STATE.md
```

**213 hits across 22 files.** Every one dispositioned, by family where
a family is honest and site by site where it is not.

### `fifty-seven|FIFTY-SEVEN` — the eight D5 predicted, exactly

| site | disposition |
|---|---|
| `src/machine/am_chipset.c:527` — *"every one of their fifty-seven fields has its own line here"* | **CHANGED**, as D5 requires. The COUNT is ADR-0029 D1's field count (14 × 4 + adkcon) and R0432 does not change it — `aud_quiet` is ADR-0041's field, derived rather than modelled. What became false is the sentence AROUND the count, because the block gained a line the count does not cover. Re-worded to *"fifty-seven fields PLUS R0432's MASK"*, with the reason stated in place. |
| `include/aminds/am_chipset.h:62` — *"fifty-seven more scalars"* | **VERIFIED TRUE, unchanged**: it is R0413's own summary of R0413. |
| `include/aminds/am_chipset.h:1713` — *"the eleven cross-instance memcmp suites cover all fifty-seven fields for nothing"* | **VERIFIED TRUE, unchanged**: they do cover all fifty-seven, and now a fifty-eighth as well. The sentence claims coverage, not exhaustiveness. D5 predicted "prose, unchanged" and that is correct. |
| `tests/machine/test_audio_dma.c:448, 575, 1994, 2016, 2036` (five) | **UNCHANGED, and verified still green**: the two reset assertions ENUMERATE the fields explicitly (`:561-571`, `:2003-2013`) and neither list contains `aud_quiet`, so a mask of `0x0F` cannot turn them red; the memcmp claims coverage, and both instances carry the same mask. The file is out of bounds twice over and was not touched. |

### `no enable gate` / `freeze switch` / `order among`

| site | disposition |
|---|---|
| `src/machine/am_chipset.c`, `aud_tick`'s header — *"No enable gate wraps this loop… not a freeze switch like SPREN"* | **ANNOTATED, NOT DELETED**, as D5 requires. Every word stays true and is sharpened: the gate is keyed on QUIESCENCE — state 000 AND DMA off AND `percnt == per` — never on the enable, and the node00E1 case the sentence protects is asserted (G8). |
| `src/machine/am_chipset.c`, `aud_tick`'s header — *"THE ORDER AMONG THE FOUR CHANNELS IS FREE… a back-up latch neither channel's arcs read within the same colour clock"* | **CORRECTED**, the significant edit of the release. The reason was false; the order is ASCENDING and load-bearing; the divergence witness and the second (R0432) dependency are both stated. |
| `docs/adr/0029-audio-dma.md:169` — D7's *"their order among themselves is FREE — stated, not accidental"* | **AMENDED, in place and dated 2026-09-04** — a ratification act of its own, not an annotation, with the witness, what survives unamended, the convention row owed at freeze (owner and trigger), and the reusable lesson. |
| `docs/adr/0031-disk-dma.md:294,299` and `tests/machine/test_disk_dma.c:1267` — *"order between aud_tick and dsk_tick is FREE"* | **VERIFIED TRUE, left**: that is STAGE order inside `am_chipset_tick`, a different claim from the channel order inside `aud_tick`, and R0432 does not touch it. |
| `include/aminds/am_chipset.h:3436-3452` and `src/machine/am_chipset.c:7706, 7740` — aud_tick's placement relative to the derive block, the CIA streams and `bpl_tick` | **VERIFIED TRUE, unchanged**: R0432 changes nothing about where the stage runs. |

### `aud_tick`

| site | disposition |
|---|---|
| `tests/check_blitter_structure.sh:35-40, 83-85` — the ordered list of `*_tick(chipset` calls in `am_chipset_tick`, and the comment *"aud_service IS aud_tick's transfer point (aud_tick calls nothing else that touches memory)"* | **VERIFIED TRUE, unchanged, and re-run green.** `am_chipset_tick` is not touched, so the ordered grep is unaffected; `aud_requiet` touches only chipset scalars, so "nothing else that touches memory" survives. |
| `tests/check_denise_structure.sh:180` | **UNAFFECTED**, re-run green. |
| `docs/adr/0028-sprite-dma.md:9`, `docs/adr/0036-blitter.md:135, 566, 724, 805, 841, 912`, `include/aminds/am_chipset.h:2276`, `src/machine/am_chipset.c:4691-4694` — `aud_tick`/`aud_service` as a `dma_slot_taken` writer | **VERIFIED TRUE, left**: the writer is `aud_service`, which a quiescent channel could never reach anyway (its early return precedes the assignment), so the single-writer-per-colour-clock invariant is untouched. ADR-0028 and ADR-0036 are outside D5's named ADR targets and are not annotated — the R0429/R0431 precedent. |
| `src/machine/am_chipset.c:6063`, `:7926`, `docs/adr/0036-blitter.md:724` — `changed` threading and the derive block | **VERIFIED TRUE**: `aud_tick` still takes `&changed` and still feeds the first derivation point. |
| `docs/adr/0042-denise-quiescence-gate.md` (3) | **LEFT**: R0433's own ADR, outside D5's bounds. Its Gate 2 inherits attempt 2's O-5 lesson (an ordering-freedom claim must be re-tested, not inherited) — now demonstrated, not merely predicted. |

### `AUDxON` and `percntrld`

Twenty-eight hits in `src/machine/am_chipset.c` (4742–4908) and
`include/aminds/am_chipset.h:819, 2865` are **ADR-0029 D2's arc
transcription and its glossary, untouched and still exact** — R0432
changes no arc, no cause and no action. Three new hits are this
release's own comments. `CUSTOM_CHIPSET_MILESTONE_STATE.md:430` is the
SRC-5 row (the 010→011 attach-interrupt gate), unaffected.

### `every colour clock`

Sixteen hits outside the audio engine — `test_serial_uart.c` (4),
`test_blitter.c` (3), `am_bus.c`, `am_timing.h`,
`test_timing_master_clock.c`, `test_interlace_timing.c`,
`test_denise_sprites.c`, `docs/adr/0040`, `include/aminds/am_chipset.h`
(3) — **FALSE POSITIVE, named as a family**: every one is a different
engine's or the clock's own per-CCK property, and none of them can be
falsified by an audio change.

### `aud_quiet`

**Zero hits outside this release's own files**, which is the expected
result for a field that did not exist before this commit.

**`CLAUDE.md`: zero hits** for every term.

## 8. Verification

| check | before (main `689e5e2`) | after |
|---|---|---|
| `cmake --build build --target verify` | **28,205 [PASS] / 0 [FAIL]**, exit 0 | **28,324 [PASS] / 0 [FAIL]**, exit 0 |
| the delta | — | **+119, exactly the new suite's own checks**; no frozen suite moved |
| `tests/check_bus_discipline.sh` | green | green |
| `tests/check_denise_structure.sh` | green | green |
| `tests/check_blitter_structure.sh` | green | green |
| `tests/check_no_dynamic_allocation.sh` | green | green |
| `cmake --build build-rpi4` (aarch64-none-elf) | green | **green** — `main.c`'s two `_Static_assert`s evaluated; `sizeof(am_machine_t)` still 1,319,000 |
| `test_audio_dma` (R0413's 230 checks) | green | **green, file unmodified** |
| `timed68k` R0365 bit-identity | 26,916,013 steps / 134,782,603 CCK | **unchanged** |

*(The verify figure is 28,324 rather than the 28,320 of commit
`70c02ed`'s message: the reset-group repair of §5 added four checks
after that commit was written.)*

**ADR-0041 D5 obligation 4 — the R0396 non-interference trace.** The
bus trace records granted CPU bus cycles only and is BLIND to audio DMA
(attempt 1's C-5 re-label), so what it proves is non-interference and
nothing more. Procedure: one PAL frame with channel 0 playing, the CPU
free-running, the trace attached, at **two offsets** (audio enabled at
colour clock 0 and at 113 of the line, so the fetch slots sit
differently relative to the CPU's own accesses); the full record stream
— `cck`, address, `waits`, `published_n`, `kind`, `is_write`, `width`,
`cls`, `e_wait`, `steal_wait` — dumped and diffed between a build of
`d7e0a51`'s engine and a build of `70c02ed`'s.

**Result: 35,258 records at each offset, 0 dropped, and the two dumps
are IDENTICAL.** The harness lives in the session scratchpad only; it
creates no repository file, D5's bounds naming none.

## 9. The host figure (obligation 8) — the HOST PROXY, not a target figure

`timed68k`, Release (`-DCMAKE_BUILD_TYPE=Release`), same host, same
session, three runs each, the guest's own 134,782,603 colour clocks:

| | run 1 | run 2 | run 3 | **median** | ns/CCK |
|---|---|---|---|---|---|
| **before** (`d7e0a51`) | 8.602 s | 8.588 s | 8.695 s | **8.602 s** | **63.82** |
| **after** (`70c02ed`) | 7.737 s | 7.748 s | 7.743 s | **7.743 s** | **57.45** |

**Saving: 0.859 s, or 6.37 ns/CCK of 63.82 — 10.0 %.** ADR-0041's
Context expected ≈ 7.00 ns/CCK from the `NO_AUDIO` attribution variant;
the gate recovers **91 %** of that, the remainder being the mask's own
load and compare and the four channels' brief non-quiescent windows at
the guest's start. Speed against real Amiga time: **4.42× → 4.91×**.

**This is the host proxy and is labelled one.** ADR-0041 D5 obligation
9's target figure — the same guest on the Raspberry Pi 4 reference
hardware — is owed to RTF-3's shared validation campaign and is
**Francesco's session alone**. None of it was attempted, simulated or
estimated here.

## 10. Bare-Metal Target Validation this release will eventually need

Named, not performed (Manifest §5.5):

1. The R0362 guest under `aminds_rpi4_boot.elf` on the reference Pi 4,
   wall clock per modelled second, before and after this change, folded
   into RTF-3's shared campaign (obligation 9).
2. Confirmation that the `_Static_assert` on `sizeof(am_machine_t)`
   holds in the image actually booted — the cross build compiles it
   here, which is the strongest host-side evidence available and is not
   the same thing as running it.

Nothing else. The gate adds no register, no bus participant, no
interrupt and no HAL surface.

## 11. What could not be done, and what is left open

* **The target figure** (above) — Francesco's, by rule.
* **The state-file rows** — Gate 5's, per deviation D-3.
* **ADR-0041's two stale `tests/machine/golden/` mentions** — Gate 5's
  clean-text step, per deviation D-4. Gate 3 does not edit ratified
  decision text.
* **`CLAUDE.md`'s `effortLevel` claim** — outside this release's bounds,
  carried forward for the twelfth time.
* **Nothing was left uncertain about MC68000 or Amiga hardware
  behaviour.** No §6.4 stop-and-flag was required.
