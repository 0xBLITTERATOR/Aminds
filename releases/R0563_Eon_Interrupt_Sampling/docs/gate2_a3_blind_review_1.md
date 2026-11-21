# R0563, Gate 2 attempt 1 on Gate 1 revision 3 (blind, Opus): ADR-0023 Amendment A3, PROPOSED

**Model in force:** Opus 5.5 (`claude-opus-5-5`), run as the `gate-architecture-review` subagent. `~/.claude/settings.json` sets `modelSettings.claude-opus-5-5.effortLevel: "high"`. The repository's `.claude/settings.json` has no model key. This is R0563's recorded escalation (his R7 (a)), not the Machine Timing override, so Fable does not apply. No fallback was observed.

**Bounds:** This is a review only. Nothing in the repository was modified. Scratch builds live only under `/home/francesco/aminds-build/r0563-g2a3-review/`. Nothing was run against the board. This verdict is a recommendation for Francesco's approval; it is not a gate-pass.

---

## Verdict: **PASS WITH CONDITIONS** (C-1 to C-8)

The core of A3 is sound. The sentinel plus reading the clock at the write is a faithful re-representation of A2's convention CC-41 on every path the guest can reach, and I proved it on the code beyond the draft's own evidence:
- I built a scratch **alpha(A2)**: A2's own Gate 3 tree with only barrier group 3 edited to drop `ipl_clock` and `ipl_poll_cck`.
- Its complete AMBAR2 barrier stream is **byte-identical to the A3 prototype's** on R0522's T7(b) script (`227aa4b7…`, the draft's figure) and on the full lengths of all five titles. F lines and END are equal as well.

So the re-pin has exactly the stated cause and nothing else moves. The cost claim also holds on the prototype's board-compiler image: the poll is 3 instructions, `enter_one_cck.part.0` is 2,796, and there is no store to a window field.

The conditions concern:
- an architectural constraint the draft does not cite (C-1);
- the project's own wiring-predicate rule (C-2);
- an incomplete "one difference" claim (C-3);
- one unmeasured title (C-4);
- a host criterion that is not well founded (C-5);
- how the board-image criterion is pinned (C-6);
- turning my alpha(A2) check into a Gate 3 obligation (C-7);
- the accuracy of the questions put to Francesco (C-8).

None of them sends the release back to Gate 0.

---

## Conditions

**C-1. The chipset gains a pointer to Master Machine Time, against a recorded standing constraint the draft does not cite (§6.3, §16.3, §15.6).**
- **Evidence.** ADR-0033 says: "Nine members … no pointer (the standing constraint)" (`docs/adr/0033-ports-potentiometers.md:77-78`). It then makes an architectural decision on that premise: "`am_chipset_custom_write` has no `timing` in scope and can be given none: the chipset holds no pointer (the standing constraint) … The two places in the chipset that see `timing->standard` are the tick and `am_chipset_beam_read`" (`:107-114`).
- **What A3 does.** D-A3.3 gives the chipset exactly that pointer (`amendment_draft.txt:77-82`). It cites ADR-0025's memory precedent (`am_memory.c:968-977`), and the pointer itself is defensible. But neither ADR-0033 nor the constraint is named. Also, `den_rec` (R0518, `include/aminds/am_chipset.h:2823`) already broke "no pointer" without annotating ADR-0033.
- **Required.**
  1. A3.6 gains an item that quotes ADR-0033 `:77-78` and `:108-114` and annotates them in place. The annotation names `den_rec` as the earlier relaxation and states that from A3 the chipset holds the clock as wiring.
  2. A3 scopes the pointer: its only reader is `ipl_note_write`. The chipset gets no new route to `timing->standard` or the beam, which keeps ADR-0033's START/VPOSR reasoning intact. `check_ipl_text.sh` (spec 3.4) gains the rule: `ipl_clock_src` appears only in its declaration, in `am_chipset_attach_clock`, in `ipl_note_write` and in `am_chipset_state_equal`'s offsetof.
  3. `domande.txt` puts this to Francesco as an explained item under §6.3, with A'' (writers stamp the clock) as the alternative. It is a change to component coupling, not only to representation.

**C-2. The wiring obligation is stated by predicate in this project, and A3 does not meet it.**
- **Evidence.** ADR-0025 Consequences: "every file defining `machine_wiring_is_sound` learns the new attach … The wiring predicate asserts **pointer IDENTITY** … the real hazard is divergence" (`docs/adr/0025-agnus-skeleton.md:362-375`, `:388-392`). The predicate is in `tests/machine/test_machine_interrupts.c:250-264` and 12 other files (`grep -rln "static int machine_wiring_is_sound" tests releases/*/tests`: 13 files).
- **Why it matters.** A3 introduces exactly the hazard ADR-0025 names: two paths to one clock, the tick's `timing` argument and `ipl_clock_src`. It also adds a silent fallback: with no clock attached, `t_w = 0` (spec 2.2 item 2). That is a wiring state with no hardware analogue, the very thing ADR-0025 says the predicate exists to exclude.
- **Required.** Spec 3.6 adds `m->chipset.ipl_clock_src == &m->timing` to every `machine_wiring_is_sound`, with the file list derived by grep at Gate 3. A3 D-A3.3 names the NULL→0 state as what the predicate excludes. T14's new form (spec 3.1) stays, as an addition.

**C-3. A3.4's "the one difference, outside every guest path" is incomplete.**
- **The second class.** A chipset ticked with a clock other than the one attached to it:
  - `releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_diff.c:294-295` ticks `g_m.chipset` with a private `g_clk` and writes INTREQ, INTENA and direct-mode AUDxDAT (`:400-403`, `:454-457`, note sites);
  - `test_audio_lazy_equal.c:60` ticks with a caller's `t`;
  - `tests/machine/test_audio_dma.c:1995` ticks a bench with `&clock`.
- **What differs.** A2 stamps the tick's clock. A3 stamps the attached machine clock, which does not move in those harnesses.
- **Why it is harmless there.** The harnesses do not observe the window. `test_audio_lazy_diff.c:185` hashes the eager `c->ipl`, and none of them polls.
- **Required.** A3.4 states the precondition: `am_chipset_tick`'s `timing` is the attached clock. In `src/` this holds because the tick's only call site is `am_bus.c:130`, with `bus->timing` wired to `&machine->timing` at `am_machine.c:83`. A3.4 then lists these harnesses and why they cannot observe the difference. Spec 3.6's "Expected NOT to change" list carries that reason for R0559's tests.

**C-4. The "no slow path while stopped" claim is unmeasured on *Spooky Town*, the rule-L title.**
- **Evidence.** A3.5 (`amendment_draft.txt:172`) rests on "0 level-changing Copper writes in four titles". Those four are *Workbench 1.3*, *Capricorn One*, *State of the Art* and *Eon* (`docs/gate3/gate3_record.md:114-121`); *Spooky Town* is not among them.
- **My count** (instrumented copy of the prototype, scratch, 6,100 fields):

  | phase | slow-path polls | per field | while stopped |
  |---|---:|---:|---:|
  | whole run | 46,554 (= the level-changing notes) | | **0** |
  | t = 10 window (251-500) | 1,284 | 5.1 | 0 |
  | t = 120 window (5751-6000) | 1,305 | 5.2 | 0 |

  Copper notes: **0**. So the claim holds where I measured.
- **Required.** Gate 3 records this count on the real implementation, over *Spooky Town*'s full 18,500 fields and *Eon*, per spec 5.2's phases. A3.5 cites that count instead of the four-title one.

**C-5. The +1.0 % host criterion is below the instrument's resolution, and its consequence is incoherent.**
- **Evidence** (`evidence/prototype_host_ab_per_phase.txt`). Within one regime, the 68000 stopped all field, A3 against base reads:
  - **+0.65 %** on the 39 period-1 fields;
  - **−4.05 %** on the other 72 (computed: (208.85 − 99.73) / (212.82 − 99.09) − 1).

  That is a 4.7-point spread between subsets running the same code path. The whole title reads −1.37 % and *Workbench 1.3* −2.29 %; both are layout. A ±1 % threshold can pass or fail on layout alone. The ±1 % noise figure in Gate 3 record section 13 is run-to-run noise, not layout bias, and taking the minimum over runs does not remove layout bias.
- **The contradiction.** Spec 5.2 calls the threshold a criterion, but spec 6 item 7 says "a miss … is not a rework".
- **Required.** Either:
  - (a) make the host A/B report-only, with the board-image static count (5.1) as the criterion and rule L as the reading; or
  - (b) define the threshold against a measured layout control: base against base with an inert layout perturbation, on the same phases, and the criterion is "within that A/A′ spread".

  Either way, `domande.txt` says plainly that the prototype already reads above +1.0 % on the period-1 set.

**C-6. Pin the board-compiler static criterion to the images of record, and to a base rather than to literals.**
- **Evidence.** Spec 5.1 counts on "the F *Spooky Town* configuration … rebuilt with `-g`", and treats byte identity to the delivered image as past evidence: "as `evidence/identity.txt` shows for the investigation's images". The prototype was not compared (spec 6 item 6). The literals 3, 2,796 and 208 are the shipped image's.
- **Required.**
  1. For **each image delivered** to the sitting (the single R0563 F image and, if stacked, the stack F image), the `-g` rebuild's `kernel8.img` sha256 must equal the delivered image's (identity.txt's method).
  2. Each count is compared with **the same recipe built from Gate 3's base commit without A3**, so that a release merged first does not silently break a literal. R0561's rebase is pending, and R0564 is in the stack.
  3. The poll's count is taken by DWARF attribution (the investigation's `attrib.py`), not by an address range "from the zeroing to the `external_ipl` load". The scheduler interleaves the zeroing into the poll (prototype: `8d9ac strh` between `ldr` and `cbnz`).

**C-7. Make the alpha(A2) equality a Gate 3 obligation in spec 4.1.**
- **Evidence.** Spec 4.1 asks only that "no other group moves". A stronger and cheap statement is available, and I measured it: a scratch A2 build whose group 3 omits the two fields gives an AMBAR2 **byte-identical** to A3's:

  | run | fields | barrier stream sha256 |
  |---|---:|---|
  | T7(b) | | `227aa4b7…` |
  | *Spooky Town* | 18,500 | `f420020d…` |
  | *Eon* | 5,700 | `cefbcb1d…` |
  | *Workbench 1.3* | 6,000 | `9d98b8a4…` |
  | *Capricorn One* | 12,000 | `30c8ad5e…` |
  | *State of the Art* | 12,800 | `fa49574a…` |

  F lines and END are equal on every title (`/home/francesco/aminds-build/r0563-g2a3-review/out/alpha_titles.txt`). This checks A3.4's claim "R == alpha(A) at every barrier" directly, at every barrier, on the titles. The prototype's T7(b) check covered only 60 fields of one script.
- **Required.** Spec 4.1 requires this check on the real implementation, serial (cores if cheap), before the re-pins in 4.2. A3.4 cites it as the measured form of the induction.

**C-8. `domande.txt` accuracy and completeness.**
1. **Q3** says the stamps "nei campi critici non costano niente" ("cost nothing in the critical fields"). That is inaccurate: the critical windows contain executed steps. In the t = 10 window, 10,667,684 steps of which 8,907,664 stopped, so about 1.76 M executed steps carry the stamps (my count). The host's non-stopped period-1 half read +1.55 %. Reword to "zero in the stopped steps".
2. The summary's "identici, istruzione per istruzione, all'immagine consegnata" ("identical, instruction for instruction, to the shipped image") overstates what was measured: the poll's 3 instructions and `enter_one_cck`'s count, not the whole stopped step's path. Reword.
3. **Q1**'s "circa un'istruzione per colour clock" ("about one instruction per colour clock") does not match `analysis.txt:70`'s "0.8 cycles per CCK", which also leaves its 1.5 GHz assumption unstated (`src/hal/rpi4/config.txt:37-43`).
4. **Q2 (a)** should say plainly that it changes A2.5/A2.10's ratified "the same rule in the same functions" (`docs/adr/0023-interrupt-backbone.md:708`, `:800`) and weakens the `check_ipl_text.sh` guard to "equal except declared lines".
5. Add C-1's explained item, and C-5's statement.

---

## Notes

- **N-1.** D-A3.4's premise "the chipset's only writer of `initialized` is `am_chipset_init`" holds for `src/` only. `tests/machine/test_iack_esync.c:728` clears it mid-step as fault injection. It does so after the poll, and the machine is reseeded afterwards (`:739-761`, `:888`), so Q1 (a) does not affect that test. Say "in `src/`".
- **N-2.** A3.6 item 6 says "exact quotes" but drops the markdown bold of "**The new machine** gets the same rule in the same functions" (`docs/adr/0023-interrupt-backbone.md:708`). Gate 3 should quote it verbatim.
- **N-3.** Spec 2.3 item 5 writes `k1 = k0 + sizeof(void *)`. The prototype uses `sizeof(a->ipl_clock_src)`, which is `den_rec`'s form (`am_machine.c:1630`). Align the spec with the prototype.
- **N-4.** The fast path reads `machine->chipset.ipl` directly, where the shipped poll called the accessor. Reading chipset fields from the machine has precedent (`am_machine.c:282`, `:1092`), so this is not a condition. A `static inline` accessor in `am_chipset.h` would cost nothing and keep the poll from naming chipset fields.
- **N-5.** Spec 5.3's board expectation "at most 1.0" instructions per step is not derived. Either label it an estimate, or derive it from the executed-step share times (1 + bus cycles per instruction).
- **N-6.** On AM_CORES, `sizeof(am_machine_t)` does not change. But `bus`, `drive`, `denise` and `cores` move by −8 against A2 (+24 against shipped). The shared atomics are `_Alignas(128)` (`include/aminds/am_cores.h:71`; `am_denise.h:156-171`), so false sharing is unchanged; rule L arbitrates the rest.
- **N-7.** Integration order. R0561 (held, needs a rebase) and R0564 (the stack) share the declared-hunk chains: CS7, the frozen view's layers and B12. Whichever merges second re-cuts them, under the protocol's serialized integration.
- **N-8.** Item 3 is answered. Q2 (a) is consistent with the Oracle at ε = 0:
  - the Reference has no barrier hash;
  - the cores Oracle's barrier prefix compares serial with cores, both the new machine;
  - the cross-tree checks are output-level and C-9's per-step trace, which prints only what both trees carry.

  R0559 is a true precedent: there is no R0559 commit under `reference/` (`git log -- reference/`), the host Oracle ran, and its "Oracolo no" meant no Oracle row on the board (`releases/R0559_Lazy_Audio/docs/domande_ratifica.md:28-36`, `:58`).
- **N-9.** The size and pin list in spec 4.3 is complete: `grep -rln 1486096` finds exactly the listed files. Each barrier pin value occurs in exactly one committed file: `a323270a…`, `e5a37eb0…`, `10cdb15a…`, `04f939eb…`, `17cf45f4…`. Nothing else holds a barrier constant:
  - the board's frame hash folds rows only (`src/hal/rpi4/am_fb_rpi4.c:905`);
  - the exporter dumps no chipset struct;
  - R0562's `test_digest_skip.c:238` snapshots one machine, so its pointers are equal.

---

## What I checked, and how

1. **Equivalence (item 1).** I read A2's code at `d55e59aa`: `ipl_note_write` (`am_chipset.c:269-292`), the reset (`:441-450`), `am_chipset_ipl_at` and `am_chipset_ipl_polled` (`:1069-1112`), the tick's stamp (`:8091`), the poll (`am_machine.c:465-484`) and the stamps (`:579`, `:804`, `am_bus.c:601`).
   - **The clock.** `timing.cck` has exactly one incrementer, `am_timing_tick` (`am_timing.c:166`), and its only caller is `enter_one_cck` (`am_bus.c:109`), which then ticks the chipset (`:130`). So in the machine `ipl_clock == timing.cck` at every CPU or Copper write, and reading the clock through the pointer gives A2's value. The two exceptions are the bare-reset corner (as the draft says) and C-3's private-clock harnesses.
   - **I1.** I re-derived it by hand, and checked that it covers merge, retire after a poll, read before retire, STOP, the RESET instruction and `am_machine_reset`.
   - **Copper write in STOP.** It opens the slow path with sample = cck, as in A2.
   - **Cores.** On the cores schedule only core 0 runs the bus process and the write. There are no production struct copies of the machine or chipset (grep), and no chipset re-init after composition.
2. **Hash, pins and layout (item 2).**
   - I read `line_barrier` (`am_machine.c:1260-1330`), HASH-EXCLUSIONS, `am_chipset_state_equal`, and every memcmp/memcpy disposition row in `check_audio_lazy_structure.sh`.
   - I grepped every pin value and every size pin.
   - I ran alpha(A2) against A3 for the barrier stream (C-7).
3. **The Reference (item 3).** See N-8.
4. **Cost (item 4).**
   - I re-counted `enter_one_cck.part.0` in the prototype's `bg-rev3.dis`: 2,796, with no store at the window's offsets. The only stores in the range are `#584` and `#588`, which are R0559's fields.
   - I compared the poll with `shipped_poll_disasm.txt`.
   - I read the investigation's `identity.txt` and its board PMU table.
   - The host criterion is analysed in C-5.
5. **Determinism, No Magic and citations (item 5).**
   - `verify_citations_rev3.sh`: **98 PASS, 0 FAIL**.
   - Spot-checks outside the script all carry their claims: `am_machine.c:66`, `:174`, `:409`, `:832`; `am_bus.c:518`; `am_memory.c:843`; `am_chipset.c:415-419`, `:1061`, `:4613`; `guest.c:1096`; the 25 test files; `research-t10b`'s findings items 4 and F2; the A2 quotations (12 of 12 present, one with its markup dropped, N-2).
   - **No blocking citation.** Determinism holds: every input is bus-process state, and the pointer is wiring.
6. **The questions (item 6).** Each of Q1 to Q4 is a genuine choice. The accuracy fixes and the missing item are in C-8.

Scratch files (never committed): `/home/francesco/aminds-build/r0563-g2a3-review/` (the alpha(A2) tree and its build `b/`, the instrumented copy `pc/` with its build `bpc/`, and the results `out/alpha_titles.txt` and `out/count.spooky.txt`), and the runner script `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/alpha_titles.sh`.