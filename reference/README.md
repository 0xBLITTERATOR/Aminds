# The Frozen Reference (Manifest §2.3.1–2.3.2)

**Named commit: `8aa205e5`** — the machine tree (`src/machine`) and its
headers (`include/aminds`) as frozen by R0506 on 2026-10-01, the last
commit that touched either. **This directory is that commit's copy of both,
plus the corrections listed below, in file-name order, and nothing else**
(Manifest §2.3.2's "copy at the named commit" is read as the named commit
plus its corrections — Francesco, R0530, ADR-0023 Amendment A1, 2026-10-06).
The base was taken by R0511 with `git show 8aa205e5:<path>`;
`MANIFEST.sha256` lists every file's hash and every correction's, and
`tests/check_reference_frozen.sh` fails `verify` if a byte here ever
differs from the manifest, if the correction list below differs from
`corrections/`, or if `reference/src` and `reference/include` differ from
the named commit with every patch applied strictly.

It builds as its own target, `aminds_reference` (root `CMakeLists.txt`),
with the same sources and flags as the machine library had at that commit.
The golden-output exporter (`tools/refexport`) links against it, so the
golden output in `golden/` is the Reference's by construction.

## Corrections

One entry per patch in `corrections/`, in the order they apply. The script
requires this list to equal the directory exactly: the same file names, the
same sha256 values, none missing, none extra.

| patch | sha256 | release | tag |
|---|---|---|---|
| `corrections/R0530_level_latch.patch` | `f2baed22fe0abe1aaff01cb4c684766cf135f3b0908634099f10ecdbd9a3f655` | R0530 (ADR-0023 Amendment A1: PORTS/EXTER follow the level of the CIA /IRQ lines; two files, `src/machine/am_chipset.c` and `include/aminds/am_chipset.h`) | `frozen-reference-r0530` |
| `corrections/R0531_last_sector.patch` | `aa855b409326292868143fb2a74fe7fd5fb89d7991c93bc269fa921cde9ab06c` | R0531 (ADR-0061 Amendment A2: a saturated write run covers every position, so the last sector of a 6,815-word write is applied; one file, `src/machine/am_drive.c`, `span_inside_run`'s first clause) | `frozen-reference-r0531` |
| `corrections/R0549_blitter_idle.patch` | `960cbd5d7949f80d2cf7819f7dbcf563167cd3658123cd4fe707e565624d3586` | R0549 (ADR-0036 Amendment A3, decisions of Francesco 2026-11-01: a blitter slot claims the bus only if a word moves in it - an idle template entry or a D entry with nothing pending leaves it to the 68000, at BLTPRI 0 and 1; a LINE pixel's fourth slot always claims, C-BL24; one file, `src/machine/am_chipset.c`, `blt_tick`'s tail and three comment annotations; cut against the named commit plus R0530 and R0531, so its line numbers are exact for the sequential application and it applies to the named commit alone with an offset) | `frozen-reference-r0549` |
| `corrections/R0551_scroll_delayed_load.patch` | `f827ead56927485bcefeefd70441ca4132d8ad75035d78c4420c1c4e5d08debb` | R0551 (ADR-0037 Amendment A1, ratified by Francesco 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì": BPLCON1's scroll is a delayed load - a BPL1DAT landing queues a pending word that loads 6 + 2*d periods after it, a delay change moves pending loads and never a pixel already shown, C-DN11/C-DN12; two files, `src/machine/am_chipset.c` (`den_load_words`, `den_shift_cck`, the self-test oracle, the quiescence predicate, the reset) and `include/aminds/am_chipset.h` (`am_den_dl_t`, the new last member `den_dl`; `den_hist` kept unwritten, R-DNHIST-REF); cut against the named commit plus R0530, R0531 and R0549, so its line numbers are exact for the sequential application and it applies to the named commit alone with an offset) | `frozen-reference-r0551` |
| `corrections/R0556_spooky_pictures.patch` | `7f06f2bcbb67183424bf877afab53fd5aa4b6b2fc264541ff6344e9ba1cbdfa9` | R0556 (ADR-0036 Amendment A4 and ADR-0026/ADR-0037 Amendments A2, ratified by Francesco 2026-11-08, "R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»"; one patch for the release, his R4 a: C-BL21 re-decided - in LINE mode pixel 0 at BLTDPT and, after every pixel, D := C (`blt_line_pixel`'s end; the D moves kept as dead stores with a comment, R3 a); CC-14 and C-DN3 re-decided - lores BPU = 7 fetches as BPU = 4 (`bpl_tick`, `am_ep_bpl_class`) and is decoded as six planes, EHB admitted (`den_cpath`, the `shown` mask and the two self-test copies); one file, `src/machine/am_chipset.c`, 12 hunks; cut against the named commit plus R0530, R0531, R0549 and R0551, so its line numbers are exact for the sequential application; two of its hunks change lines R0551 introduced, so unlike R0549's and R0551's it does not apply to the named commit alone) | `frozen-reference-r0556` |
| `corrections/R0557_sprite_control_line.patch` | `e58ffb3a45cf45228ff6d7f863f30fb082cfdd7027ee9b3805cd545e9ab5f90d` | R0557 (ADR-0028 Amendment A1, ratified by Francesco 2026-11-10, "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b": CC-21 re-decided - a field's first sprite control fetch is on line 25 on PAL and line 20 on NTSC, the end of the pointer-update interval of node0169, and the engine does nothing on the lines before it; one early return in `spr_tick` and the constants `AM_CHIPSET_SPR_CTRL_LINE_PAL` and `AM_CHIPSET_SPR_CTRL_LINE_NTSC`, with the comment sweep; one file, `src/machine/am_chipset.c`, 7 hunks; cut against the named commit plus R0530, R0531, R0549, R0551 and R0556, so its line numbers are exact for the sequential application) | `frozen-reference-r0557` |
| `corrections/R0563_register_write_latency.patch` | `6411b260a8b6c8cb825f1acb2d286aafc1be359076085d6aad5eca7ed77bbbf8` | R0563 (ADR-0023 Amendment A2, ratified by Francesco 2026-11-18, "ratifico, tutte a (Recommended)": R1 a, R3 a, R4 a, R6 a, R7 a: H-7 re-decided for the register-write path, convention CC-41 - a rise or fall of the interrupt level caused by a custom-register write (INTREQ, INTENA, the direct-mode AUDxDAT entry; the CPU or the Copper writing) is hidden from every 68000 sample earlier than the write's CCK + 3, the sample being the request CCK of the CPU's last bus cycle (UM Figure 5-11); chipset events keep H-7's boundary sample; a stopped CPU samples at the poll's own CCK; overlapping writes merge, a window retired only by a poll. New state: seven chipset fields appended after `den_dl` (`ipl_clock`, `ipl_hold_until`, `ipl_poll_cck`, two mask/old pairs) and two bus fields after `external_ipl` (`cpu_req_cck`, `cpu_req_end`); new functions `am_chipset_ipl_at` and `am_chipset_ipl_polled`, the constant `AM_CHIPSET_IPL_WRITE_LATENCY_CCK`, and the H-7 comment sweep; six files, `src/machine/am_chipset.c`, `am_bus.c`, `am_machine.c`, `include/aminds/am_chipset.h`, `am_bus.h`, `am_machine.h`, 22 hunks; cut against the named commit plus R0530, R0531, R0549, R0551, R0556 and R0557, so its line numbers are exact for the sequential application; two of its hunks change lines R0530 and R0551 introduced (the PORTS/EXTER re-assert, `den_dl`), so like R0556's it does not apply to the named commit alone) | `frozen-reference-r0563` |
| `corrections/R0565_games_corrections.patch` | `c4b45fe897af9955323fcd03e03308c4bf22bc30145e213f99c441f7c2feb7cf` | R0565 (ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 / ADR-0025 A1, RATIFIED by Francesco 2026-11-22, "ok ratifico a priori tutto quello che avrai da richiedermi al punto 2", within his Q1-Q11, and his answers of 2026-11-22 to the five points outside it, as received (E-1 "a: solo questa istruzione (Recommended)"; G4 "a: solo l'accensione (Recommended)"; CC-45, the C-IL7 line-312 case and CC-48 (1) "a: tutte raccomandate (Recommended)"); seven corrections in one patch, his Q1 a): the WORDSYNC gate closed by the starting write (CC-42); CIA serial output, 16 Timer A underflows to SP (CC-43/44/45); chip RAM repeated to $1FFFFF (CC-46); the hires unit at a clamped DDFSTOP of $D8 (node0072); the Address Error's stacked PC (CC-47); the trace exception (ADR-0087, CC-48); VPOSW bit 15 writes LOF, a non-interlaced wrap keeps it (C-IL3, C-IL7). New state: am_cia_t sdr_out_left / sdr_out_pending, am_cpu_t cur_opcode / trace_pending. Thirteen files, 53 hunks; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557 and R0563, so its line numbers are exact for the sequential application | `frozen-reference-r0565` |
| `corrections/R0580_right_edge.patch` | `1cbafd8853f6266689b74e2b5c2171ac0144471a0c39ce37067acb6e627d715f` | R0580 (ADR-0037 Amendment A3, ADR-0038 Amendment A1, ADR-0054 Amendment A2, the ADR-0039 and ADR-0066 annotations, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; the picture line's gate by his answer to B1, "a: come gli emulatori (Recommended)": Denise's display window becomes a flip-flop on her horizontal counter c, 2..455, derived per period (454 + (q >= 2) at hpos 0, p elsewhere), set at c == HSTART and cleared at c == HSTOP (C-DN13), so HSTOP 454/455 close in the next row's first colour clock and HSTOP 456..511 never close, and the reset window DIWSTRT = DIWSTOP = 0 is closed; the periods of row v+1 below AM_DEN_PICTURE_END_P = 15 take line v's vertical state latched at its last colour clock (C-DN14); the picture line's gate, cleared at the first period whose p equals AM_DEN_PICTURE_END_P and set by every BPL1DAT load and by the HSTART match, in_window = vert && flip-flop && gate (C-DN16); sprites matched on c (C-DS, ADR-0038 A1); the quiet run advances the state by at most three events in closed form. New state: four bytes appended last in am_chipset_t (`den_hdiw`, `den_vlast`, `den_vprev`, `den_pgate`), reset to 0; the constant `AM_DEN_PICTURE_END_P`. Two files, `src/machine/am_chipset.c` (12 hunks) and `include/aminds/am_chipset.h` (2 hunks), 14 hunks; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557, R0563 and R0565, so its line numbers are exact for the sequential application; like R0556's, R0563's and R0565's it is not required to apply to the named commit alone. The section 2.3.1 reading: hypothesis-grade evidence (WinUAE and vAmiga) adopted by his decision, with the sourced half (blanking ends the picture line, node004C); no hardware observation (specs/right_edge.txt RE-12.7) | `frozen-reference-r0580` |
| `corrections/R0584_games_campaign_corrections.patch` | `c4af08916e5e2d42bc9be9adba67c8cac431ec543ab991d2610be8815add217c` | R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4, RATIFIED by Francesco 2026-12-10, "a: ratifico A4 (Recommended)" (motor), "a: approvo, con la lettura (Recommended)" and "a: come oggi, due righe (Recommended)" (CIA mirrors and corners), "a: ratifico A4 (Recommended)" (port 1), "a: bersagli CMake dedicati (Recommended)" (the benches); one patch for the release, his Q6 a "a: sì, una, come R0565 (Recommended)"): the motor latch takes MTR\* low in the previous pin state or the new one (C-DM11'); the CIA windows repeat across $A00000-$BFFFFF by A13/A12 (node014B; CC-49, the corners A13 = A12 as before, R-CIA-CORNER-00/-11); the player-2 pointing model of R0578 under the same macro AM_CORES_USB_PAD2 (default build unchanged). No new state. Five files, 16 hunks; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565 and R0580 | `frozen-reference-r0584` |
| `corrections/R0585_copper_skip_halt.patch` | `000e7d4a0b5324cd457093055d9b52599b97b6e276e10ea92daecba8367dbd53` | R0585 (ADR-0027 Amendment A2, CC-50, RATIFIED by Francesco 2026-12-10, "a: ratifico A2 (Recommended)" (the rule) and "a: accetto, undicesima patch (Recommended)" (the Reference, read under Manifest 2.3.1 as the admitted class: original software that runs, Rainbow Islands; the primary ground truth is silent); one patch for the release, his Gate 0 Q5 a "a: undicesima patch (Recommended)"): a taken SKIP does not step over a MOVE whose destination `cop_move_allowed` refuses; the MOVE is fetched (its two slots are spent) and refused, and the Copper halts (CC-18', R0458). No new state. One file, `src/machine/am_chipset.c`, one hunk; cut against the named commit plus R0530, R0531, R0549, R0551, R0556, R0557, R0563, R0565, R0580 and R0584 | `frozen-reference-r0585` |

The tag `frozen-reference` stays at `8aa205e5`, the Reference as measured
by R0508–R0512 before the correction.

## The procedure

The Reference is **never edited** except through a Reference-correcting
release under v1.3's own cycle-level rules (Manifest §28.5, §31.4), and such
a release works **by base plus patch**, because a corrected tree equals no
commit:

1. Add **one new patch file** under `corrections/`, a unified diff against the
   **named commit** (paths `a/src/machine/…`, `a/include/aminds/…`) — never
   edit an existing patch, and never touch a path outside those two trees.
2. Apply it **strictly** to a clean extract of the named commit and to the
   previous result: `git apply --check`, then `git apply` (exact context, no
   fuzz, the whole patch or nothing; `patch --fuzz=0 -p1` where `git apply` is
   unavailable). A hunk that fails fails the step.
3. Make the files under `src/machine` and `include/aminds` here equal the
   result.
4. Regenerate `MANIFEST.sha256` (every file's hash, plus one line per patch).
5. Add the patch to the correction list above, with its sha256, release and
   tag.
6. **"Regenerates the golden output" means regenerate-and-compare**: re-export
   the acceptance titles with the corrected Reference into a scratch
   directory and compare the `F` lines with `golden/`; the committed files
   change only where the comparison shows a difference, and the release
   names each difference.

Everything else in the repository is free to move; this tree is the
instrument it is measured against (§17.8).
