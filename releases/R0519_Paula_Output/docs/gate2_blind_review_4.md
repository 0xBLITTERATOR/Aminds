# ADR-0067 revision 4 — blind Gate 2, attempt 4

Reviewer: the `gate-architecture-review` subagent (frontmatter `model: opus`,
Opus 5.5; it reports effort `high`, read from the user-level settings file's
per-model entry; no fallback observed), blind, 2026-10-03, against revision
4, its release document and spec, attempts 1–3 and their dispositions, the
register row R-DN7, the Manifest, the Roadmap, ADR-0045/0046/0054/0063/0066,
R0518's spec and the code. Summarised faithfully below with every finding,
its evidence and its fix, followed by the dispositions. (The harness marked
the reviewer's output because it named the user settings file; it contained
no instruction, only the reviewer's statement of the effort level it read.)

---

**Verdict: FAIL.** Three citations do not carry their claims (Manifest §6.4 and the 2026-09-06 ruling), each a one-line fix. The engineering in revision 4 is sound: every sample is bit-identical to the Reference's and delivered within the same step boundary on every path asked about. Fix findings 1–3, apply conditions 4–8, and the review expects PASS WITH CONDITIONS.

**What is genuinely new:** a second consumer of the per-line record with no machine-visible output; the open record's prefix processed at the barrier; the sink call moved from the per-clock tap to a ring delivery; the filter state's owner changed. A new ADR is required (§7.5, §6.3, §14.4); ADR-0067 is it.

**Dispositions of attempts 1–3:** applied, except: attempt 1's R-PA2 sweep still incomplete (note 11); attempt 2's Gates row 1 still says "now at revision 3" (note 14); attempt 3 finding 2 applied incorrectly (finding 2); attempt 3 note 12 only partly (finding 5).

**Answers.** (1) Bit-identical, same step boundary, on every path: arithmetic (`am_bus.c:240–263` after `:108`, `:154–160`, `:189–193`; clamp `am_chipset.c:7740–7745`; filter `:7662–7710`; state `am_chipset.h:2881–2882` zeroed only by `am_chipset_reset`, `am_chipset.c:691–695`, whose only callers are `am_machine.c:179` and `:521`, both preceded by RESET entries at `:173`, `:520`); wrap step (`refexport.c:145`, `:313–336`; `am_machine.c:901–908`); k-line step (`am_bus.c:98–105`); RESET instruction; machine reset (clocks 1–20, no tap); attach/detach (`am_bus.c:259`); no sink (A1.D1, `0045:272–274`); deferred schedule; error paths disclosed. (2) Capacities proven: 4 taps, `k_timing_reset` 132 CPU clocks (`am_cpu.c:1302`) so ≤ 4 RESET entries, + 1 = 9 against 16; the TAP check is new code after `:240`; `den_record_overflow` (`am_chipset.h:2755`) has no reset line in `am_chipset_reset` (`am_chipset.c:372ff`); ring split correct, `ring_overflow` Paula-owned, 8 slots cover host and deferred, 4 × (queue + 1) holds on cores; the reset-only list persistent per ADR-0066 D6 (`0066:127`), bounded, R-PA3. (3) Hash order deterministic (serial; reset-only digests, Denise's then Paula's per record; Denise's digest; Paula's digest; mask), the digest bus-computed at close, cursor excluded; two byte-level gaps (note 9). (4) All fifteen §Amends clauses match their texts (`0046:82–103`, `:210–235`; `0045:85–120`, `:264–271`, `:331–341`; `0063:36`, `:58–59`, `:83`, `:100`, `:124`, `:135`, `:203`; `0066:101`, `:127`); two quotations inexact (note 15); changes missing (findings 4, 5). (5) Three blocking citations; no Manifest conflict with §17.6 (`Manifest:2034`) or §17.3's process list; the cores waits need an argument (finding 5); ownership correct.

## Findings

**1. BLOCKING (§6.4):** "append-only during the line and read-only after its close (ADR-0063 D2)" (ADR-0067:71–72). ADR-0063 D2 (`0063:95`) says "read-only after the **barrier**"; immutability from the close is ADR-0066 D2 (`0066:75`) and ADR-0066's amendment of ADR-0063 D1 (3) (`0066:147`, "immutable from then on"; inline at `0063:36`). Fix: "append-only during the line (ADR-0063 D2) and read-only from its close (ADR-0066 D2; ADR-0063 D1 (3) as amended by ADR-0066)".

**2. BLOCKING (§6.4):** the release document attributes line 296 to "§9B *Scanline Skeleton*"; line 296 is under §9B *Independent Components* (heading at `Roadmap:294`); *Scanline Skeleton* runs 288–292. Fix: cite §9B *Independent Components*, line 296, or quote line 290.

**3. BLOCKING (§6.4):** "The board image's size and offset assertions are re-measured (ADR-0054 D5)" (ADR-0067:286–287). ADR-0054 D5 (`0054:616–619`) carries only `sizeof(am_machine_t)` "recorded at Gate 3 and asserted at all three sites"; nothing on offsets or the board image; the offset assertions are `src/hal/rpi4/main.c:224–232`, their rationale ADR-0045 A1.D4 (`0045:335–338`), whose 364/384 are stale against 276ff. Fix: cite ADR-0054 D5 for the `sizeof` (`main.c:197`) and `main.c:224–232` for the offsets, or state the re-measurement uncited.

**4. CONDITION (§6.3, §11.1): §Amends incomplete.** (a) R0518's finalised spec §1 (`am_bus_t`'s contents), §2 (the hash order, `denise_process.md:56–60`), §8 (`am_bus_den_defer`'s signature, the reset-only list) — ADR-0066 declared R0517's spec sections superseded (`0066:158`); (b) ADR-0066 D1's by-name list of bus-side record state (`0066:53`); (c) ADR-0046 D2's A1 annotation, "the tap's code block now also ADVANCES … the low-pass filter's own state, in `am_chipset_t`" (`0046:111–117`); (d) ADR-0063 Consequences, "the audio sink become[s] processes" (`0063:181`); (e) ADR-0045 A1.D4's "declared LAST in the struct, and the position is a decision" (`0045:335`). Fix: add (a)–(e).

**5. CONDITION (§17.3, §13.5, ADR-0063 D5):** the cores waits at (iii) and (iv) are said to be "declared in §Amends against ADR-0063 D1 (1)" (ADR-0067:176–178) but the entry (`:233–235`) covers only (ii); attach, detach and `am_machine_reset` occur at arbitrary step boundaries inside a line, while ADR-0063 D5 (`0063:134`) and the Manifest (`:1536`, `:1977`) say no cross-core wait inside a line. Fix: restrict them on cores to the barrier's step boundary, or argue why a platform control call between steps is not an in-line wait and amend ADR-0063 D5; correct D5's sentence either way.

**6. CONDITION:** D3 (iv)'s board premise (ADR-0067:115–118, /KBRST "from inside `on_frame`") contradicts the code: the board takes /KBRST in `ks_field` (`main.c:2390–2423`), the guest loop's `on_field`, called between steps after `am_machine_step` returns (`guest.c:828–853`; wired at `main.c:3404–3407`); the display sink's `on_frame` is empty (`am_fb_rpi4.c:732–735`). The premise comes from ratified ADR-0066 D1 (`0066:61`) and R-DN4 (`0066:211`). Result unaffected. Fix: rewrite from the code; a register note for R0520 that ADR-0066's premise is wrong.

**7. CONDITION (§28.3):** the R-DN7 correction rides in R0519; §28.3's last sentence (`Manifest:2744–2745`) admits such corrections into an active release only if explicitly approved; ADR-0067 asks only to ratify D1–D6 and the Amends. Fix: an explicit line for Francesco — approve including the correction in R0519, or open its own release serialised before R0519's Gate 3.

**8. CONDITION:** the exporter closes `s->audio` (`refexport.c:361`) and then detaches the sink (`:362`); under D3 (iii) the detach delivers an unprocessed prefix, which exists after a failed `am_machine_line` (`:313` break) or a failed hpos-0 clock; `on_sample_raw` tests only `s->audio != NULL` (`:162–163`) and writes to the closed `FILE` — undefined behaviour on exactly the ERROR run. Fix: add to R-PA2's sweep; detach before `fclose`, or set `s->audio = NULL`.

**9. NOTE:** the digest's bytes: the width of `n`; whether "zero for a RESET entry" covers `outsample` as well as `vol`; spec §1 lacks the order.

**10. NOTE:** D4 names `am_machine_reset` as a site of the reset-only list's overflow; the list fills only when `am_machine_line` pops (`am_machine.c:940–944`); `am_machine_reset` never appends. Fix: name the site or drop it.

**11. NOTE:** R-PA2 misses `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` (reads `m.timing.cck` in `on_sample`, `:50–66`, stamps shift by up to a line) and `releases/R0459_.../valk_host_check.c` (samples later, unchanged); state R-DN2's other half: shared suites under `tests/machine` are amended in place.

**12. NOTE:** harnesses calling `am_chipset_reset` directly (`test_audio_output.c:446`, `test_audio_quiescence.c:1081`, `test_audio_dma.c:2001`) no longer zero the filter; the A1.D4 replacement "wherever `am_chipset_reset` runs" should name the machine's two sites (`am_machine.c:173–179`, `:520–521`).

**13. NOTE:** R-PA1 and R-PA3 not yet in the register; R-PA3's owner "R0519" lapses at its freeze, name the milestone; pre-existing: R-DN1 and R-DN4 absent from the register.

**14. NOTE:** release document: Gates row 1 "now at revision 3" (line 63); "D6/C7" (line 52) should be "ADR-0046 D6 (R0438 condition C7)"; the Gate 0 finding (lines 30–32) cites ADR-0045 A1 for the two reset paths, which A1.D4 does not name — add ADR-0063 D2 (c) (`0063:99`).

**15. NOTE:** §Amends' ADR-0046 D2 quotation drops "(`AM_OK`)" and "timing->" without an ellipsis (`0046:84–86`); the D6 quotation paraphrases "appears in `src/machine/*.c` only in `am_bus.c`" (`0046:223–224`). Fix: verbatim, or no quotation marks.

**16. NOTE:** spec §1 lists `am_bus_deliver_samples` as an `am_bus_t` member; it is a function.

R-DN7's row is accurate (`am_machine.c:886`, `:940–950`). Nothing sends the release back to Gate 0. To re-attempt: repair 1–3, apply 4–8, and verify every citation against its source mechanically before the next blind review. The one decision for Francesco: fold the R-DN7 correction into R0519, or a separate release.

---

## Dispositions (applied in revision 5)

| # | disposition |
|---|---|
| 1 | Accepted; applied as "read-only from its close (ADR-0066 §Amends, D1 (3): \"immutable from then on\"; ADR-0066 §Amends: \"Record N cannot change after its close\")", after the citation check found the proposed wording carried only part of the claim (review 5, note 16) |
| 2 | Accepted: line 290 of §9B *Scanline Skeleton* quoted |
| 3 | Accepted: ADR-0054 D5 cited for the `sizeof` assertion only; the offsets cited to `src/hal/rpi4/main.c` |
| 4 | Accepted: (a)–(e) added to §Amends |
| 5 | Accepted, first option: on cores, attach, detach and a machine reset are accepted only at a barrier's step boundary, so (iii) and (iv) coincide with (ii); D5 corrected |
| 6 | Accepted: D3 (iv) rewritten from the code; register note **R-DN8** for R0520 (ADR-0066 D1's and R-DN4's /KBRST premise is wrong) |
| 7 | Accepted: an explicit decision line for Francesco (§28.3's approval for including R-DN7's correction in R0519), with the recommendation and the alternative |
| 8 | Accepted: in R-PA2 |
| 9–16 | Accepted as worded; R-PA1, R-PA3, R-DN1 and R-DN4 entered in the register; R-PA3's owner the Scanline Skeleton milestone |

Before attempt 5, every citation in the ADR, the release document and the spec was checked against its source (the reviewer's last instruction).
