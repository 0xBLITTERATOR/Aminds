*The reviewer returned this review as text (it could not write files); the main session committed it verbatim, 2026-11-17.*

```
R0564 "The Disk Menu" - Gate 2, blind Architecture Review of ADR-0086 Amendment A1 (option S) and spec revision 3 delta
================================================================================================================

Model and effort, as observable: Opus 5.5 (claude-opus-5-5), the gate-architecture-review subagent. Configured effort "high"
(~/.claude/settings.json: modelSettings."claude-opus-5-5".effortLevel = "high"; the worktree's .claude/settings.json carries
permissions only, no model pin). The Machine Timing override does not apply (that phase closed 2026-08-24). No fallback observed.

Subject: worktree /home/francesco/aminds-build/r0564-gate3-wt, branch r0564-gate3, commit c5fd218c.
  releases/R0564_Disk_Menu/docs/adr_0086_amendment_a1.md (cited "A1:n")
  releases/R0564_Disk_Menu/specs/disk_menu_rev3_delta.md (cited "Δ:n")
  These are byte-identical to the .txt copies that verify_citations_a1.sh checks (diff empty).
Premise, not re-litigated: Francesco's choice "S: scambio a pannello visibile (Recommended)".

What I ran (all read-only):
  - releases/R0564_Disk_Menu/docs/verify_citations_a1.sh: 78 PASS, 0 FAIL.
  - Disassembly with aarch64-none-elf-objdump 15.2.rel1 of three ELFs:
      base = r0564-tid-base/build-shipped-wb13/aminds_rpi4_boot.elf
             (its kernel8.img sha256 a0c8f9dc... = kernel8-r0559-shipped.img; I confirmed it)
      S3   = r0564-tid-expS3/aminds_rpi4_boot.elf
      ON   = r0564-tid-on/build-shipped-wb13/aminds_rpi4_boot.elf (the ratified form)
    Comparisons: fb_on_line raw words; am_bus_present's row loop; every function, normalised
    (immediates and addresses masked, registers kept).
  - Code read at a2b1e900 and at HEAD (= c04efd0b's src plus the font):
      am_bus.c: the attach, the three on_line sites, the drain
      main.c: g_fb_sink, ks_cut, gov_present_gated, the wiring
      am_fb_rpi4.c: fb_on_line, fb_on_line_c0p, am_fb_rpi4_sink
      guest.c: the Kickstart attach
      am_cores.c, smp_den_worker_main.c
      tests/check_board_hash.sh (12); tests/check_component_observation.sh R16 (g)
      ADR-0044 D2, ADR-0072 D1-D10, ADR-0084 D14.3, ADR-0086 (ratified) in full

1. What is genuinely new
------------------------
(a) A HAL display sink changes its own on_line pointer while it is attached, from inside a callback
    (ks_cut runs in fb_on_frame), between two values saved at wiring. No release has done this before.
    Until now an attached sink's callbacks were fixed from am_fb_rpi4_sink's return until detach.
(b) A function pointer saved at wiring is used to keep a callee "address-taken only", as a code-generation
    protection. The project has no precedent for this.
(c) T-ID is redefined from "two loops equal" to whole-function word identity, plus a layout pin (entry mod 64)
    and a reach pin (no direct branch).
Everything else in A1 restates ratified clauses: D4.1, D4.2, D4.3, D4.6, Acceptance 8-10, and Amends 18, 19, 22, 23a.

2. Priority order (Manifest v2.2 §7.3 as in force: Historical Fidelity, Architectural Correctness, Performance,
   Maintainability, Reproducibility, Development Convenience; scanline determinism above the order)
--------------------------------------------------------------------------------------------------------
- Determinism and Historical Fidelity: untouched.
  - The switch writes no machine word.
  - The panel never reaches the machine, the log or the Oracle.
  - The frame hash folds line->colour, not pixels.
- Architectural Correctness: sound in substance. The bus owns the call site and the platform owns the
  implementation (ADR-0044 D2). But one existing pin no longer sees every writer of the Kickstart sink (C-5),
  and one register row's "what runs in the clock" list becomes stale (C-6).
- Performance:
  - menu closed: 0 per line (better than the ratified form's ~256 tests a field);
  - menu open: +340..375 us a field, added, at the LACE-clear worst case.
  This is a real regression against the ratified "about 0 net". It was disclosed to him, and boot 4 is the guard.
  Its consistency with two ratified rejections must be stated (C-7).
- Maintainability: one line function plus a copy. But the copy re-derives the base's geometry and its
  buffer-index rule (Δ:53-57), a partial second copy of exactly what F was faulted for. T-PANEL must pin it (C-8).
- Reproducibility: T-ID is stronger. Its pass rests partly on LTO's placement, not only on construction (N-2).

3. Boundaries touched
---------------------
§14.2 Layer Responsibility
  Holds. The switch is in am_fb_rpi4.c, the HAL.
  - Nothing in src/machine changes.
  - am_bus.c's three call sites are untouched: :1624, :1730, :1758 at a2b1e900.

§14.3 No Leakage
  Holds.
  - The machine keeps a borrowed const pointer (am_bus.h:551; am_bus.c:873, :902).
  - It learns nothing of the panel.

§14.4 HAL boundary
  Holds. g_fb_sink is `static am_display_sink_t g_fb_sink;` (main.c:830 at a2b1e900, :831 at HEAD). It is:
  - not part of am_machine_t;
  - filled by value from am_fb_rpi4_sink (main.c:4028 base / :4334 HEAD);
  - passed by address to guest_run_kickstart, which attaches it (guest.c:915).
  No detach or re-attach occurs in the Kickstart run: guest.c's detaches at :440 and :563 belong to other stages.
  ADR-0084 D14.3's "no write to any machine object" holds.

§15.6 State Ownership
  Holds for ownership: the panel words and the switched pointer are written by one function, the latch, on core 0.
  But the ownership is not pinned (C-5).

§16.2 Component Isolation
  Holds.
  - Core 1 calls only am_cores_worker_run (smp_den_worker_main.c:13). Its replay names no sink.
  - Core 2 draws nothing (ADR-0084 D1.1, 0084:101).

§16.3 No Hidden Coupling
  TOUCHED. ADR-0072 D8 depends on the Kickstart sink's on_frame staying non-NULL. Without it the marker flag is
  never set and the governor takes a stale parity with no error (0072 D8; mutants P34/P35). R16 (g)(ii) pins
  that dependency by matching main.c's text only (tests/check_component_observation.sh:2690-2693):
      `g_fb_sink.on_frame =` and `g_fb_sink =`
  A1 adds a second path to the same object, `fb->panel_sink->on_line = ...` in am_fb_rpi4.c, which R16 (g)
  cannot see. See C-5.

4. The six questions put to this review
---------------------------------------
4.1 The switch's safety

Every on_line call is on core 0 in every variant (confirmed):

| image | on_line called from | latch point | core |
|---|---|---|---|
| shipped flip-cut | started-cores drain, am_bus.c:1730 | ks_cut, in fb_on_frame (am_fb_rpi4.c:1090 base) | 0 |
| cores, no flip core or flip core not started | the same drain | gov_present_gated (main.c:1458 HEAD), from ks_field after the step's drain, never inside a drain | 0 |
| no cores | single-core drain, :1758 | gov_present_gated | 0 |
| hash images | the same drains | per configuration | 0 |
| probe image | the same drains | as F | 0 |

In the no-cores image the Kickstart image always has a log, so :1624 is unused.
In the probe image the closed function is fb_on_line_c0p (am_fb_rpi4.c:1100 base) and the latch's
switch is A1.4's.

- No caching of on_line across rows.
  - In the S3 build, am_bus_present's row loop reloads bus->display ([x19,#40]) and on_line ([x0]) before
    every blr (0xa1a94..0xa1ab4).
  - Its normalised code is identical to the base's (338 = 338 instructions; diff empty), so the shipped
    drain does the same.
  - The guarantee is C's sequencing on one core, not the code generation: the store in ks_cut is in
    on_frame, which is called between row N's on_line and row N+1's load (N-1).
- The switch never writes NULL, never touches on_frame or ctx, and changes no marker logic. The append
  reads on_frame only (am_bus.c:1552).
- The 23b annotation is sound in substance. ADR-0072 D4 protects "the rows waiting in the log belong to the
  CURRENT sink" (am_bus.c:885-886). Under S the rows after the marker belong to the new presentation unit,
  so delivering them to the new function is the intended semantics, identical to the ratified panel_top_x.
  Its wording is wrong (C-5), and it needs a pin (C-5).
- A1.3's "takes effect at the next row ... the first row after the field marker" (A1:30, :65) is exact only
  for the ks_cut path. In gov_present_gated images it is "the first row the next drain delivers". That is the
  same rule as the ratified latch (C-PRES-MIX's mixed frames included), so it is not a defect. It is a
  precision to make in A1:30.

4.2 The frame hash

- The tap stays fb_on_line's first statement (am_fb_rpi4.c:904-910 base). fb_on_line is not edited, so
  check_board_hash.sh (12) (:333-362) holds unchanged.
- The panel function calls the base first, so every delivered row is folded with the menu open.
- No panel pixel can enter the hash in any case: the hash reads line->colour, not the framebuffer.
- The hash image with the menu (Q9 a) is consistent with this.
- One textual gap: Δ:50 returns on fb == NULL before calling the base. That case is unreachable (ctx is
  &g_fb), but it formally skips the tap (N-4).

4.3 The strengthened T-ID

- Is it decidable? Not as written.
  - Δ:101 (2) "exactly one fb_on_line* symbol" fails on the very build it must pass: the glob matches
    fb_on_line_panel (S3 has fb_on_line.lto_priv.0 at 0x809d0 and fb_on_line_panel at 0x80bd0).
  - A1:89 (c) / Δ:101 (5) "no bl or b whose target is fb_on_line*" is violated by fb_on_line's own loop
    branches. objdump prints them as `b 80b18 <fb_on_line.lto_priv.0+0x148>`, and fb_on_line_panel's
    as `<fb_on_line_panel+0x114>`.
  - A1:88 is spelled like the instrument's FN_RE (tid_compare.py:23), which is right. Δ:101 is not.
  See C-1.
- The data-address exemption is weaker than it says. objdump labels the adrp page with the nearest preceding
  symbol: `adrp x8, 615000 <g_store+0x4740>`, not g_xrgb_lut (option_s_word_diff.txt:3). The instrument keeps
  only that label and masks the add's lo12 wholesale (tid_compare.py:54-73). So "both name the same symbol"
  (A1:85) would also pass a pair re-pointed to another object on a page labelled g_store. Also, "word for
  word" cannot be read from the `--no-show-raw-insn` listing the script uses (check_fb_on_line_identity.sh).
  See C-2.
- Does it guard the F1 risk for fb_on_line? Yes. Whole-function identity plus entry mod 64 is strictly
  stronger than the ratified loop comparison, and the S3 evidence passes it: I confirmed 4 differing words,
  the two adrp/add pairs, at the same address 0x809d0.
- Could a build pass T-ID while the line path changed elsewhere? Yes, and it already happens.
  - In S3, am_bus_present is normalised-identical, but its entry moved from mod 64 = 0 to 48 (mod 16 is still
    0). am_bus_deliver_rows moved from 16 to 0.
  - More important: 38 functions differ normalised between the base and S3. Among them are seven 68000
    handlers on core 0 whose inlining changed:
      handle_dbls: 184 -> 64 instructions, now `bl am_memory_read16` where the base inlined the read;
      handle_clr_w_ix, handle_add_l_pcix_dn, handle_sub_w_pcix_dn, handle_cmpa_w_pcix,
      handle_cmpa_l_pcix: read_address_register calls inlined;
      handle_eori_w_pd: one more call.
  - The ON build shows a different set (handle_adda_w_di, handle_adda_l_di, handle_suba_w_di,
    handle_suba_l_di, handle_eori_w_pd).
  - So adding the menu moves LTO's decisions in unedited CPU code whatever the panel's form. This is the F1
    class (a heuristic nothing behavioural sees), and T-ID cannot see it. A1's "The closed path's only
    addition is one store a presentation unit" (A1:142) is therefore an overclaim. See C-3 and C-4.

4.4 The cost

- Arithmetic checked against docs/gate0/panel_cost_out.txt (:9 and :21 cited by A1; :1, :20 also read).
  - 1,280 stores x 3.11-3.43 = 3,981-4,390 cycles a covered line.
  - x 128 lines = 509,440-561,792 cycles = 339.6-374.5 us at 1.5 GHz.
  - The field headroom at the S1 peak is 3,216 x 312 = 1,003,392 cycles (669 us), so the share is
    50.8-56.0 %.
  - The excess over the per-line headroom is 764-1,173 cycles.
  - All correct (A1:41-42).
- These are LACE-clear figures. Under LACE the cost is about half a line (N-7).
- Not stated: the open's own field and the first change's field carry the copy plus a whole render. At x2
  that is 340-375 us + 340-375 us = 680-750 us, which reaches or exceeds the S1 peak's ~670 us field
  headroom. Rule L's 2,454 us margin (:20) absorbs a few such fields, but the sum belongs in A1-2 (C-7).
- R-DM-COST restated (A1:107) is consistent.
- Question A1-2 (A1:153-155) is well posed and genuinely his: rule L is his ("R0558: L1 c0, L2 5"), and Q4 (a)
  is his. It should also tell him what a boot-4 failure under (a) leads to: Gate 1, where F (about 0 net
  open, recorded at A1:126-130) is the evident candidate (C-7).

4.5 The Amends rows and the probe image

- Row 18 withdrawn: correct. A2's sentence stands. The applied note at 0058:712 is re-annotated as withdrawn,
  dated, as A1.9's header says.
- Rows 19, 22 and 23a rewritten: correct. The notes exist at 0058:1205, 0081:146 and 0084:311.
- Row 23b (new): see C-5 for the wording and the missing pin.
- Missing rows:
  - ADR-0072 D8 / R16 (g) (C-5);
  - R-PRES-FULL in SIMD_PATHS_MILESTONE_STATE.md:141, and ADR-0084 D14.3's first sentence (0084:309), which
    list "only fb_on_line, fb_on_frame ... and the audio sink run inside the clock". An inline drain
    (E-PRES-FULL) now runs fb_on_line_panel with its copy inside the clock (C-6);
  - ADR-0086's own Consequences "Core 0" bullet (0086:317), boot 2's failure column (0086:358) and
    R-DM-SINGLEBUF (0086:372), all now stale (C-3, C-4, C-10).
- Probe handling (A1.4, A1:68-73): sound, and better than options.txt's plan. There the probe's saved pointer
  was fb_on_line_c0p, which gave two brackets with the menu open. A1.4 gives one bracket per line in both
  states, with the copy inside the open one, which is what boot 4's comparison needs. Δ:64 and Δ:71 agree
  with it.

4.6 The spec delta

Consistent with A1 except for:
- T-ID rows (2) and (5): C-1;
- the data-word rule: C-2;
- T-PANEL's missing buffer and count assertions: C-8;
- the member count: C-9;
- boot 2's failure text: C-4.
It is complete for Gate 3 once these are fixed. The "not part of the delta" list (Δ:132-144) is correctly
kept out.

5. Does A1 require a new ADR? (Manifest §7.5)
---------------------------------------------
No. A1 changes where ADR-0086 D4 composes the panel, for the same feature, under the same latch, inside the
same layer. The project's practice for that is an amendment of the deciding ADR: ADR-0036 A3/A4, ADR-0058
A2-A4 and ADR-0081 A1 each revised their own decision after Gate 3 evidence. The new surface is a HAL sink
switching its own callback, and it touches the contracts of ADR-0072 and ADR-0084. Annotations in those ADRs
carry it, as ADR-0086 already does for seven ADRs. A separate ADR would leave ADR-0086 D4 half-superseded.
The count of new ADRs is therefore 0, with A1 as an amendment.

6. Findings
-----------
BLOCKING: none.

CONDITIONS

C-1  T-ID's symbol and reach predicates must be decidable and must pass the build they are meant to pass
     (A1:88-89; Δ:101 (2), (5)).
     Fix:
     - (b)/(2): "exactly one symbol whose name matches ^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$" (the instrument's
       FN_RE, tid_compare.py:23).
     - (c)/(5): "no bl and no b, in any function other than fb_on_line itself, whose target address is
       fb_on_line's entry (offset 0); fb_on_line's internal branches and fb_on_line_panel's are not
       matched".
     - --selftest also fails: a clone symbol (fb_on_line.isra.0 or fb_on_line.cold beside it); a `b` to the
       entry from another function. It passes a listing whose only matches are internal branches.

C-2  The data-address exemption must be exact (A1:85; Δ:101 (3); tid_compare.py:54-73).
     Fix:
     - Read raw words (objdump -d without --no-show-raw-insn).
     - For each adrp + add/ldr/str pair on the same register, compute page + lo12 and map it through the
       ELF's symbol table (nm) to symbol+offset. Both builds must give the same symbol+offset (g_xrgb_lut+0
       in S3).
     - Every other word must be equal raw.
     - --selftest also fails a pair re-pointed to another .bss symbol.

C-3  Remove the core-0 overclaim (A1:142; also the "construction" sentence at A1:151).
     Fix:
     - Restate as: "fb_on_line is the shipped one (T-ID). The rest of core 0's code is not guarded by T-ID:
       in every menu build measured, LTO changed inlining in unedited functions (S3: seven 68000 handlers,
       e.g. handle_dbls 184 -> 64 instructions; ON: four others). Boot 2's rule L and R0559's
       check_audio_loop_split.sh (in ctest, CMakeLists.txt:4067, built with the option ON by default) are
       the guards."
     - Commit the comparison (base vs S3 and ON, every function, normalised; am_bus_present and
       am_bus_deliver_rows entries mod 16/64) as evidence under docs/gate3/tid/. Evidence, not a gate.

C-4  Restate boot 2's failure rule (0086:358; Δ:112-114). "The closed path costs more than one test a line"
     no longer describes A1.
     Fix: "a window below -5,000 us with the menu closed, T-ID having passed: the cost is outside fb_on_line
     (C-3's code generation of unedited functions); back to Gate 1 with the comparison of C-3". Add it as an
     A1 item that replaces the column, and to Δ §11.

C-5  Pin the new writer of the Kickstart sink and correct 23b's wording (A1:117; A1:64; Δ:77;
     check_component_observation.sh:2690-2693).
     Fix:
     - Amends row 23b: replace "the sink object ... untouched" with "the sink's address, its ctx and its
       on_frame are untouched; only its on_line member is written".
     - New row 23c, annotating ADR-0072 D8 and R16 (g): "the Kickstart sink's on_line is written only by
       am_fb_rpi4_panel_latch, to panel_line_open or panel_line_closed; its on_frame and ctx are written only
       by am_fb_rpi4_sink's return".
     - Δ §10.3 gains an R16 (g)(iii) rule in tests/check_component_observation.sh, mutation-tested like
       R16's others: a write of panel_sink->on_frame; a second writer of ->on_line; a write of a third value.

C-6  Bring R-PRES-FULL and ADR-0084 D14.3's "what runs in the clock" up to date (0084:309;
     SIMD_PATHS_MILESTONE_STATE.md:141).
     Fix: a new Amends row: "an inline drain (E-PRES-FULL) also runs fb_on_line_panel (and _c0p in probe
     images) with the menu open, its copy included; nothing else is added".

C-7  Make A1 consistent with ADR-0086's own rejections, and inform A1-2 (A1:57; A1:122-138; A1:153-155;
     0086:141, :288, :290).
     The ratified ADR rejected:
     - the blended panel for "4.1-9.4 k cycles a line ... against 3,216 cycles a line of headroom". S's
       +3,980-4,389 lies in that band.
     - the publication burst for 340-375 us a field. S's per-field total is the same.
     Fix:
     - A1.2 and the Alternatives state that both rejections stand on placement (the burst is on the field
       boundary's critical path, flip images only) and on the upper range (the blend reaches 9.4 k), no
       longer on per-field cost.
     - A1.5 and A1-2 state the open's worst field: copy plus whole render at x2, 680-750 us, against the S1
       peak's ~670 us.
     - A1-2 states that a boot-4 failure under (a) returns to Gate 1, where F (about 0 net open) is the
       recorded alternative.

C-8  T-PANEL must pin what the copy re-derives (Δ:55-57; Δ:99).
     Fix: add to T-PANEL's open case, in each of the three builds:
     - the panel bytes land in the buffer the base drew into (started mode: fc.d; not started,
       double-buffered: back_parity's half; single-buffered: 0), and no other buffer changes;
     - fc_rows_after_marker[fc.d] increases by exactly 1 per window row, menu open or closed.

C-9  The member count disagrees (A1:120 "plus two pointers" vs four [wiring] members, Δ:38-41, :93).
     Fix: A1.10 says four pointers (panel_sink, panel_line_closed, panel_line_open, panel_base), or the spec
     drops two.

C-10 Restate R-DM-SINGLEBUF (0086:372; A1:66).
     Under S, on a single-buffered grant, each covered row holds Denise's pixels between the base's stores
     and the copy, every field. Scan-out can show them (a speckle inside the panel), not only "a panel change
     half drawn".
     Fix: add that sentence to the row's "what". Flip images are unaffected: D is never shown (ADR-0084
     D4.3), and in the not-started double-buffered mode the back half is not shown.

NOTES

N-1  A1:30 attributes the program order to the generated code. The reason is C's sequencing on one core (the
     store is in on_frame, a call between two rows' loads). The disassembly corroborates it. Say so. Also say
     that in gov_present_gated images "next row" means the next drain's first row (4.1).
N-2  "A construction rather than a compiler's decision" (A1:151) holds for the reach, not for the layout.
     The entry mod 64 rests on LTO partition placement: fb_on_line follows only the boot code and
     uart0_putc.constprop.0, and the symbol changed from local `t fb_on_line` (base) to global
     `T fb_on_line.lto_priv.0` (S3, ON), so the partitioning moved. T-ID (b) catches a move. Suggested
     wording: "a construction for the reach, a check for the layout".
N-3  The evidence's form is not the prescribed form.
     - S3: `g_fb.panel_base_line = g_fb_sink.on_line` in main.c; the latch names fb_on_line_panel by name;
       two members (option_s_prototype_patches.txt:189-221).
     - A1/Δ: four members, `fb->panel_base = fb_on_line` inside am_fb_rpi4_panel_attach (Δ:71).
     The intent is the same and the proof is T-ID on the real build (A1.7 (d)). Gate 3 should run T-ID as
     soon as the switch is coded.
N-4  Δ:50's `if (fb == NULL) return;` precedes the base call. It is unreachable (the sink's ctx is &g_fb), but
     it formally skips the hash tap. Either state that it is unreachable, or let T-HASH's "by construction"
     exclude it.
N-5  ADR-0044 D2 needs no annotation ("The bus owns the call site; the platform owns the implementation").
     options.txt section 1 suggested one. A1 should say why none is made.
N-6  The CMake option's help text (src/hal/rpi4/CMakeLists.txt:326) still says "the per-line test". Update it
     at Gate 3.
N-7  A1.5's figures are LACE clear. Under LACE the per-line copy is one row (about half). State it.
N-8  Question A1-1 (b) is a fair offer. The evidence (S2: 88 words with noinline; S passes only through an
     inlined private copy) argues for (a), as A1 says.
N-9  verify_citations_a1.sh: 78 PASS, 0 FAIL. Every code citation I checked by hand matches a2b1e900:
     main.c:830, :4028, :4050, :2081-2087, :2097-2098, :1436, :1446, :1453;
     am_fb_rpi4.c:429, :908, :1015, :1036, :1044-1049, :1090, :1096-1102;
     am_bus.c:873, :886, :902, :1624, :1730, :1758; smp_den_worker_main.c:13.

7. Verdict (a recommendation for Francesco's approval, not a gate-pass)
------------------------------------------------------------------------
PASS WITH CONDITIONS: C-1 to C-10.

- None needs a redesign. Each is a precise text or test change in A1 or the spec delta.
- A1 states option S correctly. It is consistent with ADR-0086 except where C-3, C-4, C-7, C-9 and C-10 apply.
- The evidence carries every claim except:
  - T-ID's decidability (C-1, C-2);
  - the core-0 overclaim, which my disassembly contradicts (C-3).
- The switch is safe: core 0 only, program-ordered, a HAL object, no machine object written.
- No new ADR is required (section 5).
- Nothing sends the release back to Gate 0. Gate 1 (spec revision 3) takes C-1, C-2, C-4, C-8 and C-9.
- The decision on Questions A1-1 and A1-2 is Francesco's alone.
```
