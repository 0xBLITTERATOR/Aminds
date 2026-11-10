# R0557 Gate 0 — findings

Research record (Sonnet 5.5 session, the Gate Model Policy's default; no escalation made). No `src/` or `reference/` change has been made. Scratch artefacts are outside the repository: `/home/francesco/aminds-build/r0557-scratch` (a clone of `main` at `dc3e5c74` with trace probes), `/home/francesco/aminds-build/r0557-sbuild` (its build), `/home/francesco/aminds-build/r0557-build` (`main`'s `refexport_new` and `refexport`), `/home/francesco/aminds-build/r0557-research/` (PPM frames, PNG sheets, traces). No ADF-derived pixel is committed. His two words: R-SPOOKY-CREDITS (t ≈ 300-350) and R-SPOOKY-COLUMNS (t ≈ 140-150).

## Verdict, in one paragraph

**Both artefacts are one fidelity difference in our machine, shared by the Frozen Reference; neither is the demo's own behaviour.** Both scenes draw their background with **sprites** (credits: sprites 4-7, reused five times per line by Copper writes to SPRxPOS; columns: all eight sprites), whose control words the demo makes the sprite DMA read from pointers that its Copper list loads **at line 24**. The machine's sprite DMA fetches every channel's first control pair at **line 1** (convention **CC-21**, ADR-0028), from the pointers as the *previous* field left them, so the sprites start the field with stale headers. With the first control fetch at **line 25** (PAL), the credits' background and the columns' wall are complete and stable in all sampled fields. The line-25 reading is what WinUAE and vAmiga both implement (hypothesis-grade; pinned), and the demo's own Copper list bounds the line from below at exactly 25 (§4). The fix is a Reference correction (ADR-0023 A1) with an ADR-0028 amendment re-deciding CC-21. It changes two of the three acceptance titles' goldens (§6), which Francesco must know before he decides. It is not new architecture (§8).

## 1. What the artefacts are, from the pixels

[measured; host frames of `main` at `dc3e5c74` (post-R0556), `refexport_new --frames`, 912 × 312]

- **Credits (field 15500, fields 15498-15512 every field).** The page's blue diamond background is **absent from the playfield**: with the eight sprites' data deliveries suppressed (`RX_NOSPR=FF`, scratch) the frame is the credit text and pictures on black. So the background is sprite graphics. The black areas are 32-pixel-wide slots (a sprite is 16 lores pixels) absent from the sprite row; they differ from field to field (the whole pattern differs between 15500 and 15501), which is the "flicker".
- **Columns (fields 7000, 7001, 7100).** The same: the Copper writes SPR0-SPR7's POS registers (offsets `$140`-`$178`) 1,024 times per field, i.e. per line. The skull-textured wall is sprite graphics; the holes and black strips are absent slots.
- No blit is involved in the missing pixels. In the credits window the only blits are 16-line, one-word-wide `A→D` copies (`BLTCON0 = $09F0`, size `$0401`), 80 of them in one field, which refresh the sprite or Copper-list tables; the black areas change in fields that have no blit at all.

## 2. The mechanism observed in the machine

[measured; a per-slot trace of sprite DMA at field 15500, scratch build]

- **The demo's setup** (Copper list, line 24, `h` 4-64): SPR0PT..SPR3PT = the null sprite at `$7FFF0`; SPR4PT = `$39FC0`, SPR5PT = `$3A4C8`, SPR6PT = `$3A9D0`, SPR7PT = `$3AED8`. From line 43, **every line** the Copper writes SPR4POS..SPR7POS five times (`h` 22-34, 96-108, 128-140, 160-172, 192-204) with `VSTART` = the current line and `HSTART` stepping across the line: horizontal reuse of four sprites, twenty 16-pixel slots per line.
- **What the machine does at line 1** (CC-21 clause (1): every channel to `FETCH_CONTROL` at the vpos 0 → 1 boundary; the control pair is fetched in that line's slots) [read: `src/machine/am_chipset.c:4915`, `:4941`; Reference `reference/src/machine/am_chipset.c:5017`, `:5043`]: the pointers are not yet the Copper's. They are wherever the previous field's DMA left them. In the trace, line 1 reads channel 4's pair from `$3A09C` (`$1FFF`, `$E000`), channel 5's from `$3A8F4`, channel 6's from `$3ADFC` (both read as `$FFFF`, `$0000`: display words taken as a header), channel 7's from `$3AED8` (`$FFE0`, `$001F`).
- **The consequences, each seen in the trace:**
  - **Sprite 7 never displays.** Its stale `CTL = $001F` has SV8 (bit 2) set, so `VSTART` = 256 + line never equals a line the beam reaches. 7 never fetches a display word (no `kind 2/3` delivery for channel 7 in the whole field). Its slot in each of the five repeats is black: the repeating vertical black lines at a 128-pixel period.
  - **Channels 5 and 6 start late and with the header read as data.** They stay in `WAIT_VSTART` on stale words until the Copper's first POS write (line 43), match at line 44, and the first display line they fetch is the Copper-loaded list's own header (`$2C48`, `$2C03`), a garbage line.
  - **The stale words differ from field to field** (where the DMA stopped depends on the field), hence the flicker.
- **The test of the cause** [measured; scratch switch `RX_SPRMIN=25`: no sprite DMA sequencing before line 25, so `FETCH_CONTROL` persists and the control pair is fetched at line 25 from the fresh pointers]:
  - the credits' diamond background is complete and the same in all four consecutive fields 15500-15503 (the black rows' share of the page area at 15000, 15500, 16000, 16500, 17000: 84 %, 81 %, 87 %, 46 %, 46 % non-black before, 97 %, 96 %, 95 %, 96 %, 99 % after; the 15 % at 17500 is the next scene, identical in both); this run covers t = 300-360 s every 50 fields;
  - the columns' wall is a complete skull-texture surface in fields 7000, 7001 and 7100, no holes, no strips (63,796-78,948 pixels differ from the base in the 512 × 256 area).
- **A trial that rules a candidate out** [measured; scratch switch `RX_SV8=0`: ignore SV8/EV8]: worse, not better (sprite 7 shows, but the picture stays broken and many more slots go black). The SV8/EV8 rule is not the cause. Both cross-checks honour SV8 on every chipset (WinUAE `custom.cpp:9564-9569`, `:9570-9572` for the extra bits on ECS only).
- **R-BL-IDLE's rule 2, the blitter's area/modulo/fill and the bitplane DMA** are not involved: the missing pixels are sprite pixels, and a probe that switches only the line-25 rule on the same ROM, ADF and blits repairs both scenes.

## 3. Is it the demo's own behaviour?

No, by the demo's own program. Its Copper list loads SPRxPT at `v = 24` and ties each channel's header to that load: the lists at `$39FC0`, `$3A4C8`, `$3A9D0`, `$3AED8` begin with a proper header (for channel 5, `$2C48`/`$2C03`: VSTART 44, VSTOP 300) and the display words follow. A sprite DMA that read headers from the pointers of the field before would not draw this demo as its author designed it on any machine. That the author's design works on the machine he used is [inferred] (we have no capture); what is measured is that the machine's own rule reads stale headers and the alternative reads the fresh ones.

## 4. The sources

**Primary (AHRM; the ADCD 2.1 text at `/home/francesco/ahrm_adcd21/txt`, swept with `LC_ALL=C /bin/grep -a` over the 745 nodes for sprite plus vertical-blank wording, then read):**

- node00BE (using sprites, step 4), node00C0, node00BF: the pointers are rewritten "during the vertical blanking interval" every field, "because during the display field, the pointers are incremented". The manual states the duty, not the line the control fetch starts at [read].
- node0085, Table 3-13: vertical blank stops at `$1D` (29) on PAL, `$15` (21) on NTSC [read]. A rewrite at line 24 is inside the interval the manual names, so the manual's own rule is not honoured by a control fetch at line 1. **The same holds one-sidedly for line 25** [G2 C4]: PAL's blank interval ends at line 29, so a program that rewrites at lines 25-28 is inside the manual's interval and outside a line-25 fetch; read literally the manual would give L >= 29. node00C4's blank-line sentence concerns the *reuse* of a sprite within a field.
- node00C4 [as quoted in ADR-0028]: a blank scan line is needed between two usages "because the sprite channel needs the time during the blank line to fetch the control word".
- node02D2 `sprite_display.asm`: its Copper list writes the pointers at line 0; both rules (line 1 and line 25) satisfy it.
- **Silence (stated precisely):** none of the nodes read gives the line at which the first control pair of a field is fetched. CC-21's own row says so: its trigger is "hardware evidence or a primary statement of the actual fetch-start line" (`HISTORICAL_BOOT_MILESTONE_STATE.md:214`). Neither has been found here. The primary text constrains: the rewrite window is the blank interval; the fetch must follow the program's last legal rewrite for the manual's own instruction to work.

**The demo as a program-intent bound, not a proof** [measured; revision 2, scratch trace at field 15500 with the first control fetch at line 25; text numbers only]. The Copper's SPR7PT write lands at `h = 60-64` of line 24; sprite 7's slot A is `$31` = 49, so a fetch on line 24 would still read the stale word: **L >= 25** if the demo works as built on its author's machine ([inferred]: the ADF is a modified copy of unknown provenance). The real headers of the four lists (read at line 25 from `$39FC0`, `$3A4C8`, `$3A9D0`, `$3AED8`): `POS $2C40`, `$2C48`, `$2C50`, `$2C58`; `CTL $2C03` for all (VSTART 44, VSTOP 300). The first display line is 44, so the pair is read before it: **L <= 43**. **The demo is consistent with `25 <= L <= 43`.** *(Revision 1 said "<= 30, bounded by channel 4's VSTART 31" and "the demo proves"; 31 came from a stale word pair read at line 1, not the demo's header, and "proves" overstated an intent bound [Gate 2 B1].)*

**Hypothesis-grade cross-checks (pinned; never donors):**

| source | pin | what it does | site |
|---|---|---|---|
| WinUAE | `975a167c` (`custom.cpp`, `custom.h` fetched from `raw.githubusercontent.com/tonioni/WinUAE/975a167c`) | `VBLANK_STOP_PAL` = 25, `VBLANK_STOP_NTSC` = 20; `vb_check` sets `vb_end_line` at `vpos == hardwired_vbstop - 1` (24); no sprite DMA decided on that line; the next line (`vb_end_next_line`) sets every channel's `dmastate = 0, dmacycle = 1`, a control-word fetch at line 25 | `custom.h:139-140`; `custom.cpp:7027`, `:7678-7685`, `:13666-13676`, `:11341-11420` |
| vAmiga | `7ae95310` (`Core/Components/Agnus/Agnus.cpp`, fetched likewise) | `updateSpriteDMA`: "Reset the vertical trigger coordinates in line 25 (PAL) or 20 (NTSC)": every `sprVStop[i] = resetLine`, so every channel fetches a control pair at line 25 | `Agnus.cpp:834-858`, with `executeFirstSpriteCycle` `:710-` |

The two agree with each other and are consistent with the demo's bound, **but they are one hypothesis, not two** (R0530's framing, `0023-interrupt-backbone.md:458`: "their independence is not established"). Neither is a primary statement, so by `GATE0_RESEARCH_PROTOCOL.md` family B the claim "the control fetch is at line 25" carries the label **hypothesis-grade**, and R0556's evidence class (a program's intent plus two agreeing cross-checks, counted as one hypothesis) is the one it falls in. **Accepting it is Francesco's decision.**

**What would settle it with a primary instrument** (a sitting he may choose, never run by this session): a small program that loads SPRxPT at line N (Copper WAIT) and reports which header the channel used, for N = 1, 20, 24, 25 and 26 on a real PAL A500; or a logic-analyser capture of the sprite DMA slots in lines 1-25.

## 5. The two artefacts separately

| | R-SPOOKY-CREDITS | R-SPOOKY-COLUMNS |
|---|---|---|
| picture | sprites 4-7, five horizontal reuses per line, as the diamond background | sprites 0-7, the skull-texture wall |
| cause | stale control fetch at line 1 (CC-21); channel 7 stuck by stale SV8; 5, 6 late | the same |
| demo's own? | no | no (this corrects R0556's [inferred] "the demo's own animation"; that record's observation that the gaps are present from the scene's start fits a missing background, not an animated one) |
| shared with the Reference? | yes: same code (`reference/src/machine/am_chipset.c:5017`, `:5043`) and same frames (below) | yes |
| fixed by | CC-21 clause (1) moved to line 25 | the same change |

## 6. What the fix touches (measured on the scratch build)

A scratch switch, `RX_SPRMIN=25`, with the scratch kept honest (no state advance on lines 1-24, so the control pair is a real fetch at line 25). Per-field frame hashes against `golden/*/manifest.txt`:

- ***Capricorn One*** (12,000 fields): all F lines **identical**.
- ***Workbench 1.3*** (6,000 fields): **17 F lines differ**, the first at field 530 (frames 529-533 are pixel-identical, base against switch; the difference first shows in the `same_as_previous` column at 530 and in later fields). [measured; cause not run down]
- ***State of the Art*** (12,800 fields): the first difference is field 238 (a 32 × 139-pixel strip at x 680-711, y 173-311, one field); from field 244 the audio sample counts differ by one (1199 vs 1200, 1014 vs 1013), and 11,032 F lines differ in all. [measured]

So a correction changes two of the three acceptance titles' golden manifests (the Oracle itself, new machine against the corrected Reference, stays at ε = 0 if both are corrected together, as R0549, R0551 and R0556 did). [Inferred, not tested; revision 2 widens the candidates (Gate 2 C1, C3, C6): the freed slots of line 1 are open to the **68000** (`am_bus.c:367-397`) as well as the blitter (ADR-0036 A2); a header read at line 25 from a pointer rewritten after line 1; a sprite with VSTART in 2-24; the armed flag on lines 1-24.] **Gate 3 must run down why each of the two titles moves, and whether the moved frames are the correct ones**: *Workbench 1.3* and *State of the Art* are the titles whose pictures he knows. Without a primary source, "the goldens move" is a cost the decision carries.

## 7. The ADR(s) and the Reference correction

- **ADR-0028 (sprite DMA), a new amendment**: CC-21 re-decided. Clause (1): the channels return to `FETCH_CONTROL` at the vpos 0 → 1 boundary today; the amendment would keep the state at `FETCH_CONTROL` and move the **first control fetch to line 25 (PAL)**. Clause (2) (no fetch on line 0) is subsumed. Rejected-rival text and the node02D2 demonstration are amended with the new numbers; CC-21's register row (HISTORICAL_BOOT row 214 and the live register) re-decided, trigger kept (hardware evidence or a primary statement).
- **Open design points the ADR must decide** (not decided here): whether sprite DMA that is switched off through DMACON between lines 1 and 24 and on at line 20 behaves as WinUAE (`vb_end_line` blocks only that line) or as the machine's ungated reset; the NTSC line (WinUAE 20, vAmiga 19: not needed by the PAL-only 312-line machine; the machine's `am_timing` has an NTSC mode, so the amendment must name PAL only or both); a channel `ACTIVE` across the wrap (reset at line 25 under both cross-checks).
- **A Reference correction** by base plus patch (ADR-0023 A1): a new `reference/corrections/R0557_sprite_control_line.patch` against `8aa205e5` (the Reference file is the same code at `:5017`, `:5043`), `MANIFEST.sha256`, the README table, `tests/check_reference_frozen.sh`, the tag `frozen-reference-r0557`.
- **The tests that pin CC-21**: `tests/machine/test_sprite_dma.c` (the control pair at line 1, `:856-859`; group 6, `:1256-1303`), amended where they live; `tests/machine/test_interlace_timing.c`, `tests/machine/test_blitter.c` to be checked for the same. A new R0557 test that reproduces the demo's pattern (stale pointers at line 1, the Copper's SPRxPT at line 24, the channel's header read at line 25) fails in the unchanged tree and passes after.
- **The goldens** for *Workbench 1.3* and *State of the Art* re-recorded (§6), by the procedure R0549/R0551 used.

## 8. Is it new architecture? (the model escalation)

**No.** The change is one line number in the existing sprite DMA state machine (the line at which `FETCH_CONTROL` fires and fetches), in both trees, behind one ADR amendment. It adds no state, no process, no timing structure and no interface. It is the same shape as R0549 and R0551's corrections. **Gate Model Policy: Sonnet for every Gate**, no escalation. Gate 2 should still be blind (the Reference correction changes a ratified convention), and the ADR's two open points above (DMACON gating, NTSC) are the part the reviewer must read hardest.

## 9. What is left undetermined

- The exact fetch line on real hardware: 25 is the agreement of two emulators and a lower bound from the demo; the primary manual is silent. A hardware sitting would settle it (§4). Until then the proposal rests on R0556's evidence class.
- Why *Workbench 1.3* and *State of the Art* move (§6): cause not run down.
- Whether a real A500 shows this demo's credits and columns complete: Francesco's photographs show the artefact on the board, which is our machine; the YouTube videos and Amiberry he named for R0556 show the demo complete [his words in R0556: "i video su youtube e la demo su amiberry mostrano"], though whether those were real hardware he does not know. Amiberry's sprite DMA is UAE's; so that is the same class as the cross-checks above, not independent.

## 10. The Reference shares the behaviour

[measured] `refexport` (the Reference, built from `main` at `dc3e5c74`) run to field 15501 with a frame every 500 fields: its frames at fields 7000 (columns) and 15500 (credits) are **pixel-identical** to the machine's (`/home/francesco/aminds-build/r0556-g4/frames/`, 0 differing pixels in both). The code is the same (`reference/src/machine/am_chipset.c:5017`, `:5043` against `src/machine/am_chipset.c:4915`, `:4941`). A fidelity difference is therefore in both, as the brief said it would be.
