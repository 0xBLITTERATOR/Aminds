# R0562 proposal B - Gate 2 Architecture Review, attempt 1 (blind)

**Under review:** `releases/R0562_Core0_HAL/docs/adr_0084_a_clean_core2_draft.md` (revision 1, NOT RATIFIED), worktree `/home/francesco/aminds-build/r0562-wt`, branch `r0562-gate0`, head `fdf5e5a2`. The worktree was read only; nothing was built, committed or edited there.
**Model:** Opus 5.5 (`claude-opus-5-5`), the `gate-architecture-review` subagent, as the invoking session configured it (Gate 0's escalation, rule 13). Effort is not observable from inside this step and is not claimed. The Machine Timing design-phase override does not apply here (that phase closed 2026-08-24).
**Authority:** this is a recommendation for Francesco's approval. It approves nothing past Gate 2 (Manifest, Human and AI Collaboration; Roadmap section 3).
**Scratch:** `/home/francesco/aminds-build/r0562-g2b-scratch/` only. One extraction was run there with pdfminer (`python3 -I`, `nice -n 19`): DDI 0487 M.d, pdfminer page indexes 7660-7666, from the PDF held outside the repository (`/home/francesco/aminds-sources/ddi0487/`, sha256 `80d589a4...eee3d5`, recomputed, equal to R0546's recorded pin). The output is `d7_5_ordering.txt` there. No ROM or ADF byte was read.

## What was read

`CLAUDE.md`; the draft; `R0562_Core0_HAL.md`; `docs/domande_ratifica.md` (his answers at :56-61); `docs/research/r0562_core0_hal/gate0_findings.md` and `evidence/` (`objdump_clean_loop.txt`, `numbers.py`/`numbers_out.txt`, `f_t40_line.txt`, `commands.txt`); ADR-0084 in full (D1-D17, A-1 to A-3, the note of 2026-10-31, Amends, Register, the questions); ADR-0052 A1; ADR-0074 D4 (coherence sources); R0546 `gate0_research.md` 4.3-4.7 and `docs/sources/`; R0535 and R0536 Arm ARM cuts (B2.6.2, B2.6.9, B2.6.10, D7.5.9.5); R0533's Cortex-A72 TRM r0p3 cuts (6.4.2, 7.5); R0456 `research_gate0.md` F-PC5; Manifest v2.2 sections 4.4, 7.3, 14.2-14.4, 15.6, 16.2-16.3, 17.3. Code: `smp_flip_cells.h`, `smp_flip_worker_main.c` (the product loop), `am_fb_rpi4.c` (`fb_clean_lines*`, `am_fb_rpi4_fc_publish_closing`, the CTR_EL0 read), `main.c` (the governor's started mode, `fc_start`, `fc_field`), `mmu.c`, `smp_entry.S` (the secondaries' MMU), `tests/flip_worker_scan.py`, `tests/check_flip_worker.sh`, `tests/check_smp_flip.sh`, R0546's explorer and timed model headers.

## 1. What is genuinely new

1. **A cache clean issued by a PE that did not write the data.** Today the writer (core 0) cleans its own stores and completes them with its own `dsb sy` before its release store (`am_fb_rpi4.c:1411-1423`, `:216-221`). B has core 2 clean lines that core 0 dirtied, with the only link between the two being core 0's release of `pub.head` and core 2's acquire. No earlier release has a cross-PE by-VA maintenance contract. ADR-0074 D4 cleans across cores, but between a MMU-off waiter and core 0, and only on its own lines.
2. **A new piece of state on core 2**: "cleaned" per publication. With it comes a new take rule, the newest *cleaned* slot instead of the newest, which changes what `tail` means in `back` (`smp_flip_cells.h:125-129`, `tail = h`).
3. **A new class of instruction in the flip worker's checked range** (`dc cvac` on framebuffer addresses), and the worker forming framebuffer addresses at all. Today it forms only y offsets (`smp_flip_worker_main.c:384`).
4. **No new CPU architectural state.** No new system register is read on core 2. F1's `mrs` set is kept, because the stride comes from core 0's `CTR_EL0` read (`am_fb_rpi4.c:807-808`).

## 2. Priority order (Manifest v2.2 section 7.3)

*(The brief cites v1.3's order. The project has governed under v2.x since 2026-09-29, where Performance is third. Above the order stands scanline determinism, which is never traded.)*

- **Scanline determinism / Reproducibility:** untouched (section 5 below).
- **Historical Fidelity:** not engaged. This is presentation output.
- **Architectural Correctness:** **not met as drafted.** The ordering contract lacks the barrier the Arm ARM requires (finding 1). The take rule and its interaction with the five-buffer budget are undefined (findings 2-4). The cell facts are wrong (finding 5).
- **Performance:** the motivation. It rests on a computed figure (finding N2), and the instrument his Q2 (a) chose measures only the half that leaves core 0 (finding N3).
- **Maintainability:** an F-rule set amended in a form its checker cannot evaluate (finding 6), and new logic that would sit outside the header the explorer tests (finding N4).

## 3. Boundaries touched

| boundary | touched? | how |
|---|---|---|
| Layer Responsibility (14.2) | no | HAL only; presentation stays a section 17.3 process beside the bus process |
| No Leakage (14.3) | no | core 2 still reads no machine object (ADR-0084 D15.3) |
| HAL boundaries (14.4) | **yes** | the flip worker gains framebuffer memory as an operand: cache maintenance only, no load or store. Its F-rules (ADR-0084 D2) are its HAL boundary, and they change (findings 6, 7) |
| State Ownership (15.6) | **yes** | pixels stay core 0's (D4.3: "core 2 never writes a pixel"). The responsibility for making them visible at the PoC moves to core 2. A new private state ("cleaned") is core 2's alone. Its keying is unspecified (finding 4) |
| Component Isolation (16.2) | no | the worker stays its own unit, with its own rules |
| No Hidden Coupling (16.3) | **yes** | core 2's clean depends on (a) core 0 never writing a published buffer (D4.3, M3), (b) the geometry and base in `ctl`, (c) a barrier on core 2. ADR-0079 D2.3 requires "a stated ordering" per cell; the new ordering is not fully stated (findings 1, 5) |

## 4. The ordering contract on ARMv8 / Cortex-A72 (brief item 1)

**Who writes:** core 0 only (`fb_on_line`; ADR-0084 D4.3). **Mapping:** Normal, MAIR 0xFF (Inner/Outer Write-Back), Inner Shareable (`mmu.c:20-27`, `:84-88`). The secondaries load core 0's MAIR, TCR and TTBR0 and set SCTLR_EL1.C (`smp_entry.S:157-175`). So core 2 sees the same attributes.

**Scope, sourced:** D7.5.9.5 and Table D7-3 (R0546 `docs/sources/ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt`, re-extracted here): for Normal Write-Back memory a by-VA clean to the PoC "affect[s] the caches of other PEs in the shareability domain described by the shareability attributes of the VA". For Inner Shareable that is "All PEs in the same Inner Shareable shareability domain". The Cortex-A72 TRM r0p3 6.4.2 (R0533 `a72_trm_r0p3_l1_coherence_sync.txt`) says the inner domain "includes the L1 data cache of the executing core, the L2 cache, and all other L1 data caches in the processor". **So a `dc cvac` on core 2 does reach a line dirty in core 0's L1.** The draft's citation carries this half.

How the cluster carries out a by-VA clean internally (snoop or broadcast) is in neither the repository's TRM cuts nor any other committed source. Correctness does not need it, because the architecture defines the effect. Only the cost needs it.

**Core 0's side, sourced:** a Store-Release orders "all of the memory accesses, RWx ... before Wrel is observed by that PE" (B2.6.10, R0536 `ddi0487_md_b2_6_dmb_acquire_release.txt`). Core 0 needs no `dsb` for the protocol. Keeping one costs one per field.

**Core 2's side, NOT sufficient as drafted.** D7.5.9.15, *Ordering and completion of data and instruction cache instructions* (pdfminer index 7666, printed D7-7667; extracted by this review), says that every data cache instruction that specifies an address:

> "Can execute in any order relative to loads or stores that access an address in a different cache line of minimum size, as indicated by CTR_EL0.DMinLine, unless a DMB or DSB is executed between the instructions."

and

> "In all cases, where the text in this section refers to a DMB or a DSB, this means a DMB or DSB whose required access type is both loads and stores."

Load-Acquire is not named there. B2.6.10 states the acquire's principle for "memory accesses", and B2.6.9 lists "All cache maintenance instructions" separately from memory effects (R0535 `ddi0487_md_b2_6_9_dsb.txt`). The `ldar` of `head` and the `dc cvac` of a framebuffer line are in different lines. So on the quoted text the clean may execute before the acquire, and so before core 0's last pixel stores are observed by core 2. The scan-out would then read a line made dirty after it was cleaned. That is R0456's streak. **Finding 1.**

**Completion, sourced (the same section):**

> "A cache maintenance instruction can complete at any time after it is executed, but is only guaranteed to be complete, and its effects visible to other observers, following a DSB instruction executed by the PE that executed the cache maintenance instruction."

Core 2's `dsb sy` after the loop (draft :14) is required and is enough before the post. `fw_mbox_call`'s own leading `dsb sy` (`smp_flip_worker_main.c`, `fw_clean_inval`) is a second one.

**The scan-out** reads RAM through the VideoCore's uncached alias (`am_fb_rpi4.c:86-96`). That this is at or beyond the PoC is "the one assumption that is not an ARM fact" (R0456's review, R0546 G0 4.4). B does not change it.

**Can the scan-out read a dirty or uncleaned line?** Not if all of the following hold:

- the barrier of finding 1 is added;
- the "cleaned" mark is keyed so that a re-published buffer is never treated as cleaned (finding 4);
- the range covers the buffer (finding N10);
- core 2 posts only buffers whose clean has completed under its `dsb`;
- core 0 never writes a published or busy buffer, which D4.3 and the explorer's M3 already guarantee.

The draft guarantees the fourth. The first three are missing or unspecified.

## 5. Determinism and epsilon = 0 (brief item 3)

**Passes.** `src/machine`, `include/` and `reference/` are untouched. Core 2 reads no machine state and writes nothing the machine reads (ADR-0084 D15.3). The board hash image H refuses the flip core (refusal 16), so the board Oracle sees the same machine. The host Oracle has no presentation path. Core 0's timing changes. Under section 4.4 that is not machine state. The draft's own sentence (:21) is correct: no Oracle covers this path. The evidence is the explorer, the timed model, the listing scan and his eyes.

## 6. Findings

### BLOCKING

1. **Core 2 has no barrier between its acquire of `head` and its first `dc cvac`** (draft :14, "on seeing a new `head` (acquire) ... runs the `dc cvac` loop ... then a `dsb sy`"; :9's "core 2 can clean what core 0 wrote" is drawn from the scope rule alone). By D7.5.9.15 (quoted in section 4) the clean "can execute in any order" relative to that load "unless a DMB or DSB is executed between". R0546 G0 4.3 (`gate0_research.md:151`) already said this moves "the clean's ordering against core 0's last pixel store onto a release/acquire pair". Per D7.5.9.15 the pair alone does not carry it.
   - **Required:**
     - a `dsb sy` on core 2 after it observes a new `head` and before the loop. A DMB of loads and stores is the cheaper option D7.5.9.15 also names. But its reach over another PE's writes observed before it rests on the formal model's cumulativity text, which is not extracted, so the DSB is the form that rests on quoted text (B2.6.9: no later instruction "can ... perform any part of its functionality until the DSB completes"). The cost is one per publication;
     - the D7.5.9.15 cut committed under `releases/R0562_Core0_HAL/docs/sources/` with a quote-verify script, as R0546 did;
     - a listing rule and a mutant that removes the barrier. The explorer cannot see cache ordering (ADR-0084 D4.8, "Not modelled").

2. **The late-publication rule is not defined, and its stated consequence is incomplete** (draft :14-15, :29).
   - (a) "less than the clean's duration (about 1.3-1.8 ms)" uses a runtime quantity the draft computes but does not bound.
   - (b) What core 2 does when a clean is still running at a target is unspecified. Either the loop is atomic, so the post slips by up to C, or it is chunked and resumable. Neither is said. Holds that fall due, the health query (D3.6, `H_guard`) and the re-anchor (D5.3) have the same scheduling question.
   - (c) "takes the newest cleaned slot; a newer uncleaned one waits" makes `tail` stop at the taken slot instead of `head`. That amends D4.4 and `fc2_take_read` (`smp_flip_cells.h:125-129`), and the draft calls D4 "unchanged" (:17).
   - (d) **[model, this review's arithmetic, not run]** Take N = 5 (the granted count, annotation A-2; `n=5` in `f_t40_line.txt`) and the hold `t_reply + 2P + m` (D4.5). In the lagged state the rule creates, a cut that falls inside the window sees screen p(j), held p(j-1) and p(j-2), reserved p(j+1) and closing p(j+2): five buffers, none free, so a **cdrop**. The sequence that follows alternates drops and repeats inside a phase window of width C. That is a stutter, D12.4 row 9's trigger (R-FLIP-CADENCE). When the phase drifts (*Spooky Town*, core 0 late), each publication inside the window instead becomes a repeat followed by a drop. That is about C/P = 6.5-9 % of fields [model], against today's `cdrop`+`fdrop`+`frep` = 98 of `fp` = 1,961 (`f_t40_line.txt`, cumulative).
   - (e) The alternative "finish the clean, then take the newest and post up to C late" is not considered. Under O2 a late post costs latency and never a tear (D12.3 F2, D13), but whether it avoids the drop depends on the latch margin and on AR (D4.5), which are not known.
   - **Required at Gate 1:**
     - the rule written completely;
     - R0546's timed model (`releases/R0546_Flip_Core/tests/host/flip_cells_timed.py`, which already models "a publication delay after the cut") extended with a clean delay between publication and the moment the slot can be taken. It must be run for N = 5 at C = 1.3 ms, 1.8 ms and the instrument's measured value, under both rules. Its `cdrop`/`fdrop`/`frep`/latency must be shown to him before he decides, in the manner of D9.7 and A-Q4 (b).

3. **The cited "floor of the time available" is the wrong statistic, and the same capture contradicts it** (draft :15: "`fage` mean 10.2 ms, max 19.8 ms"). A mean and a maximum bound nothing from below. The same status line prints `fph=1100/9600/18900` (`f_t40_line.txt`). `fph` is the taken publication's phase against its target modulo P (`smp_flip_worker_main.c:390-393`), so p95 = 18,900 us means **at least 5 % of taken publications arrived within 1.1 ms of their target**, which is less than the clean. The citation does not carry the claim. **Required:** cite the low tail (`fph` p95/p99, or the minimum age) and size the window from it.

4. **The "cleaned" state is unkeyed** (draft :14, "marks the slot *cleaned* in its private state"). Ring slots repeat modulo `FC_Q` = 8 (`smp_flip_cells.h:37`, `:94`) and buffer indices are reused at every cut. A mark keyed by slot or by index survives a re-publication of a re-drawn buffer, and that buffer is then posted uncleaned. It is also unspecified which slots core 2 cleans when one publication carries several (`nclosing` > 1: `am_fb_rpi4.c:1411-1423`, `fc0_publish` `smp_flip_cells.h:93-98`). **Required:** key the mark by the publication's sequence number (the `head` value) and clear it at each new head. State which slots are cleaned (the newest only, with the older ones `fdrop`, is the D4.6-consistent choice). Add a killed mutant: the mark keyed by index.

5. **The cell facts are wrong.** Draft :14 says "`ctl` gains the cache-line stride" and :17 says "unchanged but for `ctl`'s one word". `ctl` has no framebuffer base (`smp_flip_cells.h:189-194`; `fc_start` fills `nbuf`, `height`, `pitch_bytes`, `main.c:2108-2111`), so core 2 cannot form an address. `ctl` needs at least the base and the stride. `stat` gains `fnc` (`FS_NV` is 44 today: 368 of `FC_STAT_SPAN` 384 bytes, so room for two more 8-byte values before `_Static_assert` at `smp_flip_cells.h:224` fails). The D7.1 status grammar gains a key. **Required:** correct D5 of the draft and list the `ctl`, `stat` and grammar changes.

6. **The F6 amendment cannot be checked as written** (draft :16: "`dc cvac` ... only in one named inlined function, only against addresses formed from `ctl` and a slot's buffer index").
   - F6 is checked on the linked ELF by function range (`tests/flip_worker_scan.py:144`: `bf == "fw_mbox_call"`). F9 forces every helper to be `always_inline` (ADR-0084 D2 F9), and an inlined function has no range.
   - Choose one:
     - (i) a `noinline` clean function, amending F4's branch-target set `{smp_flip_worker_main, fw_mbox_call}`, F9's `noinline` list and the stack-chain bound (D1.4);
     - (ii) inline, with F6 allowing `dc cvac` in `smp_flip_worker_main`'s range and a new F9 source rule pinning the text to one function.
   - F6 must still forbid `dc ivac`/`dc civac` on framebuffer addresses. An invalidate of a line dirty in core 0's L1 discards pixels. Add that mutant.
   - "Addresses formed from `ctl`" is a dataflow property no listing rule checks. Name its proof (a host unit test of the range arithmetic).

7. **The wrong checker is cited** (draft :25 "`check_smp_flip.sh` with the amended F6"; also `R0562_Core0_HAL.md:30`, findings 7 B "`tools/check_smp_flip.sh`"). `tests/check_smp_flip.sh` is R0539's SMP structural check, whose F6 is the FP/SIMD scan (`tests/check_smp_flip.sh:1-16`). The flip worker's F1-F10 are `tests/check_flip_worker.sh` and `tests/flip_worker_scan.py`. The citation does not carry the claim.

8. **The instruction count is wrong** (draft :9 "4 instructions each, `objdump_clean_loop.txt`"; findings :13; the evidence file's own line 13). The cited listing's loop body is five instructions: `dc cvac`, `ldr`, `add`, `cmp`, `b.hi` (`objdump_clean_loop.txt:7-11`). That is 107,520 instructions a field, about 344 a line, not 86,016 and 275. It changes no conclusion, but the citation does not carry the claim.

9. **The amendment list is incomplete** (draft :3, :17). The draft changes these texts without naming them:
   - ADR-0084 **D1.1** ("Core 0 keeps the drain, the draw, the clean and the governor", `0084-flip-core.md:101`);
   - **D1.3** (what the worker does, `:103`);
   - **D4.3** ("After the drain and the clean it publishes", `:154`);
   - **D4.4** (the take rule and `tail`, `:155`);
   - **D4.8** ("the explorer does not model the clean's ordering", "Not modelled: ... the clean's cache ordering", `:158`, `:164`);
   - **D6.1** (the governor "cleans and publishes the closing buffers", `:176`);
   - **D7.1** (the grammar, `:186`);
   - D12.3 (whether `fnc` is judged or recorded);
   - the ADR-0059 D3 annotation (the status line);
   - R0546's SPEC sections.

   The draft also does not say which paths change: the cut-on image, the cut-off/measurement image (`fc_cut_publish`, `main.c:1329-1334`, which still uses the hooked `fb_clean_lines`), and the not-started path (`flip: refused`: R0543's immediate flip with core 0's own clean, which must stay).

10. **His ratified words are not quoted, and the reopening is not said plainly** (draft :3-4). The draft quotes D4.7's text but not his ratification ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b", `0084-flip-core.md:3`, `:11`), nor the ratified item, A-Q1 (xii) "the clean on core 0" (`:408`), nor his Q1 words ("R0546: Q1 a; Q2 a; ...", `:86`). It presents the ADR's gloss "(the draw and the clean stay on core 0)" as his answer. Gate 0 findings :106 already notes "his words were only ...". It says "Amends" where the project's precedent says "this changes that decision of his" (ADR-0084 A-Q1 (xl) and Amends 12, `:13`, `:376`). **Required:** quote them verbatim and state that B reopens his A-Q1 (xii) and D4.7.

### Non-blocking

- **N1. Sequencing conflict.** The draft (:5) and the Release Document (`R0562_Core0_HAL.md:58`) put B's Gate 2 *after* the instrument's reading if he asks. He answered Q2 (a) (`domande_ratifica.md:58`). The sentence at `:61` ("Il Gate 2 di B ... gira subito") is the session's reading, not his words. ADR-0084 Alternative 5 itself makes this "a later optimisation with its own measurement" (`:338`). Either he confirms that a text-only Gate 2 now is what he meant, or this review stands as a text review and a delta review follows the reading. The documents must agree. Under the authority order (section 11.1) the Release Document outranks the gloss.
- **N2. The cost figure.** It is stated plainly as computed (draft :5, findings :76), which is right. But R0456's 82 us is a `max_drain_gap`, a maximum of intervals (`research_gate0.md:34-38`), and 60 us is that gap's increment. The range is a computation from a maximum on a non-drawing stage, a floor only in the no-dirty-lines sense. Say so. :15's "about 1.3-1.8 ms" needs the [computed] tag.
- **N3. The benefit is net of interference.** Core 2's cleans snoop core 0's L1 (TRM 7.5, the Snoop Tag array) and share the L2 and the DRAM. The instrument brackets only core 0's clean. The withdrawal threshold (2 k a line) and B's own sitting should read core 0's whole line (the F capture's `pmu` cycles a line, as findings :37 did, or the K probe), not the bracket alone.
- **N4. The explorer.**
  - It needs a new invariant, M6: the displayed or pending buffer was cleaned after its last publication. Without it the named mutants cannot be killed.
  - "`back` stored before the clean" (:25) is probably *not* a safety violation, by the same reasoning as `MUT_BUSY_LATE`'s stated non-kill (`0084-flip-core.md:162`). Declare kill or non-kill in advance.
  - Put the new take logic in `smp_flip_cells.h`, which is shared with the explorer (`:1-6`), not in the worker loop. Otherwise the explorer tests a copy.
  - With `Q` = 2 ticks a period the explorer cannot express C < P/2, so the cadence belongs to the timed model (finding 2).
- **N5. `flip: torn` and `flip: refused`.** The clean must never sit between `stat`'s two sequence stores (D7.2). State it. `flip: refused` is unaffected only if the not-started path keeps core 0's clean (finding 9).
- **N6. Holds that fall due during an atomic clean** are released up to C late (`smp_flip_worker_main.c:362`, `:379`). That is safe, but it adds `cdrop` near the window. Fold it into the timed model.
- **N7. B1-HANG.** Its stuck access is unnamed (`0084-flip-core.md:52`). With B, a stuck access inside this clean would freeze the picture (`fstall`) instead of stopping the machine, a milder failure. Record it as a consequence, not as a cure.
- **N8. One citation is too narrow.** :14's "clean, then `back` store, then the post (ADR-0052 A1)": A1 orders the clean before the post (`0052-real-time-governor.md:350`), and the place of the `back` store is ADR-0084 D4.4. Cite both.
- **N9. Alternatives.** (a)'s wording is cryptic: it means no saving on a non-LACE field, so say that. Consider recording "clean each row as it is drawn, on core 0" and "the clean alone on core 3" as considered.
- **N10. Alignment.** The loop covers the last line only if the base and `height x pitch` are multiples of the stride (`am_fb_rpi4.c:216-220`). Today it is core 0's own buffer. Once core 2 forms the address from `ctl`, add the assertion.

## 7. ADR need (Manifest 7.5)

**An ADR is required.** This is an amendment of ratified ADR-0084 that changes D1.1, D1.3, D2 (F4/F6/F9), D4.3, D4.4, D4.7, D4.8, D6.1 and D7.1, and it introduces a cross-PE maintenance contract. The draft's form, a named ADR-0084 amendment, is right. Its content needs findings 1-10. Problem, alternatives, decision, consequences and future implications are present in outline. What is missing is the cadence consequence (finding 2), the alternatives' evaluation and the complete Amends list.

## 8. Scope and specification (sent backward?)

**Not to Gate 0.** The candidate stays sound in principle, and the architecture supports the cross-PE clean once the barrier is added. **To the draft (revision 2) and Gate 1:** findings 1-10 are text and design defects that Gate 1 must close. Finding 2 also needs the timed model's figures in front of him before he chooses the rule. The order relative to the instrument (N1) is his to confirm.

## Verdict (recommendation for Francesco's approval)

**BLOCKED. Gate 2 attempt 1: FAIL.** There are ten BLOCKING findings. Three are architectural: 1 (the barrier on core 2 that D7.5.9.15 requires), 2 (the late-publication rule and its unanalysed cdrop/stutter interaction with five buffers) and 4 (the unkeyed "cleaned" state). The other seven are document and citation defects (3, 5-10).

Gate 2 can be re-attempted, as a delta review, on a revision 2 that:
- adds the barrier with its committed source and listing mutant;
- defines the rule completely, with the extended timed model's figures for N = 5;
- keys the cleaned mark by sequence;
- corrects the `ctl`/`stat` facts and the instruction count;
- makes F6 checkable and names the right checker;
- completes the Amends list and the paths;
- quotes his words and says plainly that it reopens A-Q1 (xii) and D4.7;
- reconciles N1's sequencing with him.

Gate 3 stays on Opus (Gate 0's escalation, unchanged).
