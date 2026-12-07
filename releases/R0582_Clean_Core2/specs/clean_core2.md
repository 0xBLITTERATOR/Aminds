# R0582 "Clean Core2" - SPECIFICATION, revision 1 (Gate 1): the picture's clean moves from core 0 to the flip worker on core 2, at publication (ADR-0084 Amendment A-4)

**Model in force: Sonnet 5.5 (claude-sonnet-5-5)**, the Gate Model Policy's Gate 1 default (Gate 2 blind and Gate 3 run on Opus 5.5 by Gate 0's rule-13 decision, `docs/gate0/dependency_and_options.txt` 4). No fallback observed. `.claude/settings.json` carries no model pin.
Date 2026-12-07. Branch `r0582-gate0` (worktree `/home/francesco/aminds-build/r0582-gate0-wt`), on top of R0581's branch `r0581-gate0` (his Q3 b), head `a643c88a` at the start.

**Status: REVISION 1, FOR GATE 2 (blind, Opus, `gate-architecture-review`, attempt 2 on revision 2 of proposal B) AND THEN HIS RATIFICATION.** Gate 3 does not start before his ratification of ADR-0084 Amendment A-4 (`docs/gate1/adr_0084_a_draft.txt`), Manifest 6.3. **This changes a decision of his** (his R0546 A-Q1 (xii) "the clean on core 0", and D4.7); it says so plainly in CC-0.2 and in the Release Document. No code, no test script, no image, no ROM/ADF byte, no board run is in anything written at this Gate; nothing under `src/` was touched.

Normative above this file: Manifest v2.2 (4.4 scanline determinism; 6.3; 6.4 no fabricated knowledge; 7.2 no magic; 7.3); ADR-0084 (D1-D17, A-1..A-3) and the amendment it is amended by; ADR-0052 A1; ADR-0079 D2.3. His words are verbatim in CC-0.2 and in `docs/gate0/risposte.md`.

Marks: **[SOURCED]** a quoted ARM or code fact with its committed cut or `file:line`; **[MEASURED]** a committed capture; **[COMPUTED]** arithmetic shown; **[MODEL]** the timed model (`docs/gate1/clean_timed_model_out.txt`), not a measurement; **[INFERRED]** my reasoning from sourced text, hypothesis-grade until the sitting; **[DECIDED]** a choice of this release, said so; **[UNSOURCED]** no admitted source settles it, with how the sitting tests it. Requirements are numbered `CC-n.m`; each names its test (CC-15).

---

## CC-0 Authority, his words, what this reopens

**CC-0.1 Class.** PRESENTATION ONLY, HAL ONLY. It moves a cache-maintenance loop between two HAL processes. No pixel value, no buffer choice the machine sees, no line, no barrier of the line protocol changes. `src/machine`, `include/aminds`, `reference/`, `golden/`, `tools/refexport`, `tools/oracle`, `third_party` are untouched (CC-14). No Frozen Reference correction. No Manifest change. It IS an architectural amendment (Manifest 6.3): it changes ratified ADR-0084 and a decision of his, and introduces a cross-PE cache-maintenance contract no earlier release has.

**CC-0.2 His words, verbatim, and what they change** (Gate 2 attempt 1, finding 10).

What it CHANGES:
- His R0546 ratification of ADR-0084, 2026-10-15: *"R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"* (`docs/adr/0084-flip-core.md:3`). The ratified item is A-Q1 group C, item (xii), whose list ends *"the clean on core 0"* (the A-Q1 paragraph, `:435`).
- His R0546 Q1 as received: *"R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."* (`:90`); the ADR's own reading of Q1 (a): *"the flip worker on core 2, the drain, draw and clean staying on core 0 (D1, D4)"* (`:88`). The decision texts: D1 item 1 *"Core 0 keeps the drain, the draw, the clean and the governor"*; D4 item 7 *"The clean stays on core 0, before the publication ... core 2 does not clean"*.
- **Said plainly, in the project's precedent form (ADR-0084 A-Q1 (xl)): THIS RELEASE CHANGES THAT DECISION OF HIS, WITH HIS KNOWLEDGE** (he opened the work himself, below). The ratification question will say: "cambia la tua decisione A-Q1 (xii) e D4.7".

What it APPLIES (docs/gate0/risposte.md, 2026-12-07, word for word):
- R0581's S2 route question: *"c: tutt'e due in parallelo"*; option b's text, to which c points: *"Apro come release a parte lo spostamento sul core 2 della pulizia dell'immagine: circa 560 µs a campo tolti al core 0. È lavoro lungo: la bozza c'è, ma il suo primo esame si era bloccato su 10 rilievi. Ti porto la ratifica; R0581 aspetta."*
- Q1 (R0581) *"a: aspetta R0582 (Recommended)"*; Q2 (R0582's design) *"a: pulizia alla consegna (Recommended)"*; Q3 (base and images) *"b: base il ramo di R0581"*; Q4 (probe boot) *"a: no (Recommended)"*.
- What follows from them, binding: the design is the clean at publication (core 2 takes the newest publication, executes the barrier, cleans it, posts only when the clean is complete); the late-field rule is NOT chosen now (CC-8); the base is `r0581-gate0`; the sitting carries ONE image, R0581+R0582 on the tall frame, no 256-line R0582-only image; R0582 cannot freeze without R0581; there is no probe boot before ratification, so core 2's clean speed and its interference with core 0 are MODELLED WITH AN INTERVAL (CC-3.3) and MEASURED AT THE SITTING (CC-17). **Open, asked at the freeze (CC-17.7): the freeze order of the two releases; the image on which R0581's own rule L is read.**

**CC-0.3 The scope of the file.** Normative here: the mechanism (CC-2..CC-9), the barrier (CC-5), the rule (CC-8), the rules and counters (CC-10, CC-11), the proofs (CC-15, CC-16), the sitting's reading (CC-17). CC-18 answers Gate 2 attempt 1's ten findings and ten non-blocking points by clause.

---

## CC-1 What exists today (read at the head of `r0582-gate0`; Gate 3 re-greps before it edits)

**CC-1.1 The clean** [SOURCED, code]. `g_clean_stride` (`am_fb_rpi4.c:179`) is read once from `CTR_EL0.DminLine` (`:1019`: `4u << ((ctr >> 16) & 0xF)`, 64 on this board). `fb_clean_lines` (`:195`): `dsb sy`, a `dc cvac` per stride with the audio wait hook every 1,024 lines, `dsb sy`; used by init's whole-grant clear and by `am_fb_rpi4_flip` (the not-started path). `fb_clean_lines_nohook` (`:228`, only under `AM_CORES_FLIP_CUT`): the same loop without the hook (R0546 part C, B1-HANG); its only caller is the publication.

**CC-1.2 The publication** [SOURCED, code]. `am_fb_rpi4_fc_publish_closing` (`:2249`): the mix count; for each closing buffer the clean over `am_fb_rpi4_clean_rows(fb) x pitch` from `base + closing[i] x height x pitch` (R0581's range: rows 0..567 on the tall frame, `height x pitch` on 512 frames); `isb; mrs cntpct_el0` (the stamp, "after fb_clean_lines' terminal dsb sy (D4.7)"); `fc0_publish` (`smp_flip_cells.h`: slot, then `head` release-stored). Callers on core 0: `ks_boundary` (`main.c:3747`, the shipped path: the first line boundary after the cut), the field hook's `gov_present_gated` (`:1586`), `fc_cut_publish` (`:1494`, the cut-off started mode).

**CC-1.3 Core 2** [SOURCED, code, `smp_flip_worker_main.c`]. A spin on `cntpct_el0` to each target `T = base + kP + phi` (`phi` = -6,112 us, ADR-0084 A-2), releasing the holds that fall due, health once a second when the next target is more than `H_guard` away, the 5 s window publication. At `T`: `fc2_take_read` (acquire load of `head`, newest slot, `fdrop` for the older), `fc2_commit` (`back`, release), `fw_post`, hold the old buffer to `t_reply + 2P + m`. Core 2 never writes a pixel (D4.3).

**CC-1.4 What core 2 does with its time today** [MEASURED, `docs/gate0/evidence/flip_windows_r0581_s2_f.txt`, `..._r0580_s2_f.txt`]. Post round trip `frt` min 52-53 us, median 52-56, window p99 median 368 (R0581 S2) / 324 (R0580 S2), max 3,170 / 3,135; health 12-14 us once a second; re-anchor 5,359-6,057 us every 1,200 fields after the first three; `fstall`, `late`, `early`, `fskip` all 0 in both. Busy per 20 ms period about 0.3 percent [COMPUTED]; the rest is the spin.

---

## CC-2 Ownership and states (D4.3-D4.5, with the clean added)

**CC-2.1 The buffer's life.** D (core 0 draws; none of busy, reserved, closing) -> closing (cut; core 0's private list) -> PUBLISHED-DIRTY (slot written, `head` release-stored; reserved: in `[tail, head)`) -> PUBLISHED-CLEAN (core 2's private `clean_seq` equals the head value that published it) -> taken (`tail = head` or `tail = clean_seq` under L2; busy) -> on the screen / held -> released by `back` -> D. `clean_seq` is not a shared cell and is not part of `back`.

**CC-2.2 Who may write what, when.** Core 0 writes a buffer's pixels only while it is D. Core 0 never writes S, I, P (D4.3). Core 2 writes no pixel. Between the release-store of `head` that publishes a buffer and core 2's release of it, NOBODY writes it: this is invariant M3 (core 0's draw buffer is neither closing nor published-and-unconsumed) together with M2 (not in core 2's busy set). It is the **clean's precondition**: a line cleaned by core 2 cannot become dirty again before the post, because core 0 does not write a published or busy buffer, and the boot clear is long finished [SOURCED, `docs/gate0/research.txt` 5.5; `smp_flip_cells.h` fc0_cut]. CC-15's explorer keeps M3 and adds M6 (CC-15.4).

**CC-2.3 The older publications.** A publication that core 2 never cleans (older than the newest in a batch, or superseded before core 2 saw it) is never posted: its buffer returns to D by the tail move as today (`fdrop`). Its lines may stay dirty in core 0's L1 and be written back by ordinary eviction; nothing reads that buffer until it is drawn again. Harmless [INFERRED from D4.3 and the display's offset-only access].

---

## CC-3 Core 0's side

**CC-3.1 The publication, amended** (A-4.D1). `am_fb_rpi4_fc_publish_closing` keeps the mix count, ONE `dsb sy` before the stamp, the stamp, and `fc0_publish`; it loses the clean loop (both the hooked `fb_clean_lines` of the cut-off recipe and `fb_clean_lines_nohook` of the cut-on one) and the `C0P_CLEAN` bracket. The `dsb sy` is not needed by the protocol (B2.6.10: a Store-Release orders every earlier access of the PE before the release is observed); it is kept so that `fage` and `fph` still read "after the pixels are complete" [DECIDED; Gate 2 may strike it]. `fb_clean_lines_nohook` is removed (an unused static function fails `-Wunused-function -Werror`); the declared function list says so (CC-14).

**CC-3.2 What core 0 keeps clean.** Init's whole-grant clear (`am_fb_rpi4_init`, `am_fb_rpi4.c:1033` at this head), `am_fb_rpi4_flip` (`:1977`; the not-started path, `flip: refused`: no worker exists), `am_fb_rpi4_flush` (R0436 bring-up stage only). The black rows 568..571 of the tall frame and the last line's tail stay black and coherent from the boot clear, as R0581 FH-3.5 established; the clean's range stays R0581's.

**CC-3.3 THE SAVING, AS AN INTERVAL** (no probe boot before ratification: his Q4 a). [COMPUTED at R0562's one measured rate]
- The measured rate: median 2,083 cycles a line of 64 B (p25 2,056, p75 2,090, min 1,861) on the 672 x 512 frame, `docs/research/r0562_core0_hal`, `gate5_freeze.md:19` (R0562 freeze): 0.473 cycles a byte; R0579 and R0581 use 0.472. Core clock 1.5 GHz (`r0581_s2_f.log` pmu cyc 7,507,094,817 over 5 s = 1.501 GHz).
- Lines and cycles: R0580's 784 x 512 frame, 1,605,632 B, 25,088 lines: 757,858 cycles = **505 us** a field. R0581's tall frame, rows 0..567, 1,781,248 B, 27,832 lines: 840,749 cycles = **560 us** a field (125,440 and 139,160 instructions at five a line: `dc cvac`, `ldr`, `add`, `cmp`, `b.hi`, `objdump_clean_loop.txt:7-11`).
- Scaling is linear in bytes: an ASSUMPTION from one measurement (U-4).
- **The yield y** is the fraction of that cost that actually leaves core 0: core 2's cleans of lines still Modified in core 0's L1 are serviced by core 0's L1 (TRM 7.5, `a72_trm_r0p3_l2_cache_coherency.txt`: "belongs to the L1 memory system. Any access that hits against a line in this state must be serviced by the L1 memory system"); no committed source gives the cost [UNSOURCED]. The saving is s = 560 us x y, y in [0, 1]. The interval is the whole of [0, 1]; the sitting reads core 0's whole line (pmu cyc and rule L, not a bracket).
- **Break-even for R0581's t = 10 window** [COMPUTED, Gate 0 6, from two pairs of readings]: the deficit builds over k fields, k >= about 56 (R0581 round 2 against round 1: 14,410 us for a 234-258 us saving: k = 56-62; round 1 against R0580: k = 140-157). From -9,700 us to the rule's -5,000 needs 4,700 / 56 = **84 us a field = 15 percent of 560**; to R0580's -1,226 needs 151 us = 27 percent. So t = 10 passes if y >= 0.15 (to the rule), and returns to R0580's reading if y >= 0.27 [MODEL on two estimated slopes, not a measurement].
- On the shipped 512 frame alone, 505 us: R0580's -1,226 at t = 10 would turn positive at 22 us a field (k = 56).

**CC-3.4 Core 2's load** [COMPUTED]: 560 us on 20,000 = 2.8 percent (505: 2.5 percent), plus today's 0.3 percent: about 3.1 percent of a period, under the assumption that core 2 cleans at core 0's rate (U-1: its own rate is a board figure; the model's range is 0.4-1.8 ms, CC-8.3).

---

## CC-4 Core 2's side: the sequence

**CC-4.1 The spin.** In the product loop's spin to the next target, on every pass (after the existing hold release, health and window checks): `h = ldar(pub.head)`; `if (h != s2.clean_seq /* and, under L2 only, next - now >= G */) { idx = pub.slot_idx[(h - 1) % FC_Q]; fw_clean(base + idx x height x pitch, clean_len, stride); s2.clean_seq = h; }`, plus the window statistics of CC-11. The reads are `pub.head` and its slots only (the unit's header rule: "It reads only pub.head, its slots and ctl"); the clean's operands come from `ctl` (CC-7).

**CC-4.2 `fw_clean(addr, len, stride)`** (A-4.D2; the unit's ONE cache-maintenance function; `noinline`, a leaf):
```
dsb sy                                  ; (1) the leading barrier: the acquire load of head is complete, the clean may not run ahead of it
for (p = addr; p < addr + len; p += stride) dc cvac, p       ; (2) one clean per line, to the PoC
dsb sy                                  ; (3) the trailing barrier: the clean is complete and its effects visible
ret
```
No hook, no `wfe`, no other memory access. [CC-5 sources every line.]

**CC-4.3 At a target.** `fc2_release_due`; `fc2_take_read`; then CC-8's rule (L1 or L2); `fc2_commit` (`back`, release); `fw_post`. The ORDER, kept: the clean is complete (3) before `back` is stored and before the post (ADR-0052 A1: the clean precedes the post; ADR-0084 D4.4: the reservation precedes the post; [N8]).

**CC-4.4 The window and the health calls during a clean.** The clean is ATOMIC, not chunked: 0.4-1.8 ms against holds measured in tens of ms (hold = `t_reply + 2P + m` = 41 ms). Holds that fall due during a clean are released up to C late, which is safe (the hold's release is a deadline to be no earlier than, not a deadline to be no later than; [N6], modelled, CC-8.3); a target that falls inside a clean is served at its end (modelled). Health is queried only when the next target is more than `H_guard` (1 ms) away (D3.6) and never while a clean runs; a clean is never started inside `fw_post`, the re-anchor call or `fw_health`. **The clean never sits between the two stores of the stat cell's sequence** (D7.2, [N5]): `fw_publish` runs between cleans, never inside one (it runs at the head of a spin pass, `fw_clean` is called after it).

---

## CC-5 The barrier, with its ARM citations (Gate 2 attempt 1, finding 1; every cut is committed under `docs/gate0/sources/` or the earlier release it names)

**CC-5.1 Why a barrier is required between the acquire and the first `dc cvac`.** [SOURCED] DDI 0487 M.d **D7.5.9.15** "Ordering and completion of data and instruction cache instructions" (cut `docs/gate0/sources/ddi0487_md_d7_5_9_15_cmo_ordering.txt`, pdfminer index 7666, printed D7-7667): a data cache instruction that specifies an address "Can execute in any order relative to loads or stores that access an address in a different cache line of minimum size, as indicated by CTR_EL0.DMinLine, unless a DMB or DSB is executed between the instructions." and "In all cases, where the text in this section refers to a DMB or a DSB, this means a DMB or DSB whose required access type is both loads and stores." The `ldar` of `head` and a `dc cvac` of a pixel line are in different lines; Load-Acquire is not named among the orderers. So the clean MAY execute before the acquire, hence before core 0's last pixel stores are observed by core 2, hence a line made dirty after the clean could be shown: R0456's streak.

**CC-5.2 The form: `dsb sy`.** [SOURCED] **B2.6.9** Data Synchronization Barrier (R0535's cut `releases/R0535_Secondary_Release/docs/sources/ddi0487_md_b2_6_9_dsb.txt`): "no instruction that appears in program order after the DSB instruction can alter any state of the system or perform any part of its functionality until the DSB completes"; a DSB of reads and writes waits for "All Explicit Memory Effects generated by instructions in program order before the DSB", the acquire load included. The access type is loads and stores (`sy`, no option qualifier narrows it), as D7.5.9.15 requires. **The domain is `sy`** [DECIDED]: the project's existing form (`fw_clean_inval`, `fb_clean_lines`), and the post's target (the VideoCore's mailbox) is outside the Inner Shareable domain; whether `ish` would suffice is [UNSOURCED] and not needed.

**CC-5.3 The DMB form, recorded and NOT taken.** [SOURCED] **B2.6.2** DMB (cut `docs/gate0/sources/ddi0487_md_b2_4_1_b2_6_2_b2_3_1.txt`, index 298-299, printed B2-299/B2-300): "The DMB instruction ensures that all affected memory accesses by the PE executing the DMB instruction that appear in program order before the DMB instruction and those which originate from a different PE, to the extent required by the DMB options, which have been observed by the PE before the DMB instruction is executed, are observed by each PE ... before any affected memory accesses that appear in program order after the DMB instruction are observed by that PE." and "The DMB instruction affects only memory accesses and the operation of data cache and unified cache maintenance instructions". D7.5.9.15.1's Example D7-2 (index 7667-7668) is the same idiom across PEs (`P0: DC CVAP X1; DMB; STR [X3]`; `P1: loop: LDR [X3]; CBZ loop; DMB; DC CVAP X8`). That is about the PoP and a different DC: support by ANALOGY, not the rule [INFERRED]; the formal model's cumulativity text (the full definition) is not extracted. The DMB is cheaper (a few cycles against a DSB that waits for the acquire), but one barrier per publication is noise against 25,000-28,000 cleans, so the form whose text is quoted is taken. R-CLEAN-DMB: if Gate 2 asks for the DMB, `gate-deep-investigation` (Fable) reads the formal model.

**CC-5.4 Completion before the post.** [SOURCED] D7.5.9.15 (same cut): "A cache maintenance instruction can complete at any time after it is executed, but is only guaranteed to be complete, and its effects visible to other observers, following a DSB instruction executed by the PE that executed the cache maintenance instruction." **B2.4.1** Completion and endpoint ordering (cut, index 286, printed B2-287): "These completion rules mean that, for example, a cache maintenance instruction that operates by VA to the PoC completes only after memory at the PoC has been updated." The section's own status: B2.4's rules "have been architected but not yet formalized". So core 2 needs its own terminal `dsb sy` after the loop and before the post: barrier (3). `fw_mbox_call` already opens with `fw_clean_inval`'s `dsb sy` (`smp_flip_worker_main.c:68-73`), a second one; the post is a Device-memory MMIO write after the DSB (B2.6.9: nothing after it performs any part of its functionality until it completes).

**CC-5.5 The chain for core 0's stores** [SOURCED + INFERRED]. (a) Core 0's pixel stores precede its Store-Release of `head` (B2.6.10, R0536's cut `releases/R0536_Barrier_Instrument/docs/sources/ddi0487_md_b2_6_dmb_acquire_release.txt`: "such that all of the memory accesses, RWx, are observed by each PE ... before Wrel is observed by that PE"). (b) Core 2's `ldar` observes `head`; (c) barrier (1) completes it before the clean; (d) the clean by VA to the PoC "affect[s] the caches of other PEs in the shareability domain" (D7.5.9.5, Table D7-3 Inner Shareable: "All PEs in the same Inner Shareable shareability domain as the PE executing the instruction"; the cut `releases/R0546_Flip_Core/docs/sources/ddi0487_md_d7_5_9_5_dc_by_va_to_poc.txt`), and the A72's inner domain "includes the L1 data cache of the executing core, the L2 cache, and all other L1 data caches in the processor" (TRM r0p3 6.4.2, `releases/R0533_SMP_Substrate_Gate0/docs/sources/a72_trm_r0p3_l1_coherence_sync.txt`). DC ZVA's writes, should R0581's work use them, are Explicit Memory Effects (B2.3.1, same cut as B2.6.2, printed B2-258) and are ordered like stores [INFERRED]; R0581's round 3 stopped without code, so this is dormant.

**CC-5.6 What is NOT sourced, and how the sitting tests it.** (i) The step (b)-(d) chain's last link (core 2's `dc cvac` reaches core 0's dirty line AFTER the release/acquire pair and the DSB) rests on the quoted architecture text and the A72 TRM sentence, not on the formal model: HYPOTHESIS-grade; TEST: his eyes for R0456's streaks (rows of an older frame, `streaks_seen`) over 390 s of Spooky Town and the instrument (`mix`, `fstall`); a failure shows as a visible streak, a PASS on one board and one title is evidence, not proof. (ii) That the VideoCore's scan-out reads at or beyond the PoC through the alias 0xC0000000 (`am_fb_rpi4.c:86-96`) is "the one assumption that is not an ARM fact" (R0456, R0546 G0 4.4); unchanged by R0582; the same TEST. (iii) What the clean costs core 2 and core 0 (CC-3.3, U-1, U-2): a board figure. (iv) The display's latch position and the slack for a late post (U-3). (v) The formal-model reading of the DMB (R-CLEAN-DMB).

---

## CC-6 The mark (Gate 2 finding 4)

**CC-6.1** `clean_seq` is the `head` value whose newest slot was cleaned: a 64-bit monotonic number; core 2's private word, initial 0 (equal to `tail` and `head` at start). A buffer index re-published later carries a NEW value and is cleaned again; a mark keyed by index or slot is the killed mutant MUT_MARK_BY_INDEX (CC-16).
**CC-6.2** Only the NEWEST slot `(h - 1) % FC_Q` is cleaned. With `nclosing > 1` published in one batch, core 2 may see `head` jump by more than one: the older slots are never cleaned and never shown: counted `fdrop` at the take (D4.6-consistent).
**CC-6.3** Core 2 compares `clean_seq` with the head it takes at the target (L1) or takes the slot `clean_seq - 1` (L2). The comparison is exact, not "at least".
**CC-6.4** The mark is shared with the explorer: the take/mark logic is written in `smp_flip_cells.h` (CC-15.4), not in the worker loop, so the explorer tests the shipped code and not a copy ([N4]).

---

## CC-7 The range and the cells (Gate 2 finding 5; read at the pin)

**CC-7.1 `ctl`** (`smp_flip_cells.h:189-194`; writer core 0 before `start`, never after; 72 of 128 bytes today [COMPUTED: start, stop 16 + ten uint32 40 + `shown` 4 + 4 padding + `pitch_bytes` 8]) gains, in this order after `pitch_bytes`: `uint64_t fb_base` (the framebuffer base, 64-aligned: R0581 asserts it for its own reason, FH-3.5), `uint64_t clean_len` (`am_fb_rpi4_clean_rows(fb) x pitch`: R0581's rule carried to core 2 unchanged), `uint32_t clean_stride` (`CTR_EL0.DminLine`'s line, from core 0's existing read; core 2 reads no new system register: F1's `mrs` set is unchanged), and ONLY IF HE RATIFIES L2 `uint32_t clean_guard_us` (CC-8.2's guard, in what would be padding). New size 96 of 128 [COMPUTED]. The buffer's offset is `idx x ctl.height x ctl.pitch_bytes` (as the post's offset already is: `idx x ctl.height`).
**CC-7.2 `stat`** (`FS_NV` 44: 16 + 44 x 8 = 368 of `FC_STAT_SPAN` 384 [COMPUTED]) gains exactly two 8-byte values: `FS_CLN_LATE` and `FS_CLN_MAX` (CC-11). Afterwards 16 + 46 x 8 = 384: the span is FULL and `_Static_assert(sizeof(fc_stat_t) <= FC_STAT_SPAN)` (`:224`) still holds. A third value needs the span changed: a layout decision of its own, not made here.
**CC-7.3 The span function** (shared, in `smp_flip_cells.h`, pure): `fc2_clean_span(&ctl, idx, &addr, &len)` returns `addr = ctl.fb_base + idx x ctl.height x ctl.pitch_bytes`, `len = ctl.clean_len`, and refuses (returns 0, the clean is not run and the failure counted as `fmis`-class: a STOP at the sitting) when `idx >= nbuf`, `addr` or `len` is not a multiple of the stride, or `clean_len > height x pitch_bytes`. Its arithmetic is the object of T-RANGE (CC-15.2).
**CC-7.4 Alignment** (N10): `fc_start` asserts (a hard stop at start, before any publication, with the existing "[R0546] flip core: grant refused"-class text) that `fb_base`, `height x pitch` and `clean_len` are multiples of `clean_stride`; the loop covers the last line only then (`am_fb_rpi4.c:216-220` today).
**CC-7.5 The geometry R0581 delivers.** On the tall frame (784 x 572, pitch 3,136): `clean_len` = 568 x 3,136 = 1,781,248; on every 512 frame: `height x pitch` (784 x 512: 1,605,632). T-TCLEAN (R0581's: every store of every sink lies inside the cleaned set, the uncleaned set poisoned and asserted untouched) reads the range from `ctl` (core 2's), not from the driver's helper alone (CC-15.2).

---

## CC-8 THE LATE-FIELD RULE: TWO VARIANTS, HIS CHOICE AT RATIFICATION (Gate 2 finding 2; Q2 a: "La regola la scegli alla ratifica, con i numeri del modello")

**CC-8.1 The situation.** A publication has a clean of C microseconds on core 2 (CC-3.3: 0.4-1.8 ms, the sitting measures it). A publication stamped less than C before a target has its clean unfinished when the target arrives. Over a whole beat (the machine's 19,967 us field against the display's 20,000 us, ADR-0084 D4.1) publications drift uniformly through the period, so about C/P of the fields are in this situation: 0.56 / 20 = **2.8 percent** at C = 0.56 ms [MODEL, uniform drift]. The measured fph low tail agrees that it is a real fraction and not an exception: in 30 of 75 windows of R0581's S2 capture (46 of 120 of R0580's) fph p95 >= 19,400 us, i.e. at least 5 percent of the taken publications arrived 600 us or less before their target; in no window is p50 that late [MEASURED, `docs/gate0/evidence/`]. And the failing t = 10 window's publications all arrived 9 ms or more early (fph 6,600 / 8,400 / 11,000 up to p95): there almost no field is affected [MEASURED].

**CC-8.2 The two rules, complete.**
- **L1 "POST LATE".** At a target, core 2 takes the newest publication exactly as today: `tail = head`, the older unconsumed ones `fdrop`, the buffer marked busy, `back` stored (D4.4 UNCHANGED, no lagged state). If `clean_seq == head` the post follows at once. Otherwise core 2 runs (or, if one is in progress, waits for the end of) the clean of that publication, executes the trailing barrier, and posts: the post is late by up to C. The picture on those fields is the NEW one, a fraction of a period later; `fskew`'s max prints the lateness (exact, `sk_max`; the histogram's top bin clamps at 1,000 us); `late` (> L_late = 10,000 us) will NOT see it (a recorded property: D12.3 F2 "recorded, not judged").
- **L2 "SHOW THE OLD ONE AGAIN".** The clean is atomic and core 2 is one processor: while the loop runs, core 2 cannot post. So L1's delay is not a choice of the take rule, it is what an atomic clean in progress at a target costs; the ONLY way to post on time is not to START a clean that could not end before the target. L2 therefore adds a GUARD: on seeing a new head, core 2 starts the clean only if the next target is at least `G` microseconds away; otherwise it DEFERS it (the publication stays uncleaned, in the ring, reserved). At the target core 2 takes the newest publication whose clean is COMPLETE: the slot `clean_seq - 1` if `clean_seq > tail`, `tail = clean_seq` (NOT `head`: D4.4 and `fc2_take_read` AMENDED; the newer uncleaned publication stays in the ring for the next target; the ring of 8 slots holds the lag), the older unconsumed ones `fdrop`; if `clean_seq == tail` the field is a repeat (`frep`). It posts on time, and AFTER the post's reply cleans the deferred publication (a full period ahead of it). The picture on a deferred field is the previous one once more; the newer one is shown a period later, or superseded by a still newer one. `G` is a number the build needs and the sitting does not yet have: the ratified constant `AM_FC_CLEAN_GUARD_US` (ctl word, the 4 padding bytes of CC-7.1), which can only be the model's upper bound of C, 1,800 us, until `fcmax` has measured C; a G below the real C leaves some cleans in progress at the target, and those posts are late as in L1 (not unsafe). The cost of the number is a cost L1 does not have.
- Both: the order clean-complete, then `back`, then the post; the clean is atomic; a hold released during a clean is released at its end (CC-4.4).

**CC-8.3 THE TIMED MODEL'S NUMBERS** (`docs/gate1/clean_timed_model.py.txt`, R0546's `flip_cells_timed.py` / `p1_timed.py` with a clean delay and the two rules; the output, `docs/gate1/clean_timed_model_out.txt`; [MODEL], not a measurement). N = 5 buffers, hold `t_reply + 2P + m` (m = 1 ms), O2 (latched display), the beat PF = 19,967 against P = 20,000, publication jitter w = 500 and 2,000 us, issue jitter 50 us, round trip uniform [0, 400] us (the board's p99 is 324-368 us), 12,800 fields, seeds 1..3 averaged. The latch's distance after the target (`lam`) is NOT SOURCED (D4.5 "[unverified]"); A-2's phi = phi_1 - J with J = 3,112 us leaves about 3.1 ms of slack [INFERRED], so the model runs `lam` = 1,000, 2,000 and 3,200 us. Columns: `delayed` posts later than the target because of the clean (count, percent of flips, mean and max delay in us); `cdrop` cuts with no free buffer; `fdrop` publications never shown; `frep` targets with nothing to take; `lrep` display latches with nothing new (a repeat the viewer sees); `lover` posted offsets overwritten before any latch (a flip never shown); `unsafe` buffers released while shown (must be 0); `age` publication-to-display mean/max (us).

Selected rows (publication jitter w = 500 us; the full table, with w = 2,000 and `lam` = 1,000 and 3,200, is `docs/gate1/clean_timed_model_out.txt`; w = 2,000 shows the same pattern: at C = 560 L1 delays 2.90 percent, L2 with G = C adds 108 repeats). `lam` = 2,000 us. Per run of 12,800 fields (about 12,100-12,200 flips), means of three seeds:

| C (us) | rule | flips | late posts (% of flips; mean / max us) | deferred cleans | cdrop | fdrop | frep | display repeats `lrep` | offsets overwritten `lover` | unsafe | age mean / max (us) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 (today) | - | 12,160 | 0 | 0 | 459 | 180 | 618 | 623 | 0 | 0 | 11,601 / 21,996 |
| 400 | L1 | 12,160 | 237 (1.95 %; 193 / 398) | 0 | 459 | 180 | 618 | 623 | 0 | 0 | 11,601 / 21,996 |
| 400 | L2 G = C | 12,092 | 0 | 254 | 526 | 181 | 686 | 691 | 0 | 0 | 11,994 / 22,392 |
| 560 | **L1** | 12,160 | **340 (2.80 %; 270 / 558)** | 0 | 459 | 180 | 618 | 623 | 0 | 0 | 11,601 / 21,996 |
| 560 | **L2 G = C** | 12,067 | 0 | 332 | 552 | 179 | **711** | 716 | 0 | 0 | 12,139 / 22,559 |
| 1,000 | L1 | 12,160 | 633 (5.20 %; 486 / 998) | 0 | 459 | 180 | 618 | 623 | 0 | 0 | 11,601 / 21,996 |
| 1,000 | L2 G = C | 12,001 | 0 | 555 | 623 | 175 | 777 | 782 | 0 | 0 | 12,535 / 22,998 |
| 1,300 | L1 | 12,160 | 824 (6.78 %; 637 / 1,298) | 0 | 459 | 180 | 618 | 623 | 0 | 0 | 11,601 / 21,996 |
| 1,300 | L2 G = C | 11,948 | 0 | 703 | 669 | 181 | 830 | 835 | 0 | 0 | 12,810 / 23,293 |
| 1,800 | L1 | 12,160 | 1,133 (9.32 %; 896 / 1,798) | 0 | 459 | 180 | 618 | 647 | 23 | 0 | 11,641 / 22,161 |
| 1,800 | L2 G = C = 1,800 | 11,865 | 0 | 944 | 746 | 187 | 913 | 918 | 0 | 0 | 13,271 / 23,798 |
| 400 / 560 / 1,000 / 1,300 | L2 with the FIXED guard G = 1,800 | 11,865 | 0 | 944 | 746 | 187 | 913 | 918 | 0 | 0 | 13,271 / 23,798 |

With the display's latch only 1,000 us after the target (`lam` = 1,000: the tightest slack run): L1 at C = 1,000 / 1,300 / 1,800 raises `lrep` 623 -> 691 / 762 / 826 and `lover` 0 -> 68 / 138 / 203 (a late post missing the latch is shown a period later: a repeat for the viewer); at C <= 560 nothing changes. With `lam` = 3,200 (the slack A-2's phi suggests) L1 changes `lrep` and `lover` at NO C up to 1,800. The Spooky Town t = 10 window's shape (table K2: 250 fields with every publication 10.0-18.3 ms before its target): NO field is late, deferred or repeated under either rule at C = 560 or 1,800: the window the release exists for is not touched by the rule.


**CC-8.4 READING THE TABLE** (the recommendation, not the decision):

1. **Safety does not depend on the rule**: `unsafe` is 0 in every row of both rules (no buffer is released while shown or about to be shown). **`cdrop` under L1 equals today's at every C** (the clean does not touch the buffer budget): D4.4's take rule is unchanged and no lagged state exists.
2. **L1's price is latency on about C/P of the fields**: at C = 560 us, 2.80 percent of the flips are posted 270 us late on average (558 at most) [MODEL]; at 1,800 us 9.32 percent, 896 / 1,798 us. Whether a late post also costs a display repeat depends on the latch's slack (U-3, [UNSOURCED]): none at `lam` >= 2,000 up to C = 1,300; from C = 1,000 at `lam` = 1,000. `late` (> 10,000 us) will not see it; `fskew`'s max and the new `fcl` will.
3. **L2's price is a repeat of the old picture, and it is paid in repeats and cuts**: with the ORACLE guard (G = C, which no build can have before C is measured) at C = 560 us: +93 `frep` and +93 `cdrop` per 12,160 flips (0.77 percent), mean publication-to-display age +538 us; at C = 1,000 us +159; at 1,800 us +295 (2.4 percent). With a FIXED guard of 1,800 us (the only constant a ratification could carry before the sitting) the cost is the 1,800 row at ANY true C: 944 deferrals, +295 `frep` and +287 `cdrop` (2.4 percent), mean age +1,670 us, even if the real C is 400. These are the "repeat-then-drop cascade" and "stutter" of Gate 2 attempt 1, finding 2 (d), now quantified at 0.8-2.4 percent of the fields: a cadence cost (R-FLIP-CADENCE), uncounted today and recorded, not judged (A-Q4 (b)).
4. **L1 is the cheaper rule at every C in the range for the two things the model counts as damage (repeats and cuts), costs latency instead**, needs NO guard constant, NO lagged state and NO change to D4.4's take rule or `fc2_take_read`, and its failure is bounded by C (a post at most C late, never unsafe). L2's one advantage is that the delivered picture is never later than a target: bought with 0.8-2.4 percent more repeats and a constant the sitting has not measured.
5. **Where each is better**: L2 with the oracle guard beats L1 only if a late post is worse than a repeat for him (a joystick-to-picture latency of up to C on 3 percent of the fields, against a repeated old picture on 0.8 percent); that is his judgement, not a number. If the latch's slack is under C (`lam` = 1,000 with C >= 1,000), L1's late post becomes a repeat too and the two rules cost about the same in repeats.
6. **Recommendation: L1** (Gate 0's, kept after the numbers). The sitting reads C (`fcmax`) and the fraction of late posts (`fcl` / `fl`); if C lies outside 0.4-1.8 ms the question returns to him with the model re-run.


**CC-8.5 What Gate 3 builds.** The ONE rule he ratifies. The other lives in the model alone (not as a compile option: two shipped variants would double the proofs). If C measured at the sitting lies outside the model's range (above 1.8 ms), the report goes back to him with the model re-run at the measured C.

---

## CC-9 What is not touched, and the paths (finding 9)

CC-9.1 Cut-on started mode (the shipped image): core 2 cleans. CC-9.2 Cut-off started mode (`fc_cut_publish`, `gov_present_gated`, the same publication function; the hooked `fb_clean_lines` today): core 2 cleans too; Gate 3 builds the cut-off recipe (`-DAMINDS_FLIP_CUT=OFF`, whatever its option is called at the head) and runs its checks, since it stays a supported configuration. CC-9.3 The not-started path (`flip: refused`): `am_fb_rpi4_flip` keeps core 0's clean, unchanged. CC-9.4 Init's whole-grant clear; `flip_cal.c` (the calibration image; its worker mode never publishes: `FS_CLN_*` stay 0 and the grammar's new keys are absent there, as `fph` is); `am_fb_rpi4_flush`; the USB worker on core 3; Denise's worker on core 1; the governor's pacing; `config.txt`. CC-9.5 The core-0 probe (ADR-0085 A4): the `C0P_CLEAN` bracket has nothing left in the started mode; Gate 3 removes it under `AM_CORES_C0P`; no probe image is delivered by R0582.

---

## CC-10 The rules of the checker (Gate 2 findings 6 and 7)

The flip worker's F1-F10 are `tests/check_flip_worker.sh` and `tests/flip_worker_scan.py` (the scanner's header: "F6 cache maintenance in the range is dc civac only, only in fw_mbox_call"); `tests/check_smp_flip.sh` is R0539's structural check with its FP/SIMD scan and is NOT amended (`dc cvac` is not an FP/SIMD instruction: R-FLIP-SCAN does not fire). R0582 amends the former:
- **F4** the branch targets that leave a function: {`smp_flip_worker_main`, `fw_mbox_call`, `fw_clean`}.
- **F6** `dc cvac` only in `fw_clean`; `dc civac` only in `fw_mbox_call`; no `dc ivac`, no other `dc`, no `ic`, `tlbi`, `at`. (An invalidate of a line dirty in core 0's L1 would discard pixels: the mutant "dc civac in fw_clean" and "dc ivac" must each fail F6.)
- **F9** `fw_clean` is `noinline`; every other function except `smp_flip_worker_main` and `fw_mbox_call` stays `static inline __attribute__((always_inline))`. The name `fw_clean` is on F9's list of allowed definitions; F9's name bans (`uart0_`, `am_fb_`, ...) are unchanged.
- **F10** unchanged: `fw_clean` forms no `adrp` address (its operands are registers from `ctl`); a clean of an address formed from a data symbol would fail F10.
- **F11 (new)** the barrier: in `fw_clean`'s text a `dsb sy` precedes the first `dc cvac` and a `dsb sy` follows the last `dc cvac` before the function's one `ret`; `fw_clean` holds no memory access other than `dc cvac`, no `br`/`blr`, no branch leaving it except `ret`; and every call site of `fw_clean` in the range is reached after an acquire load of `pub.head` in the same caller (an `ldar`). The check is on the LINKED ELF.
- The stack bound (D1.4): static chain 656 bytes against 2,048 (an information line next to it); `fw_clean` is a leaf.
- The census (F7) and F1, F2, F3, F5, F8: unchanged.
- `--selftest` gains the mutants of CC-16 (R-rows B1-B8).

---

## CC-11 The instrument (finding 5's "the D7.1 grammar")

**CC-11.1** `FS_CLN_LATE`: cumulative count of takes at which the newest publication's clean was not complete when the target arrived (L1: posts delayed; L2: cleans deferred, whose field took the previous publication or repeated). `FS_CLN_MAX`: the WINDOW's longest `fw_clean` duration, microseconds, from before barrier (1) to after barrier (3), by `cntpct_el0`, reset with the window as `fph` is. Printed ` fcl=<n>` and ` fcmax=<us>` after ` fph=`, in the status block's grammar (ADR-0084 D7.1; ADR-0059 D3 annotation). The readers (`read_s1_r0582.py`, `read_s1b_r0582.py`) take both keys; their absence on an image that has the clean on core 2 is MALFORMED.
**CC-11.2** One boot line printed by `fc_start` after the ctl words are written: `[R0582] picture clean: core 2, rule L1|L2, base=0x%x, len=%u, stride=%u` with the values from `ctl`. The reader tests len against the printed geometry (CC-17: `len == rows x pitch` for the tall form, `height x pitch` for a 512 form) and requires the rule letter the ratified build carries.
**CC-11.3** D12.3: both counters RECORDED, NOT JUDGED (A-Q4 (b), F-1 (a) precedent: R-FLIP-CADENCE, R-FLIP-LATENCY stay touched, not judged). One new STOP: `streaks_seen: yes` (CC-17).

---

## CC-12 Consequences that are not cures

**CC-12.1 B1-HANG** (R0546 `gate4_finding_b1_hang.md`: core 0 stopped inside the hooked clean). A core-2 clean that hangs (a stuck access) freezes the PICTURE: core 0's `fstall` counts publications unconsumed over 50 fields and prints a WARNING while the machine runs on (D15.1: core 0 never waits for core 2). That is milder than B1-HANG and it is a consequence, not a cure (N7). The clean on core 2 carries no hook: the worker has none and F9 forbids `am_audio_`.
**CC-12.2 What a wrong barrier looks like.** Rows or bands of an older frame on moving content (R0456's streaks), fixed in position per buffer; a PASS of everything else. That is why the sitting's picture questions are positive-form and carry `streaks_seen`.

---

## CC-13 Scanline determinism and epsilon = 0 (Manifest 4.4)

The machine does not change: no bus, no CPU, no Copper, no Blitter, no Denise, no Paula, no CIA step; no clock the machine reads; no pixel value. Core 2 reads nothing the machine computes and writes nothing it reads (D15.3); `dc cvac` writes no value, it moves bytes the machine already wrote. The board hash image H refuses the flip core (D8.2, refusal 16: a configure-time refusal), so the board Oracle runs the same machine; the host Oracle has no presentation path. Epsilon = 0 is PROVED by CC-14, not argued. What changes is core 0's timing, which Manifest 4.4 does not count as machine state, and what the display shows when (latency, cadence), which is the presentation's and his to see.

---

## CC-14 Identity (T-ID)

**CC-14.1 Byte-identical, PROVED** (R0581's FH-I.1 shape): every member of `libaminds_machine.a` (`cmp` of the members built from the base and from the commit in fresh directories); `git diff <R0581 head> <commit> -- src/machine include reference third_party golden tools/refexport tools/oracle` is EMPTY; the host Oracle (`oracle_cores.sh` at its committed count; the 3,200-field exports of the acceptance titles cmp-equal to R0581's); `board_hash.o`, `smp_den_*`, `kbd_input.o`, `am_audio_rpi4.o`, `am_sd_rpi4.o`, `uart0.o`, `guest.o`, every USB object.
**CC-14.2 Changes by design** (the declared function list `tests/target/declared_functions_r0582.txt`; the method is `identity_objects_r0581.sh`'s, by object with relocations kept, `objdump -dr` per function; one function outside the list stops Gate 3): `am_fb_rpi4.o`: `am_fb_rpi4_fc_publish_closing`, `fb_clean_lines_nohook` (removed); `main.o`: `fc_start`, `fc_status` (and `fc_publish`-class callers only if a helper is inlined into them); `smp_flip_worker_main.o`: `smp_flip_worker_main`, `fw_publish`, `fw_win_reset`, `fw_clean` (new); and under `AM_CORES_C0P` only: the probe's bracket. Declared HAL files: `src/hal/rpi4/am_fb_rpi4.c`, `main.c`, `smp_flip_cells.h`, `smp_flip_worker_main.c`, `core0_probe.[ch]`. **The limit** (R0580 F-R2-8, R0581 FH-I.3): the board build is `-O3 -flto`, so object identity is NOT image identity; the image-level property is `check_cck_structure.sh`'s (CC-14.3).
**CC-14.3 `check_cck_structure.sh` expectations** (R0563's, `releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh`; it pins ONE F base, R0580's F Spooky Town image, `r0580-f`, kernel8.img `6a0562b9...`, ELF `d474156a...`; there is no P base; R0581's S2 image read SAME against it). Run on the delivered F image against that base. **Expectation [HYPOTHESIS, not a prediction the sitting depends on]: SAME**: the functions SC1 and SC2 compare (`enter_one_cck.part.0`, the tick's clones, the per-step bus calls, the hand-overs, the cores' spin) are the machine's and are not edited by R0582; but R0580's round 2 saw the LTO link reshape core 0's loop when only `am_denise.c` grew (F-R2-8), and R0582 edits `am_fb_rpi4.c` and `main.c`. If the verdict is DIFFERS: reported with the image; the sitting carries the Spooky Town rule-L row anyway (ADR-0023 D-A3.8 item 4; here it is the acceptance row); a rule-L failure is then attributed (cost or reshape) as R0581 7.1 row 5 does. The script exits 0 on DIFFERS (report-only), 2 on an unusable input. Whether the base moves at the freeze is Gate 5's, by R0580's precedent.
**CC-14.4 The H image** is built for the identity row only, not delivered, not booted; a sitting H only if `board_hash.o` or an `smp_den_*` object differs or the tap moves (R0581 FH-I.4): it is not expected to.
**CC-14.5 No P image** (his "c: non mi serve piu' il Pico"): not built, not delivered, not booted; the RP2040 recipe (`-DAMINDS_USB_HOST=OFF`) is built COMPILE-ONLY in Gate 4's `-Wall -Wextra -Werror` variants (R0581 FH-I.5): `am_fb_rpi4.c` and `main.c` are shared.

---

## CC-15 The tests (new ones in `releases/R0582_Clean_Core2/tests/host/`; written first, run RED against the unchanged tree, then green; a release's new tests never go into an older release's file)

**CC-15.1 T-ID** (CC-14), `identity_objects_r0582.sh`, with its declared function list printed beside the actual one. **Declared function list for the new code:** `fw_clean` (smp_flip_worker_main.o), `fc2_clean_span` (inline in smp_flip_cells.h; appears in the worker and `main.o`'s `fc_start`), the fields of `fc_ctl_t` and the two `FS_` names.
**CC-15.2 T-RANGE** (host unit test of the span function; finding 6's dataflow property): enumerates every geometry the driver can grant (tall 784 x 572, the 512 forms 784 / 672 / 640 wide, pitches, `nbuf` 5 and 6, every `idx`) and asserts `fc2_clean_span`'s `(addr, len)` equals the driver's own `base + idx x height x pitch` and `am_fb_rpi4_clean_rows(fb) x pitch`; that the covered set contains every byte a sink can store (T-TCLEAN's enumeration of `fb_on_line`, `fb_on_line_panel`, both replicas) and no byte of the black rows; that a bad `idx`, a misaligned base or length, `clean_len > height x pitch` are refused. **T-TCLEAN** (R0581's, in its own `tests/host`) is amended where it lives to read the range from `ctl`: the cleaned byte set equals the sinks' written set on core 2's range.
**CC-15.3 T-PUBLISH** (amended where they live, the CLAUDE.md exception: a ratified rule changed): `releases/R0546_Flip_Core/tests/host/check_publish_clean.sh` and `run_publish_nohook_test.sh` pin the clean inside the publication; they are amended to pin its ABSENCE (no `dc` in `am_fb_rpi4_fc_publish_closing`'s object, one `dsb sy` before the stamp, the release store of head after it), the amendment named in each. New in R0582: the same scan on the linked ELF of every flip image kind.
**CC-15.4 The stateful explorer and the mutants.** R0546's explorer (`releases/R0546_Flip_Core/tests/host/`, `p1_explore.c`, the real header) is reused BY INCLUSION from R0582's own `tests/host/`, not edited: the clean is a step with its own yield points (core 2: observe, barrier, loop, barrier, mark are separate steps; a post cannot occur before the mark); **new invariant M6: the displayed, pending and staged buffer, and the one core 2 is about to post, was cleaned (its publication's `clean_seq` mark set) after its last publication**; M1-M5 unchanged. Exhaustive over the reachable states of the bound for N = 4, 5, 6 as D4.8 states (counts printed, compared with R0546's prototype for the unchanged parts); under L1 and under L2 (the ratified one is the shipped, the other runs as a variant of the test, not of the product). The take/mark logic lives in `smp_flip_cells.h` ([N4]); **it models the clean's ordering only as program order** (the barrier is invisible to the explorer; D4.8 "Not modelled" is kept for the cache ordering itself, and carried by F11 and the sitting).
**CC-15.5 T-TIMED** (the timed model): `clean_timed_model.py.txt` is Gate 1's; at Gate 3 it is installed as `tests/host/clean_timed_model.py`, includes R0546's `flip_cells_timed.py`'s unchanged run for C = 0 (the output must reproduce R0546's tables B-F to the figure: the regression), and reproduces `docs/gate1/clean_timed_model_out.txt` to the figure; the figures shown to him at ratification are these.
**CC-15.6 T-THREADS**: R0546's three-thread ThreadSanitizer test is reused by inclusion with the clean step added as a function call that touches a plain `uint8_t` array per buffer standing for the pixels (core 0 writes it as D; core 2 reads it in `fw_clean` after the head acquire): TSan must report 0 races; the mutant "relaxed head load" (R0546's MUT_ACQ_RELAXED) must still be reported. (A real thread test cannot see cache ordering: stated.)
**CC-15.7 T-F (listing scan)**: `tests/check_flip_worker.sh` and `tests/flip_worker_scan.py` amended as CC-10; the run on the F, F-cut-off, M and calibration ELFs; `--selftest` with the mutants of CC-16.
**CC-15.8 T-GRAMMAR / T-BOOT**: the status line's grammar with the two keys (every image kind: cal absent), the boot line (`[R0582] picture clean:`) byte for byte against the printing code; the reader's parse.
**CC-15.9 T-CCK**: `check_cck_structure.sh --selftest` unchanged (its comparator and mutant); `--verify` and the strict run on the delivered F image, the verdict recorded (CC-14.3).
**CC-15.10 The Oracle at epsilon = 0 (T-ORACLE)**: `oracle_cores.sh` at its committed count on State of the Art, Capricorn One, Workbench 1.3 (the acceptance set) and Spooky Town: the exports cmp-equal to R0581's; the Frozen Reference's `check_reference_frozen.sh` unchanged ("plus 9 correction(s)" as the repository reads it at Gate 3).
**CC-15.11 The build gates**: `-Wall -Wextra -Werror` on every variant (F, cut-off, M, calibration, and the compile-only RP2040 recipe); `tools/check_rpi4_boot_image.sh` on every image; the full `verify` on a clean clone: 0 FAIL, with the amended frozen checks listed (R0546's two; any check that pins `fb_clean_lines_nohook`'s name).

---

## CC-16 Mutants (each must be KILLED by the test named; a surviving mutant is a finding)

| id | mutant | killed by |
|---|---|---|
| B1 | the leading `dsb sy` removed from `fw_clean` | F11 (listing), `--selftest` |
| B2 | the trailing `dsb sy` removed | F11 |
| B3 | the leading `dsb sy` replaced by `dmb sy` / `dmb ish` | F11 (the form is `dsb sy`) |
| B4 | `dc ivac` in `fw_clean` (invalidate of a dirty line) | F6 |
| B5 | `dc civac` in `fw_clean` | F6 |
| B6 | `dc cvac` outside `fw_clean` (inlined into the loop) | F6, F4/F9 |
| B7 | `fw_clean` not `noinline` | F9 |
| B8 | a second memory access in `fw_clean`, or a branch out | F11 |
| M-POST | the post (or `back`) before the trailing barrier / before the clean | explorer M6 |
| M-TAKE | L1: a publication taken and posted whose `clean_seq != head`; L2: `tail = head` instead of `clean_seq` | M6 (L1), explorer + T-TIMED regression (L2) |
| M-IDX | the mark keyed by buffer index or slot | M6 (re-published buffer posted uncleaned) |
| M-OLD | the older slot of a batch cleaned instead of the newest | M6 |
| M-LEN-1 | the range one line short (`clean_len - stride`) | T-RANGE |
| M-LEN-ROW | the range one row short or `height x pitch` on the tall frame | T-RANGE, T-TCLEAN |
| M-BASE | the wrong buffer (`idx` off by one; `fb_base` of the other half) | T-RANGE |
| M-ALIGN | the alignment assertion removed | T-RANGE (an unaligned `ctl` is accepted) |
| M-PUB | the clean left in `am_fb_rpi4_fc_publish_closing` | CC-15.3's absence scan |
| M-ACQ | the head load relaxed in the worker's spin | T-THREADS (TSan) |
| M-STAT | a stat value beyond the span / `FS_NV` 47 | `_Static_assert` |
| M-GUARD | (L2 only) the guard 0 (every clean started on sight: late posts) or infinite (every clean deferred: no picture ever fresh) | the L2 explorer variant and the timed model's regression; the reader's `fcl` row |
| M-GRAM | `fcl=` / `fcmax=` dropped or reordered | T-GRAMMAR |
| M-RAT | the reader's thresholds moved | the reader's mutants (CC-17.5) |
Equivalent mutants, if any, are listed with their pins at Gate 3; none is declared here.

---

## CC-17 The board acceptance: ONE sitting, ONE image, his alone (the session writes the run sheet and stops, CLAUDE.md)

**CC-17.1 The image.** ONE F image, `kernel8-r0582-f`, built from the R0582 head on R0581's branch: R0581's tall frame (784 x 572, five buffers, `config.txt` with `max_framebuffer_height=1500`, all three files of the folder) AND R0582's clean on core 2; USB host, keyboard, mouse, joystick, external drives and the F12 menu as the shipped R0580. NO 256-line R0582-only image (his Q3 b); NO P image; NO H image unless CC-14.4's condition fires; NO probe image (his Q4 a). `docs/gate1/sitting_plan.txt` is the sitting; the run sheet is Gate 3's.
**CC-17.2 The row to be read: rule L on Spooky Town to t = 365, on the combined image, AS R0581 DEFINES IT** (R0581 spec 7.1 row 5, unchanged): from the boot, menu closed, every 5-second window to t >= 365 s: `lead_min_us >= -5,000`, `ratio = 100`, `throttled` 0 from t = 35; the leg must contain the windows through t = 365 (and 10, 120, 350) or INVALID-RULE-L-SHORT. The base's windows are R0580's S2 F capture's first leg (`tests/target/r0580_s2_f.log` of R0581, hash pinned: t = 10 -1,226 / 43 late, t = 120 -872 / 51); R0581's S1 and S2 readings are printed beside (t = 10 -24,110 / 76 and -9,700 / 69; t = 120 -5,858 / 73 and -1,241 / 53). The decisive window is t = 10 (CC-3.3's break-even: 15 percent). A violated window: FAIL RULE-L, the first violated window decides, windows after the first menu opening are information only. Rule L is R0581's acceptance AND R0582's regression row: the same line decides both (CC-17.7).
**CC-17.3 The reader** (`tests/target/read_s1_r0582.py` and `read_s1b_r0582.py`, both with `--selftest`, agreeing to the digit on every injected case; R0581's `read_s1_r0581.py` shape, F only, imported by inclusion where it stays equal). Rows, in this order; the FIRST that applies decides:

| # | row | verdict |
|---|---|---|
| 1 | the capture is complete: banner `r0582-f`, starts before the boot, a status line at t >= 390, no truncation (LOG-NOT-DRAINED) | INVALID (repeat once; a second INVALID is a STOP) |
| 2 | the boot lines present exactly once each: `[R0581] presented area:` (R0581's grammar) and `[R0582] picture clean:` (CC-11.2) with `len` equal to the geometry's | INVALID (or WRONG-IMAGE: a banner of r0581-f2, r0580, or any P image) |
| 3 | any FATAL or WARNING; `throttled` != 0 from t >= 35; ` flip: refused`, ` flip: torn`, ` flip: off`; `fstall`, `fmis`, `mix` not all 0 on the last status line (`fmis` includes a refused clean span, CC-7.3); `ratio` < 100 after t = 30; an init failure | STOP (send the capture, do not repeat) |
| 4 | THE GRANT (R0581 row 4, unchanged): the TALL form, 784 x 572, ` flip: on n=5`; the NOT-TALLER and REPORTED rows as R0581 7.1 rows 4a-4c | continue / STOP / REPORTED / NOT TALLER |
| 5 | the new keys present on every status line from the first with publications (`fcl=`, `fcmax=`) | MALFORMED if absent |
| 6 | THE CLEAN'S OWN NUMBERS (recorded, not judged: A-4.D8): `fcmax` per window and its maximum; `fcl` as a fraction of `fl`; the model's row for the measured C is printed. `fcmax` > 1,800 us at any window | REPORTED C-OUT-OF-MODEL (goes back to him with the model re-run; not a FAIL by itself, and not a PASS) |
| 7 | RULE L (CC-17.2) | FAIL RULE-L (first violated window, base and S1/S2 leads beside, the cck verdict beside) |
| 8 | NO STATEMENT (absent, a key missing or outside its words) | not a pass; the session never maps his prose to a key |
| 9 | `streaks_seen: yes`; `tearing_seen: yes`; `stutter_or_flashing_seen: yes`; `picture_sound_usual: no`; `firmware_same: no` | STOP (streaks and tearing: R0456's symptom, a dirty line shown) / not read |
| 10 | `lag_noticed: yes` (L1's late posts, or L2's repeats, perceived: his words in `note`) | REPORTED (D12.3 F7 precedent: recorded beside a PASS, he decides) |
| 11 | PASS | rows 1-10 do not apply (or 4b's report is carried), rule L held in every window of the leg, every key as expected |

**CC-17.4 His statement** (fixed keys, positive form, yes/no; his words verbatim into `note`; the session never maps his prose): `streaks_seen` (bands or rows of an OLDER picture on moving content: R0456's symptom, told in the run sheet before he looks, with the words he can recognise), `tearing_seen`, `stutter_or_flashing_seen`, `lag_noticed` (the picture reacts later than before, to a joystick or a scene cut), `picture_sound_usual`, `firmware_same`. R0581's picture keys (`sota_top_as_told`, `sota_bottom_as_told`, `menu_centred_as_told`, `lastline_notch_wrong`) are NOT asked again: his S1 answers stand (`statement_s1.txt`: yes, yes, yes, no); R0582 changes no pixel (CC-13, CC-14).
**CC-17.5 The reader's mutants** (`mutate_read_s1_r0582.sh`): a threshold moved (-5,000 to -5,001; 5 to 4 buffers; 365 to 125; 1,800 to 1,801 us), row order swapped (6 before 4; 7 before 3), a key ignored, `streaks_seen` read as no, the `[R0582]` line's `len` check dropped, the first-violated-window rule reversed, the base lead dropped from the print, the two readers sharing a function: each killed.
**CC-17.6 Failure modes, INJECTED ON THE PC BEFORE the image is delivered** (his rule of 2026-11-25; the table is `docs/gate1/sitting_plan.txt`'s; every one is shown distinguishable by verdict AND cause, fixtures are real committed captures with the boot lines produced by the real printing code and the status lines edited): the R0581 set (I-GOOD, I-TALL-PADDED, I-TALL-N4, I-FELL-*, I-FLIPOFF, I-NOLINE, I-OLDTAG, I-INITFAIL, I-FATAL/WARN/THROTTLE/RATIO/FSTALL/MIX/TORN/REFUSED, I-LEAD-6000, -120, -350, -360, -366, -BOTH, -AFTER-MENU, I-SHORT-LEG, I-BASEMISSING, I-TRUNC, I-NOTDRAINED, I-ORDER, I-NOSTMT, I-BADKEY, I-WORDS) PLUS: I-NOCLEANLINE / I-TWOCLEANLINES, I-CLEANLEN-WRONG (len not the geometry's), I-RULE-LETTER (the line's rule not the ratified build's), I-NOKEYS (fcl/fcmax absent), I-FCMAX-1801 (REPORTED C-OUT-OF-MODEL), I-FCMAX-1800 (read, not reported), I-FCL-HIGH (information), I-STREAKS-YES (STOP), I-LAG-YES (REPORTED), I-FMIS-1 (STOP: a refused span), I-BASE-OLD (R0581-f2's banner: WRONG-IMAGE), I-GOOD-R0582.
**CC-17.7 THE TWO POINTS HIS WORDS LEAVE OPEN (written as OPEN here and in the sitting plan; asked at the freeze, not now; neither is needed before the sitting).**
 (1) THE FREEZE ORDER of the two releases. His words: Q1 a "Dopo la congelata di R0582, R0581 ci si appoggia sopra"; Q3 b "R0582 non puo' congelarsi senza R0581". The two do not say whether R0581 freezes first, R0582 first, or both in one step. The state file's rule 4 (serial integration in ID order) says R0581 first; R0581 alone fails its own rule L (S2, t = 10) by construction.
 (2) THE IMAGE ON WHICH R0581'S OWN RULE L IS READ. R0581's acceptance as written (its spec 7.1 row 5) is rule L on R0581's image; R0581's image alone read -9,700 at t = 10. His Q1 a says t = 10 on the tall frame "si prova all'avvio di R0582, con un'immagine R0582+R0581": the natural reading is that R0581's rule L is read on the COMBINED image. That is a reading of his words, not his word: asked at the freeze.
 What the sitting delivers for either answer: the one capture, every window, both releases' rows. The reader prints the verdict for R0582's rows (CC-17.3) and, separately, the single line "R0581 rule L on this image: held / FAIL (window)". Neither verdict closes either release; the freeze does, with his answers.
**CC-17.8 What a FAIL or REPORTED returns to him.** FAIL RULE-L at t = 10 with R0582 in: the clean's yield was below 15 percent (CC-3.3) or core 2's clean interferes more than modelled; he decides (the trailing clean, a smaller R0581 frame, R0561's lazy CIA rebased: each a decision of his). FAIL RULE-L elsewhere with t = 10 held: attribution by the cck verdict and the base windows. `streaks_seen` yes: STOP; the barrier or the PoC assumption failed (CC-5.6); Gate 2's finding 1 is re-opened with the capture.
**CC-17.9 The board is his.** Bare-Metal Target Validation on the Pi 4 is performed by Francesco alone. This Gate attempted nothing and simulated nothing.

---

## CC-18 GATE 2 ATTEMPT 1: THE TEN FINDINGS AND THE TEN NON-BLOCKING POINTS, ANSWERED BY CLAUSE

(Review: `git show r0562-gate0:releases/R0562_Core0_HAL/docs/gate2b_review_1.md`. Gate 0's answers: `docs/gate0/research.txt` section 6. What follows is where the ANSWER IS NOW CARRIED.)

| # | finding | where it is answered |
|---|---|---|
| F1 | no barrier between the acquire of `head` and the first `dc cvac` | **CC-5.1-5.4** (D7.5.9.15, B2.6.9, B2.4.1, B2.6.2 as analogy), **CC-4.2** (the two `dsb sy` inside `fw_clean`), **CC-10 F11** (the listing rule), **CC-16 B1-B3** (mutants), cuts committed under `docs/gate0/sources/` with `verify_quotes_gate0.sh`; the explorer cannot see cache ordering (CC-15.4 says so; carried by F11 and the sitting, CC-5.6) |
| F2 | the late-publication rule undefined; cdrop/stutter with five buffers | **CC-8** whole: both rules complete (CC-8.2), the timed model at N = 5, C = 0.4-1.8 ms, both rules (CC-8.3), the choice his at ratification (ADR A-4.Q1); holds and health during an atomic clean: **CC-4.4**, in the model; the stat counters that read it: **CC-11.1** |
| F3 | the "floor of the time available" was a mean and a max | **CC-8.1** (the low tail: fph p95 >= 19,400 in 30 of 75 and 46 of 120 windows; the t = 10 window's p95 11,000), not `fage` |
| F4 | the "cleaned" mark unkeyed | **CC-6.1-6.3** (the mark is the publication's sequence; newest slot only; older `fdrop`'d uncleaned), **CC-16 M-IDX, M-OLD**, **CC-15.4** (invariant M6) |
| F5 | the cell facts wrong | **CC-7.1-7.2** (ctl: `fb_base`, `clean_len`, `clean_stride`, 96 of 128; stat: two values, 384 of 384, the span full), **CC-11** (the grammar), **CC-7.4** (alignment) |
| F6 | the F6 amendment uncheckable | **CC-10** (option (i): ONE `noinline` function `fw_clean`; F4, F6, F9 amended; F10 re-read), **CC-15.2 T-RANGE** (the dataflow property by a host unit test), **CC-16 B4-B7** (the invalidate mutants) |
| F7 | the wrong checker cited | **CC-10** (the flip worker's rules are `tests/check_flip_worker.sh` and `tests/flip_worker_scan.py`; `check_smp_flip.sh` is the FP/SIMD scan and is not amended; R-FLIP-SCAN does not fire) |
| F8 | the instruction count | **CC-3.3** (five instructions a line: `dc cvac`, `ldr`, `add`, `cmp`, `b.hi`; 125,440 and 139,160 a field) |
| F9 | the Amends list incomplete; the paths unnamed | **ADR A-4.6** (16 rows: D1.1, D1.3, D2 F4/F6/F9 and the stack bound, D4.3, D4.4, D4.7, D4.8, D6.1, D7.1, D12.3; ADR-0052 A1, ADR-0059 D3, ADR-0079 D2.3, ADR-0085 A4, ADR-0058 A6, R0546 SPEC 3-4, Alternative 5), **CC-9** (the paths: cut-on, cut-off, not-started, init, cal) |
| F10 | his ratified words not quoted; the reopening not said | **CC-0.2** (verbatim, and "THIS RELEASE CHANGES THAT DECISION OF HIS, WITH HIS KNOWLEDGE"), **ADR A-4.0**, the Release Document's ratification section, **ADR A-4.Q2** |
| N1 | sequencing: the probe | obsolete: the probe ran (R0562: 2,083 >= 2,000, B kept by the reader); he parked B; his 2026-12-07 words reopen it; his Q4 a says no probe now (**CC-0.2**, **CC-3.3**) |
| N2 | the cost figure's basis | **CC-3.3** (a board measurement, one, at 672 x 512; the scaling [COMPUTED] and its linearity an assumption, U-4) |
| N3 | the benefit is net of interference | **CC-3.3** (the yield y, the interval, the break-even), **CC-17.2** (the sitting reads core 0's whole line: rule L and pmu cyc, not a bracket) |
| N4 | the explorer: M6, the declared non-kills, the new logic in the shared header, the cadence in the timed model | **CC-15.4** (M6; the logic in `smp_flip_cells.h`; the barrier invisible to the explorer, said), **CC-15.5** (the cadence in the timed model: Q = 2 ticks a period cannot express C < P/2); the declared kill or non-kill: "post before the clean" and "take of an uncleaned sequence" are SAFETY violations (the display could show a dirty buffer: M6 kills them); "`back` stored before the clean" is NOT a safety violation under L1 (the reservation precedes the clean either way: same reasoning as `MUT_BUSY_LATE`'s stated non-kill, D4.8) and is declared a non-kill, kept in the order of CC-4.3 defensively |
| N5 | `flip: torn` and `flip: refused` | **CC-4.4** (the clean never sits between the stat cell's two sequence stores), **CC-9.3** (the not-started path keeps core 0's clean) |
| N6 | holds that fall due during an atomic clean | **CC-4.4**, **CC-8.3** (released at the clean's end in the model) |
| N7 | B1-HANG | **CC-12.1** (a consequence, not a cure; no hook) |
| N8 | one citation too narrow | **CC-4.3** (ADR-0052 A1 for the clean before the post; ADR-0084 D4.4 for the `back` store) |
| N9 | alternatives | **ADR A-4.D2** (the chunked clean, the trailing clean on core 0's progress, a non-cacheable mapping, the VideoCore, core 3, the DMB); Gate 0's `dependency_and_options.txt` 5 |
| N10 | alignment | **CC-7.4** |

---

## CC-19 What is not known (said, not guessed)

- **U-1** core 2's own clean rate for lines dirtied by core 0 [board figure: `fcmax`]. The model covers 0.4-1.8 ms; above it, REPORTED C-OUT-OF-MODEL.
- **U-2** the yield on core 0 (CC-3.3): whether the 560 us leave core 0 whole or partly come back as snoop or L2 contention [board figure: rule L, pmu cyc; the interval is [0, 1]].
- **U-3** whether a post up to C late still meets the display's latch on every field; the latch is [UNSOURCED] (D4.5 "[unverified]"); the model runs 1.0, 2.0 and 3.2 ms of slack; the sitting sees it as `lrep`-class repeats only through his eyes (`lag_noticed`, `stutter_or_flashing_seen`) and `fskew`.
- **U-4** the clean's linear scaling with bytes: an assumption from one measurement at 672 x 512.
- **U-5** the formal-model reading of the DMB (R-CLEAN-DMB); `dsb ish` as sufficient (not needed).
- **U-6** the PoC assumption (CC-5.6 ii) and the chain's last link (CC-5.6 i): the sitting's streak watch.
- **U-7** R0581's round 3 stopped without code; if a later R0581 round introduces DC ZVA on the framebuffer, CC-5.5's last sentence and the T-TCLEAN enumeration are re-read.
- **U-8** the two open points (CC-17.7).
