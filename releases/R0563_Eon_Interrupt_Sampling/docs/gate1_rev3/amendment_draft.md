# ADR-0023 Amendment A3 (R0563, Gate 1 revision 3): the register-write window costs nothing while it is closed. CC-41's representation in the new machine is re-decided; its convention is not

**Status: RATIFIED by Francesco 2026-11-21** ("ratifico, tutte a (Recommended)", as received: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a). It was PROPOSED 2026-11-21 at Gate 1 revision 4, after the blind Gate 2 (PASS WITH CONDITIONS C-1..C-8, all applied; `docs/gate2_a3_blind_review_1.md`, `gate2_response_a3_1.md`). Gate 3 (on Opus, his R7 a) writes A3 into `docs/adr/0023-interrupt-backbone.md` and the annotations of A3.6, RATIFIED in place of PROPOSED.

**Revision history:**
- **Revision 3** (`a61d16bf`) was reviewed blind at Gate 2 attempt 1 on Opus 5.5: PASS WITH CONDITIONS C-1..C-8, notes N-1..N-9 (`docs/gate2_a3_blind_review_1.md`, commit `2b4a3a81`).
- **Revision 4** applies every condition. The map, condition by condition and note by note, is `gate2_response_a3_1.md`.

**Model in force:** Opus 5.5 (see `analysis.md`, header).

**Why.** Francesco's decision of 2026-11-21, as received: **"b: subito al Gate 1"**. The option it chose read: *a new design with no per-step and no per-colour-clock cost when no window is open; it changes fields that enter the hash, so it needs an amendment of ADR-0023 A2, a blind Gate 2 and his ratification.*

**Companion files** (all in `releases/R0563_Eon_Interrupt_Sampling/docs/gate1_rev3/`):
- `analysis.md`: where the cost lives today;
- `spec_delta.md`: the Gate 3 obligations and the prototype's measurements;
- `domande.md`: his questions, in Italian.

---

## 0. FORM: why "Amendment A3", and why the A2 text is annotated, not rewritten

**A2 is RATIFIED** (2026-11-18, "ratifico, tutte a (Recommended)"). In this repository a ratified decision is changed by a **new, numbered amendment** that annotates the earlier text in place:
- ADR-0036 Amendment A3 (R0549) marks D5's and C-BL1's ratified text "[Amendment A3 (R0549), RATIFIED ...: superseded in part ...]" (`docs/adr/0036-blitter.md:133`, `:488`, `:784-788`), and A4 (R0556) follows A3 the same way.
- ADR-0085 carries A1-A4 in sequence (`docs/adr/0085-denise-behind-by-the-queue.md:454`, `:471`, `:505`, `:515`).
- The other forms do not fit:
  - "A1.1"-style numbers are **sections** of one amendment (`docs/adr/0052-real-time-governor.md:379`; `docs/adr/0037-denise-playfield.md:1142`);
  - an **Erratum** is "words only, not a re-ratification" (`0037:1195`).
  - A2's own "revision 1, revision 2" were drafts **before** ratification, and its revision history is closed by the ratification line.

So this is **Amendment A3**. It is written for `docs/adr/0023-interrupt-backbone.md`, after A2. **A2's text is not rewritten:** each sentence that states the representation receives an annotation (A3.6). If Francesco prefers the label "A2 revision 3", nothing but the heading changes.

---

## A3.1: What does NOT change (A2's convention, ratified, restated so that it is not reopened)

1. **CC-41 and L = 3 CCK** (A2.4). A level change caused by a register write is hidden from every sample earlier than t_w + 3, per changed bit, for rises and falls alike (D-A2.1).
2. **The three register writes** (A2.3 "Terms"): CPU or Copper INTREQ and INTENA writes, and the direct-mode AUDxDAT entry. The three note sites stay in place, after R0530's PORTS/EXTER re-assert (`src/machine/am_chipset.c:2064`, `:2674`, `:2676`). Chipset events keep H-7's boundary timing (D-A2.3).
3. **The sample point** (D-A2.2): the request CCK of the CPU's last bus cycle if the clock still reads the last executed step's end stamp, and the poll's own CCK otherwise. `cpu_req_cck` and `cpu_req_end` are kept exactly, where A2 writes them (`src/machine/am_bus.c:601`; `src/machine/am_machine.c:579`, `:804`).
4. **The merge, and the retire by a poll only** (D-A2.4; G2 C-1). The read comes before the retire (M14). A window is never dropped by the clock.
5. **D-A2.5** (an enable held, not the event), **D-A2.6** (STOP included), **D-A2.7** (reset clears the window).
6. **The Frozen Reference and its correction.** These are unchanged byte for byte:
   - `reference/corrections/R0563_register_write_latency.patch`, sha256 `6411b260a8b6c8cb825f1acb2d286aafc1be359076085d6aad5eca7ed77bbbf8`;
   - the tag `frozen-reference-r0563` (local, on `fd7ba175`);
   - `MANIFEST.sha256` and the README row;
   - T-REFGUARD and the R0531/R0549/R0551/R0556/R0557 guards' counts.

   Section A3.3 D-A3.7 gives the reason.
7. **What the guest sees.** These are unchanged:
   - the goldens (`golden/*/manifest.txt`, including their `machine fd7ba175` line);
   - the 70 changed F lines;
   - END `afad6b6db3edfa06` (Workbench 1.3), `c2ef45e269d68d29` (Capricorn One), `6bbc51705a9f06ba` (State of the Art);
   - *Spooky Town*'s END `3b92cdefa8e8d178`;
   - *Eon*'s wolf part at field 4913, late 0.

   The scratch prototype measured all of them (`spec_delta.md` section 6).

---

## A3.2: The problem, stated exactly (from `analysis.md`)

A2's new machine pays for an open window **on every step and every colour clock**, open or not:
- the poll's fast path grows from 3 to 18 instructions on the board compiler's image, three of them stores (`/home/francesco/aminds-build/t10-stack-invest/evidence/stack_poll_disasm.txt` against `shipped_poll_disasm.txt`);
- `am_chipset_tick` stores `ipl_clock` on every colour clock (`src/machine/am_chipset.c:8091`).

**Where that lands.** While the 68000 is STOPPED, one step is one colour clock (`am_machine.c:584-606`), so both costs land on every CCK of exactly the fields where the shipped machine has no margin. On the board, rule L failed on *Spooky Town* at t = 10 (-46,940 us) and t = 120 (-8,872 us); the shipped machine reads -1,810 us and -2,204 us there (`evidence/board_inst_delta_vs_steps.txt`). On the host, A2 costs +4.53 % in the stopped-all-field fields against +0.21 % over the title (`evidence/host_field_time_ab.txt`).

**What the analysis found** (`analysis.md` section 3):
- `ipl_poll_cck` and the masks-zero test are redundant with `ipl_hold_until != 0` (invariant I1; measured: 0 violations);
- `ipl_clock` is a per-CCK copy of `timing.cck` kept only for the rare note.

---

## A3.3: The decision (the NEW MACHINE only)

**D-A3.1: One sentinel.** In the new machine **a window is open if and only if `ipl_hold_until != 0`**. Nothing else is consulted to decide the no-window case.

**D-A3.2: `ipl_poll_cck` is removed from the new machine.**
- Its one reader was the merge test `ipl_hold_until <= ipl_poll_cck` (`am_chipset.c:278`). The test becomes `ipl_hold_until == 0`, which is equivalent under **I1**: `ipl_hold_until == 0 || ipl_hold_until > ipl_poll_cck`. I1 holds by `am_chipset.c:1103-1105`, by N-3 and by D-A2.7 (`analysis.md` section 3 item 1).
- `am_chipset_ipl_polled` keeps its retire (`:1103-1110`) and loses only its store (`:1102`).

**D-A3.3: `ipl_clock` is removed. The note reads the machine's clock where the write happens.**
- `am_chipset_t` gains a **wiring pointer**, `const struct am_timing *ipl_clock_src`, in `ipl_clock`'s place. It is set once by a new `am_chipset_attach_clock(chipset, timing)`, called at **the one wiring site**, `am_machine_init` (`am_machine.c:70-83`; ADR-0015 Decision 1), beside `am_memory_attach_timing` (`:114`). This is the pattern by which memory reaches Master Machine Time (`am_memory.c:968-977`, `memory->timing`).
- `am_chipset_init`'s memset leaves it NULL (`am_chipset.c:301`). `am_chipset_reset` does not touch it: wiring survives a reset, as `bus->timing` does (`am_bus.c:518`: "`timing` and `chipset` are deliberately NOT" reset).
- `ipl_note_write` computes `t_w` as `ipl_clock_src->cck`, where A2 read `ipl_clock`.
- **NULL (no clock attached)** exists only for a standalone chipset, which no poll reads (`am_chipset_ipl_at`'s one caller is the poll, A2.5's grep). In that state the note stamps 0.
  - **Inside a machine it is a wiring state with no hardware analogue**, exactly what `machine_wiring_is_sound` exists to exclude (ADR-0025 Consequences, `docs/adr/0025-agnus-skeleton.md:362-375`). **The predicate excludes it** [G2 C-2].
  - Every file defining `machine_wiring_is_sound` gains `m->chipset.ipl_clock_src == &m->timing`. This is pointer IDENTITY, not non-NULL, because ADR-0025's hazard is divergence (`:388-392`): here, the tick's `timing` argument against the attached clock. Today 13 files define it; Gate 3 derives the list by grep (spec 3.6).
- **The pointer's scope** [G2 C-1]. Its only reader is `ipl_note_write`. It gives the chipset no new route to `timing->standard`, the beam position or any other timing field:
  - `am_chipset_custom_write` still reads no timing;
  - ADR-0033's reasoning stays true, that START is consumed by the per-line stage and VPOSR is read through `am_chipset_beam_read`.

  `check_ipl_text.sh` holds it: `ipl_clock_src` appears only in its declaration, in `am_chipset_attach_clock`, in `ipl_note_write` and in `am_chipset_state_equal`'s offsetof (spec 3.4).
- **This is a change of component coupling, not only of representation** [G2 C-1]. ADR-0033 recorded "the chipset holds no pointer (the standing constraint)" (`docs/adr/0033-ports-potentiometers.md:77-78`, `:108-114`). R0518's `den_rec` (`include/aminds/am_chipset.h:2823`) already relaxed it without annotating ADR-0033. A3 makes the relaxation explicit and annotates ADR-0033 (A3.6 item 11).
  - Under §6.3 it is Francesco's to accept, and `domande.md` Q5 puts it to him.
  - The alternative that keeps the chipset pointer-free is A'' (A3.7 item 3).
- **Equal to A2 wherever a write can occur.** By N-3, A2's `ipl_clock == timing.cck` at every CPU transfer and every Copper MOVE (`enter_one_cck` ticks the clock, `am_bus.c:109`, then the chipset, `:130`). A2's single exception is the interval inside the RESET instruction between `am_chipset_reset`'s zeroing (`am_chipset.c:444`) and the next tick, in which no write can occur (D-A2.7; the comment at `am_chipset.c:441-443`). There A2 would have stamped 0 and A3 stamps the true CCK. A direct test call of `am_chipset_custom_write` straight after a bare `am_chipset_reset` is the only way to reach it, and the spec's T-EQUIV case 4 pins what A3 does there. After `am_machine_reset` both are 0 (`am_machine.c:214`, `:219`).
- **The per-CCK store at `am_chipset.c:8091` is deleted.**

**D-A3.4: The poll's fast path is the shipped poll, instruction for instruction.**
- **The new poll** (`am_machine.c:465-484` replaced) is:

  ```
  if (machine->chipset.ipl_hold_until == 0u) {
      level = machine->chipset.ipl;            /* no window: the eager level; nothing stored */
  } else {
      sample = (cpu_req_end == timing.cck) ? cpu_req_cck : timing.cck;   /* D-A2.2, unchanged */
      am_chipset_ipl_at(chipset, sample, &level);     /* unchanged text, status checked */
      am_chipset_ipl_polled(chipset, timing.cck);     /* after the read (M14), status checked */
  }
  ```

  The sample is computed **inside** the open branch only.
- **The `initialized` test goes.** The shipped poll's `chipset->initialized` test (`am_chipset_ipl`, `am_chipset.c:1061`) is not in the fast path. It cannot fail there:
  - `machine_step` returns at `am_machine.c:409` unless `machine->initialized`;
  - `am_machine_init` sets that only after `am_chipset_init` succeeded (`:66`, `:174`);
  - **in `src/`**, the chipset's only writer of `initialized` is `am_chipset_init` (`am_chipset.c:301` memset, `:418` set to 1). A test, `tests/machine/test_iack_esync.c:728`, clears it as fault injection, but after the poll and with the machine reseeded afterwards (`:739-761`, `:888`), so Q1 (a) does not affect it [G2 N-1];
  - `am_machine_shutdown` clears the machine's flag and not the chipset's (`am_machine.c:832`).
- **The branch replaces that test.** The fast path is therefore one load, one branch and the `ipl` load: **the shipped poll's three instructions, with the test replaced** (Q1 a). Keeping the test costs +2 instructions per step (Q1 b).
- **The slow path is A2's code.** It is taken only at the polls that find a window open. A window lives from its write to the first poll at or after t_w + 3, so that is a few polls per level-bit-changing write. Gate 3 counted 117,981 such writes on *Workbench 1.3* in 6,000 fields, and 46,652 polls where the hold changed the level (record section 11).

**D-A3.5: The sample-point stamps are kept as A2 wrote them (a disclosed residual).**
- `cpu_req_cck` costs one store per CPU bus cycle; `cpu_req_end` costs one store per executed step. Neither is written while the CPU is stopped (`analysis.md` section 2).
- Neither can be derived after the fact (`analysis.md` section 3 item 4). Removing them would re-decide D-A2.2's sample point, which is ratified and is NOT reopened (Q3).
- On the board compiler's image `am_bus_cpu_cycle` is 208 instructions with and without the request stamp (`evidence/attrib_hot_symbols.txt`).

**D-A3.6: The hash, the exclusions and state equality** (the new machine; ADR-0069 D2).
- `line_barrier` group 3 (`am_machine.c:1307`) **drops `LH(cs->ipl_clock)` and `LH(cs->ipl_poll_cck)`**. It keeps `LH(cs->ipl_hold_until)` and the four masks/olds (`:1308`). Group 1 (`:1296`) is unchanged.
- The HASH-EXCLUSIONS table (`:1146-1230`) gains one line: `am_chipset_t.ipl_clock_src - host pointer (wiring)`, the form of `am_bus_t.timing` (`:1152`).
- `am_chipset_state_equal` (`:1625-1645`) skips the pointer's bytes as it skips `den_rec`'s: its third range is split around `ipl_clock_src`. A host pointer differs between two machines in the same state (the test harnesses compare `g_m` with `g_b`).
- **Consequence:** group 3 changes at every barrier, so **every barrier-hash pin moves again** (the list is in `spec_delta.md` section 4). That is the price the option disclosed ("changes fields that enter the hash").

  The pins cannot be kept by hashing stand-ins. `ipl_clock` equals `timing.cck` at a barrier, but `ipl_poll_cck` is the last poll's CCK, which no remaining field holds, and hashing a reconstructed value would be magic (§7.2).

**D-A3.7: The Frozen Reference keeps A2's representation.** The Reference is the readable statement of CC-41 and is corrected only by base plus patch when its BEHAVIOUR is wrong (ADR-0023 A1; `reference/README.md`, "The procedure"). This amendment changes no behaviour. So:
- the Reference keeps `ipl_clock`, `ipl_poll_cck` and A2's poll (`reference/src/machine/am_chipset.c:250`, `:263`, `:1139`, `:10416`; `reference/src/machine/am_machine.c:300`, `:304`);
- the seventh patch, its tag and its guards stand.

**Precedent:** R0559's lazy audio countdown changed the new machine's representation only (ADR-0041 A1; `git log -- reference/` has no R0559 commit) and was proved against the unchanged Reference by the Oracle and by a differential test. Its "Oracolo no" meant no Oracle row on the board, not no host Oracle (`releases/R0559_Lazy_Audio/docs/domande_ratifica.md:28-36`, `:58`) [G2 N-8].

**Consistency with the Oracle at ε = 0** [G2 N-8]:
- the Reference has no barrier hash;
- the cores Oracle's barrier prefix compares serial with cores, both the new machine;
- the cross-tree checks are output-level, plus the per-step trace, which prints only what both trees carry.

**The cost of this choice** is that the two trees no longer carry "the same functions" (A2.5, A2.10). R0563's structural check `check_ipl_text.sh` changes from "equal bodies" to "equal bodies except the declared lines" (`spec_delta.md` 3.4). Q2 offers the other choice (b): the same representation in both trees by a re-cut patch.

---

## A3.4: Equivalence (why the guest cannot tell)

Let A be A2's new-machine state and R this amendment's. Define the abstraction **alpha(A) = A minus {`ipl_clock`, `ipl_poll_cck`}, plus `ipl_clock_src = &timing`**. Claim: at every step boundary, `R == alpha(A)`, and every read the guest's future depends on returns the same value. By induction over the operations that touch the window:

1. **The poll, no window open** (`ipl_hold_until == 0`).
   - A: `am_chipset_ipl_at` returns `ipl` (masks zero, `am_chipset.c:1080`, `:1089`), then stores `poll_cck` and rewrites five zeros.
   - R: returns `ipl` and stores nothing.

   Equal level, and `alpha` equal.
2. **The poll, a window open.** The same code, minus the `poll_cck` store. Equal.
3. **A note.**
   - A's test `hold <= poll_cck` equals R's `hold == 0` (I1).
   - A's `t_w = ipl_clock` equals R's `ipl_clock_src->cck` (N-3, D-A3.3).

   The same merge arithmetic follows (`am_chipset.c:285-291`).
4. **Reset.** Both zero `hold` and the masks. R's pointer is wiring (D-A3.3).
5. **The tick.** It touches no window field in R. In A it writes `ipl_clock`, which is removed by `alpha`.

**The one difference, outside every guest path.** A direct `am_chipset_custom_write` straight after a bare `am_chipset_reset`, before any tick, stamps the window at `timing.cck` in A3 and at 0 in A2 (D-A3.3). The guest cannot reach that state:
- `am_machine_reset` rewinds the clock to 0 as well (`am_machine.c:214`, `:219`);
- the RESET instruction ticks before any write can follow (D-A2.7).

Gate 3 pins A3's value there (T-EQUIV case 4).

**The precondition, and the second class [G2 C-3].** The induction assumes that **the `timing` passed to `am_chipset_tick` is the attached clock**. In `src/` it is:
- the tick's only call site is `am_bus.c:130`, with `bus->timing`;
- `bus->timing` is wired to `&machine->timing` at `am_machine.c:83`;
- `timing.cck` has one incrementer, `am_timing_tick`, called only from `enter_one_cck`.

**Test harnesses that tick a machine's chipset with a private clock** differ. A2 stamps the tick's clock; A3 stamps the attached machine clock, which does not move in them:
- `releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_diff.c:294-295` ticks `g_m.chipset` with `g_clk`;
- `releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_equal.c:60` ticks with a caller's `t`;
- `tests/machine/test_audio_dma.c:1995` ticks a bench chipset with `&clock`; that bench is standalone, NULL, so it stamps 0.

**They cannot observe the difference.** None of them polls, so no sample ever reads the window. `test_audio_lazy_diff.c:185` hashes only the eager `c->ipl`, which A3 does not change. Gate 3 re-greps for `am_chipset_tick(` with a clock other than `bus->timing` and lists any other harness with the same reason.

**The claim above is therefore "at every step boundary the guest can reach, given the precondition".**

**I1 and N-3 are A2's own invariants.** N-3 is asserted by T14 (Gate 3 record section 10, M15). **Measured on the prototype** (`spec_delta.md` section 6):
- I1 and the mask equivalence: 0 violations in the Reference build;
- the per-step traces of the two trees: byte-identical over 543,191 steps;
- the F lines and END: equal on five titles.

**Measured at every barrier** [G2 C-7]. The reviewer built **alpha(A2)**: A2's own Gate 3 tree with only barrier group 3's `LH(cs->ipl_clock)` and `LH(cs->ipl_poll_cck)` removed. Its complete AMBAR2 barrier stream is **byte-identical** to the A3 prototype's on:
- R0522's T7(b) (`227aa4b7…`);
- *Spooky Town* 18,500 fields (`f420020d…`);
- *Eon* 5,700 fields (`cefbcb1d…`);
- *Workbench 1.3* 6,000 fields (`9d98b8a4…`);
- *Capricorn One* 12,000 fields (`30c8ad5e…`);
- *State of the Art* 12,800 fields (`fa49574a…`).

F lines and END are equal on all of them (`/home/francesco/aminds-build/r0563-g2a3-review/out/alpha_titles.txt`). This is the induction's claim, `R == alpha(A)`, checked directly at every barrier of every title. Gate 3 repeats it on the real implementation (spec 4.1).

---

## A3.5: The cost bound (from the code shape, for the board compiler: GCC 15.2, `-O3`, LTO)

| path | shipped | A2 (Gate 3) | **A3** |
|---|---|---|---|
| a STOPPED step (= one CCK): the poll | 3 | 18 (3 stores) | **3** (Q1 a) or 5 (Q1 b) |
| every CCK: `am_chipset_tick`'s head | 0 | +1 store | **0** |
| an executed step: the poll | 3 | 18 | **3** (Q1 a) |
| an executed step: the end stamp | 0 | +1 store | +1 store (D-A3.5) |
| a CPU bus cycle: the request stamp | 0 | +1 store (static size unchanged) | +1 store (D-A3.5) |
| a register write that changes a level bit | 0 | the note (~20) | the note, plus one pointer load |
| a poll with a window open | n/a | ~50 (`ipl_level_of` inlined) | the same |

**So on a stopped step A3 adds nothing, and nothing per CCK.** The stopped-CPU fields also contain executed steps (at t = 10, 1.76 M of 10.67 M steps), which carry D-A3.5's two stamps: an estimated 0.5-0.8 instructions per step on average (spec 5.3) [G2 C-8 item 1]. On stopped steps A3's only extra executions are the slow path at polls that find a window open, which only a Copper write can open while the CPU is stopped (D-A2.6).
- **On *Spooky Town*, the rule-L title** [G2 C-4]: the reviewer's instrumented prototype counted, over 6,100 fields, 46,554 slow-path polls (equal to the level-changing notes), **0 of them while stopped**, and 0 Copper notes. The t = 10 window (fields 251-500) had 1,284 slow-path polls (5.1 per field) and the t = 120 window (5751-6000) had 1,305 (5.2 per field), all on executed steps (`/home/francesco/aminds-build/r0563-g2a3-review/out/count.spooky.txt`).
- Gate 3 records the same count on the real implementation over *Spooky Town*'s full 18,500 fields and *Eon*'s 5,700, per spec 5.2's phases (spec 5.4).

**R0559's lesson** (a GCC loop split, `-fsplit-loops`, doubled `aud_arc` under a new conditional; `docs/research/t10_spooky_b/findings.md` item 4 on `research-t10b`). The new branch is not in a loop with a split candidate: the poll runs once per `machine_step`, which LTO inlines into `guest_run_kickstart`. Gate 3 still reads the board image:
- the poll region's instruction count;
- the absence of a window-field store in `enter_one_cck`;
- R0559's `r0559_audio_loop_split` check.

The static count is the acceptance criterion; the board's PMU and rule L are the reading (`spec_delta.md` 5).

---

## A3.6: What it amends: exact quotes and the annotation each receives

Form: `> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), PROPOSED 2026-11-21.]** ...`. RATIFIED replaces PROPOSED at his ratification. Quotations are of `docs/adr/0023-interrupt-backbone.md` at `d55e59aa`.

1. **A2.3 "Terms", t_w.** Quoted: "The chipset reads it from a copy of `timing->cck` that `am_chipset_tick` stores at its head (A2.3 D-A2.1; spec §2)."

   Annotation: *In the new machine the chipset reads it through `ipl_clock_src`, the machine's Master Machine Time attached at `am_machine_init` (D-A3.3); no copy is stored. The Reference keeps the copy (D-A3.7).*
2. **A2.3 "Terms", s, the poll's CCK.** Quoted: "the poll tells the chipset through `am_chipset_ipl_polled(chipset, p)`, which stores it as `ipl_poll_cck`; a later sample is never earlier than `p` ..., which is what lets D-A2.4 retire a window safely."

   Annotation: *In the new machine `p` is not stored. The retire compares `ipl_hold_until` with `p` as passed, and the merge test uses `ipl_hold_until == 0`, equivalent by I1 (D-A3.2).*
3. **D-A2.2**, "The poll first READS the level (`am_chipset_ipl_at`, a pure read) and only THEN records its own CCK (`am_chipset_ipl_polled`), which also retires a finished window."

   Annotation: *In the new machine the poll consults `ipl_hold_until` first. If it is 0 the level is `ipl` and nothing is called or stored. Otherwise the read and then the retire run as written (D-A3.4). The order is still load-bearing.*
4. **D-A2.4**, "(that is: `ipl_hold_until > ipl_poll_cck`, no poll has yet passed its end)" and "and, redundantly, by a write that finds `ipl_hold_until <= ipl_poll_cck`".

   Annotation: *In the new machine: `ipl_hold_until != 0`, and a write that finds `ipl_hold_until == 0`; the same windows (I1).*
5. **D-A2.7**, "clears the window (`ipl_hold_until`, `ipl_poll_cck`, the two mask/old pairs) and `ipl_clock`", and the invariant paragraph (N-3).

   Annotation: *In the new machine the window is `ipl_hold_until` and the two pairs; there is no `ipl_clock` and no `ipl_poll_cck`. N-3 becomes "the note's clock is `timing.cck`", which holds by construction. T14 stays in the Reference build; the new machine's form checks that `ipl_clock_src == &timing` after init and every reset.*
6. **A2.5**, "- **The new machine** gets the same rule in the same functions" (verbatim with its markup, `docs/adr/0023-interrupt-backbone.md:708`); and **A2.10**, "Nothing in the rule's design depends on which tree is measured: both carry the same functions." (`:800`)

   Annotation: *The same rule; from A3 on, not the same representation. The trees differ exactly in D-A3.1 to D-A3.6, and the difference is held by a structural check (spec_delta 3.4) and the per-step trace.*
7. **A2.9 item 5 (iii)**, "one more state and one more load per poll and per tick, no per-CCK work beyond one 64-bit store"; and **item 7**, "The poll's fast path is two loads and a compare (...). The tick stores one `uint64_t`."

   Annotation: *Measured after the fact as 15 instructions, 3 of them stores, per step, plus a store per CCK (`analysis.md` section 1). A3's table (A3.5) replaces these sentences for the new machine.*
8. **A2.10**, "The new fields enter the complete barrier hash by content (spec §3) ... every barrier stream changes."

   Annotation: *A3 removes two of the seven chipset fields from the hash and excludes the wiring pointer; every barrier stream changes once more (D-A3.6).*
9. **ADR-0015 Decision 10's banner** and **ADR-0013 D2** (A2.6 items 2-3): **no further annotation.** They describe the convention, which is unchanged.
11. **ADR-0033's standing constraint** [G2 C-1] (`docs/adr/0033-ports-potentiometers.md`). Quoted:
    - `:77-78`: "Nine members, 19 bytes, all scalars/arrays — no pointer (the standing constraint)";
    - `:108-114`: "`am_chipset_custom_write` has no `timing` in scope and can be given none: the chipset holds no pointer (the standing constraint), and the machine profile has exactly one owner (§15.6), so caching `standard` inside `am_chipset_t` is forbidden by this file's own recorded reasoning for VPOSR. The two places in the chipset that see `timing->standard` are the tick and `am_chipset_beam_read`."

    Annotation, at both places: *AMENDED IN PLACE by ADR-0023 Amendment A3 (R0563). The chipset is no longer pointer-free:*
    - *R0518 (ADR-0066) added `den_rec`, a host pointer to the open line record, without annotating this text;*
    - *from A3 the chipset also holds Master Machine Time as wiring, `ipl_clock_src`, attached once at `am_machine_init`.*

    *Its only reader is `ipl_note_write`, which takes a register write's CCK. `am_chipset_custom_write` reads no other timing through it, and nothing in the chipset reads `standard` or the beam through it, so the START/VPOSR reasoning above stands. `check_ipl_text.sh` holds the scope.*
12. **The new machine's header comments**:
    - `include/aminds/am_chipset.h:2920-2958`, the field block's description;
    - `:3320-3375`, `am_chipset_ipl`'s, `am_chipset_ipl_at`'s and `am_chipset_ipl_polled`'s contracts;
    - `src/machine/am_machine.c:465-474`, the poll's comment.

    Gate 3 rewrites them to describe A3. The Reference's copies stay.

---

## A3.7: Alternatives considered, ranked (properties (a)-(d) for each)

Each was scored on four properties:
- **(a)** the guest sees no difference (F lines, END, *Eon*);
- **(b)** the fields that change, and what that does to the pins and to the Reference;
- **(c)** the cost per stopped step and per CCK;
- **(d)** determinism.

1. **A, chosen: the sentinel plus the clock read at the write** (D-A3.1 to D-A3.7).
   - (a) Identical. Proved by I1 and N-3, and measured: traces, five titles.
   - (b) Two hashed fields removed and one pointer excluded; every barrier pin moves once; the Reference is untouched.
   - (c) **0 per stopped step and 0 per CCK** (Q1 a), or +2 per step (Q1 b); executed steps keep A2's two stamps (D-A3.5).
   - (d) Deterministic. The decisions read machine state only; the pointer is wiring.
2. **A', A without D-A3.3: keep `ipl_clock`'s per-tick store**, sentinel and `ipl_poll_cck` removal only.
   - (a) Identical.
   - (b) One hashed field removed; the pins move.
   - (c) 0 per stopped step **but +1 store per CCK**, on every CCK of every field. At about 0.8 cycles of room per CCK at t = 10 (`analysis.md` section 2), this is not "no per-CCK cost". **Rejected.**
   - (d) Deterministic.
3. **A'', the clock stamped by the writers instead of a pointer.** Memory's custom-register path stores `ipl_clock = memory->timing->cck` before `am_chipset_custom_write_offset` (`am_memory.c:843`), and `cop_execute` does the same before its MOVE (`am_chipset.c:4613`).
   - It is **the alternative that keeps the chipset pointer-free**, ADR-0033's standing constraint (Q5 b) [G2 C-1].
   - (a) Identical for the CPU and the Copper. **Different for a direct caller of `am_chipset_custom_write`**, which would read a stale CCK. 25 test files write the chipset directly (`grep -rln "am_chipset_custom_write\(_offset\)\?(" tests releases/R0563*/tests`), R0563's `chip_write` among them ("untimed, at the current ipl_clock: the Copper's place", `test_ipl_write_latency.c:265`). Those tests would need re-derivation. **Ranked below A.**
   - (b) as A.
   - (c) 0 per CCK; +1 store per register write and per Copper MOVE.
   - (d) Deterministic.
4. **A2 re-spelled with identical stored state** (the investigation's proposal (1): the fast path on `ipl_hold_until != 0`, keeping the `ipl_poll_cck` store and the tick's store).
   - (a) Identical.
   - (b) **No hash change.**
   - (c) About 5 per stopped step (the investigation's estimate) **plus 1 per CCK**. "Probably not enough" (the sitting notes); it fails the option he chose.
   - (d) Deterministic.
5. **A flag, with the CCK stamped by the tick only while a window is open.** The stamp is needed AT the write, so the tick would have to test the flag on every CCK: a load and a branch per CCK, worse than A2's one store. **Rejected.**
6. **The stopped CPU's poll moved out of the per-CCK loop** (batching the stopped colour clocks inside one step until the presented level can change).
   - (a) Not guaranteed. It changes the step's granularity, which the drivers observe:
     - ADR-0013 D2 clause (i), one CCK per stopped step (`am_machine.c:584-606`);
     - `am_machine_step`'s per-step tail: Paula delivery, the cores step end, the drain (`:355-392`);
     - the guest loop's line boundary between steps (`src/hal/rpi4/guest.c:1096`, `ks_boundary`, `main.c:2932`).
   - (b) Large.
   - (c) Under A the stopped poll is already the shipped poll, so for CC-41 this gains nothing. Its general gain (the stopped step's whole overhead) is a separate performance question.
   - (d) It would need its own proof.

   **Not for R0563**; registered as R-STOP-BATCH (A3.9).
7. **F2, a cheaper period-1 path** (R0559's t10b research, `docs/research/t10_spooky_b/findings.md` on `research-t10b`, "Proposals", F2): "even with F1, t = 10 sits at the budget edge on R0557's own code".
   - F2 is about the **audio** engine's cost in the period-1 fields, which are the same fields (`evidence/host_field_time_ab.txt`: 39 of the 79 period-1 fields have the 68000 stopped all field).
   - **It is a complement, not an alternative.** It would add margin to the fields where A2 removed it, but it would leave A2's +15 per step and +1 per CCK in place, on every title (Workbench 1.3 +1.7 % on the host, Gate 3 record section 13). It needs its own ADR-0041 amendment and research. It would also make R0563's acceptance depend on another release.
   - **Kept as its own row** (R-PERIOD1, A3.9), for after R0563 (Q4).

---

## A3.8: Scanline determinism (§4.4) and the §2.3.1 reading

- **The rule still reads and writes only bus-process state at the colour clock it runs** (A2.10). The new read is `timing.cck`, the bus process's own clock, at a register write, and it is not a cross-process read. Nothing line-granular reads the IPL (A2.5's grep).
- **Every input of every decision is machine state** (`ipl_hold_until`, the masks, the bus's stamps, `timing.cck`). The pointer is wiring, fixed for the machine's life. No host time is read.
- **The complete barrier hash still covers every field that affects the future:** `ipl_hold_until`, the masks/olds and `cpu_req_*`. The two removed fields are proved not to affect it (A3.4), and the exclusion carries its reason (ADR-0069 D2).
- **§2.3.1 / §2.3.2: applied.** The Reference is not touched (D-A3.7). The Perceptual Oracle at epsilon = 0 remains the check that the new machine equals the corrected Reference (§17.8).

---

## A3.9: Register (owner and trigger on every row)

- **R-IPL-STAMPS (new).** The two sample-point stamps cost one store per executed step and one per CPU bus cycle on every title (D-A3.5).
  - Owner: SIMD Paths' register (the milestone's performance rows).
  - Trigger: a board reading where executed-instruction fields, not stopped ones, are at rule L's bound; or a source that lets the sample point be derived (it would re-decide D-A2.2, which is his).
- **R-STOP-BATCH (new).** The stopped CPU pays a whole `am_machine_step` per colour clock (A3.7 item 6).
  - Owner: SIMD Paths' register.
  - Trigger: rule L failing again in stopped-CPU fields with A3 in place.
- **R-PERIOD1 (new; from `research-t10b`'s F2).** The period-1 audio path's cost (A3.7 item 7).
  - Owner: SIMD Paths' register.
  - Trigger: the same, or his choice to buy margin in those fields.
- **A2's rows** (H-7, CC-41 / R-IPL-LAT, R-IPL-EVENTS, R-IPL-REQPOINT, R-IPL-OVERLAP, R-IPL-STOP): **unchanged**.

---

## A3.10: Obligations on Gate 3

These are listed here; the detail is in `spec_delta.md`.
1. The new machine's change (D-A3.1 to D-A3.6), tests first.
2. The equivalence tests: T-EQUIV, T-DIFF widened, T14's two forms.
3. The structural check rewritten (3.4).
4. The re-pins, only after the Oracle passes.
5. The size pins.
6. The instruction budget, read on every delivered F image (its `-g` rebuild sha256-identical to it) against the same recipe from the base commit, by DWARF attribution [G2 C-6].
7. The per-phase host A/B, report-only [G2 C-5].
8. alpha(A2) equality of the barrier stream on five titles [G2 C-7], and the slow-path counts on *Spooky Town* and *Eon* [G2 C-4].
9. Every `machine_wiring_is_sound` gains the clock [G2 C-2].
10. The board rows outlined for Francesco.

**Nothing on the board is the session's.**

---

## A3.11: Questions for the ratification

These are in `domande.md` (Italian). Each question has a recommendation:
- **Q1:** the form of the fast path: (a) `initialized` replaced, 0 per step; (b) kept, +2 per step. *Recommended: (a).*
- **Q2:** the Reference: (a) untouched, which changes A2.5's and A2.10's ratified "the same rule in the same functions" to "the same rule, not the same representation" and weakens `check_ipl_text.sh` to "equal except the declared lines" [G2 C-8 item 4]; (b) the same representation by a re-cut patch. *Recommended: (a).*
- **Q3:** the residual on executed steps: (a) accepted; (b) re-decide the sample point. *Recommended: (a).*
- **Q4:** F2's place: (a) a separate row after R0563; (b) now. *Recommended: (a).*
- **Q5 [G2 C-1]:** the chipset gains a pointer to Master Machine Time, against ADR-0033's standing constraint (§6.3, a coupling change):
  - (a) accept it, scoped to `ipl_note_write` and held by `check_ipl_text.sh`, with ADR-0033 annotated;
  - (b) A'': the writers stamp the clock and the chipset stays pointer-free. The direct-write test harnesses would then be re-derived.

  *Recommended: (a).*

**Information, not questions:**
- **The models.** Gate 2 blind on Opus and Gate 3 on Opus, as for A2. His R7 (a) is the release's escalation, decided once.
- **The board rows.** They follow his standing rule: no row for a title whose PC pictures and sound equal a version already passed on the board. *Spooky Town*'s rule L row stays in every case.
