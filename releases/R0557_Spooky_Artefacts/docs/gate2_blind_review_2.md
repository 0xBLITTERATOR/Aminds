# R0557 - Gate 2, attempt 2: blind architecture review (second reviewer)

- **Reviewer:** Sonnet 5.5, run as the second blind Gate 2 reviewer, branch `r0557-gate0`, head `a4a931b8`. No fallback observed. The Gate Model Policy default is in force; nothing here calls for escalation.
- **Read:** `CLAUDE.md`, `GATE0_RESEARCH_PROTOCOL.md`, ADR-0028 (D2, CC-21, C-16/C-17), ADR-0023's `0023-interrupt-backbone.md:458`, `reference/README.md`, Manifest v2.2 section 2.3.1 (line 437); the five documents under review; review 1 and the response table; `gate0_findings.md` and the evidence directory.
- **Re-opened (not taken on trust):**
  - the AHRM nodes 00BE, 00BF, 00C0, 00C1, 00C4, 00CA, 0085, 02D2, and the nodes found by a fresh sweep (below);
  - `spr_tick` in both trees (`src/machine/am_chipset.c:4902-4990`, `reference/src/machine/am_chipset.c:5004-5092`; the two bodies are byte-identical, `diff` empty);
  - `am_bus.c:360-400`; `am_denise.c:547, 1644, 1774, 2170-2185`;
  - the scratch traces `/home/francesco/aminds-build/r0557-research/c3.txt` (baseline) and `c5.txt` (first fetch at line 25);
  - WinUAE `975a167c` and vAmiga `7ae95310`, fetched fresh for this review from the pinned commits (`custom.h:137-141`, `custom.cpp:7027, 7670-7690, 11322-11425, 13664-13678`, `Agnus.cpp:700-760, 828-862`).
- **Built and run** (scratch `/home/francesco/aminds-build/r0557-g2b-src`, `-build`, `-tmp`; nothing committed):
  - the literal edit, `if (PAL && vpos < 25u) return;`, applied to **both** trees. The anchor text is unique in each file and the edit applies identically.
  - `test_sprite_dma`: **29** CHECKs fail. `test_blitter`: **3** fail. Both agree with review 1.
  - `test_denise_quiescence`, `test_denise_trace`, `test_denise_collisions`, `test_interlace_timing`, `test_denise_sprites` and `test_copper_skip_instant` pass. The first three link `aminds_reference`, so this is the first time the "passes unchanged" list is checked against a patched Reference (review 1's prototype patched the machine only).
  - the harness reuse (`#define main sprite_dma_main` + `#include`) compiled with `-Wall -Wextra -Werror` against the machine headers; it **fails against the Reference headers** (finding 3).

## Verdict: PASS WITH CHANGES

The design is right and minimal: one constant and one early return, no new state, the same text in both trees. Review 1's findings are discharged in the text, with the exceptions below. The measured pin counts (29 + 3) reproduce.

**One finding is BLOCKING, and it is textual, as in review 1.** A primary AHRM node that bears directly on the line was missed by the Gate 0 sweep (finding 1). It makes three statements that Francesco is asked to ratify false or misleading: "the manual would give 29", "NTSC has no source", and "the Ground Truth is silent". The rule itself (25 on PAL) is *strengthened* by it. Gate 2 counts as passed once revision 3 fixes the text and S1 and S3 are re-asked on the corrected facts.

## BLOCKING

**1 - The sweep missed AHRM node0169 (Chapter 7, "Vertical Blanking Interrupt"), which states the extent of the vertical blanking interval in which pointers are updated: 25 lines PAL, 20 NTSC.** Class: BLOCKING (GATE0 protocol, completeness family; section 6.4).

- Verbatim, `/home/francesco/ahrm_adcd21/txt/node0169.txt:17-25`:
  - "Among these tasks are the updating of various pointer registers ... The minimum time of vertical blanking is 20 horizontal scan lines for an NTSC system and 25 horizontal scan lines for a PAL system. The range starts at line 0 and ends at line 20 for NTSC or line 25 for PAL."
  - The sweep recorded in `gate0_findings.md:39` was "sprite plus vertical-blank wording". node0169 has no word "sprite", so it was never hit. A sweep on "vertical blank" alone finds 47 nodes; I read them all. node0169 is the one that matters.
  - Supporting: node018A:44-60 gives "end of internal vertical blanking (vertical position 20)", NTSC.
  - Also relevant: node00CA:19-21 ("pointer registers must be freshly written during the **start** of the vertical blanking period") and node00C1:29-32 (see finding 7). Neither names a fetch line.
- Consequences for the text:
  - **The "manual would give 29" claim is misleading.** `adr_0028_a1.md:22` ("read literally the manual would want L >= 29"), `adr_0028_a1.md:72` (A1.5), `gate0_findings.md:42` and `domande_ratifica.md:13` ("Letto alla lettera, il manuale darebbe 29") all rest on Table 3-13's "Vertical Blank Stop $1D (29)". That table (node0085:18-37) is the limit of the **displayable screen video**. It is a different quantity from the interval in which pointers are rewritten.
    - Where the manual states the interval's extent for that purpose (node0169), it is 0 to 25 on PAL: exactly the proposed line.
    - The ADR identifies "the vertical blanking interval" of node00BE/00C0 with Table 3-13's blank stop. That is an unmarked inference (section 6.4), and the better-sourced reading points the other way.
    - The first review's C4 raised the 29 on the same evidence; it was incomplete, and revision 2 inherited it.
  - **"None gives the line at which a field's first control pair is fetched"** (`adr_0028_a1.md:22`) stays true. node0169 states the interval's end, not the fetch line. The text must say so precisely: the fetch line 25 is an **inference** (the first control fetch is read as the end of the interval) from a primary statement of the interval's extent, not a silence.
  - **The section 2.3.1 reading (`adr_0028_a1.md:87`, A1.8) is therefore wrong as written.**
    - A1.8 says "the Ground Truth is silent ... CC-21's line 1 is not shown wrong by it". The findings (`gate0_findings.md:42`) and node0169 together say something different.
    - The manual's procedure is "rewrite the pointers during the vertical blanking interval", and node0169 puts that interval at lines 0-25. A program that does so at lines 2-24 (the demo's own list, line 24) is conformant and is broken by a line-1 fetch.
    - So line 1 *is* shown wrong against the Ground Truth for rewrites in 2-24. What stays a convention is the exact replacement line (25), because the manual does not say the fetch happens at the interval's end.
    - This is a better section 2.3.1 base than the ADR claims. It is still not "silent" and not "shown wrong in one step", and it must be stated as the split it is. Manifest v2.2 line 437: "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (4.3.1)".
  - **NTSC has a primary figure, 20** (node0169, node018A), which equals WinUAE's `VBLANK_STOP_NTSC` (`custom.h:140`) and differs from vAmiga's 19.
    - `adr_0028_a1.md:50` ("A PAL rule of 25 and an NTSC rule of 1 have no source for the difference"), the carried register row (`:50`) and `domande_ratifica.md:35` (S3) are incomplete.
    - His Q3 a was given without this fact. S3 must be re-asked with it: leaving NTSC at line 1 departs from a primary statement, not from an emulator conflict.
  - **D-A1.7** (`adr_0028_a1.md:52`) can cite it too. node0169 says that after the minimum interval the program uses DIWSTRT to extend blanking, so a window opening at or before line 25 is outside the manual's stated use. The disclosed denial corner is outside the legal range.
  - **The two emulators' constants (25 PAL, 20 NTSC) coincide with node0169.** They may derive from this text. That weakens the independence of the cross-check further and is worth one sentence; it is [inferred].
- **Fix:**
  - add node0169 and node018A to findings section 4 and to `adr_0028_a1.md` A1.2;
  - rewrite the C4 paragraph (the manual's interval is 0-25 for pointer updates; Table 3-13's 29 is the display limit, a separate quantity; **withdraw "the manual would give 29"** wherever it stands, ADR, findings, questions);
  - rewrite A1.8's reading as the split above;
  - re-sweep on "vertical blank" alone and record the 47 nodes read, as the protocol's completeness family requires;
  - amend S1 and S3 in the questions and re-ask them (finding 6).
- The decision (25 on PAL) does not change. The evidence class is better than "hypothesis-grade, silent", but not primary for the fetch line itself.

## CHANGES

**2 - The "return before the DMACON gate" mutant is equivalent, and T10 (b) is not a test (spec :28, :33; ADR A1.6 (2) :79).** Class: CHANGE.

- The gate returns with no side effect (`am_chipset.c:4925-4928`). The proposed return also returns with no side effect. On lines below 25 the two orders are indistinguishable, and on lines at or above 25 the new return never fires. The mutant is **equivalent and cannot be killed**.
- The spec itself dropped "the return before the slot-owner test" as equivalent for exactly this reason. Review 1's recommendation ("a return that skips the DMACON gate order") and the response table carried the error in.
- T10 (b) ("it fetches nothing this field") is the *rejected* S2 (b) rule, listed as an assertion beside S2 (a). In the same scenario (SPREN off through 25, on at 30) it contradicts T10 (a), so it cannot be a passing assertion after the change. It cannot kill a mutant.
- Gate 3 is told "each must be killed" (`:33`). An unkillable mutant stalls the gate or is waived quietly.
- **Fix:**
  - drop the mutant;
  - restate T10 (b) honestly as the trivial "nothing fetched while the gate is shut" or remove it;
  - add the mutant the ADR *does* claim to protect: **the 0 -> 1 reset moved behind the DMACON gate** (D-A1.2 (1), "the reset is ungated"). It is killed by T10 (a) provided the scenario starts a channel in a state other than `FETCH_CONTROL` at the wrap and has the gate shut across the 0 -> 1 boundary. T10 must say so.

**3 - The harness reuse does not build against the Reference (spec :3, :5).** Class: CHANGE.

- The spec says the test is "built against both the machine and the Reference" and offers `#define main sprite_dma_main` + `#include "tests/machine/test_sprite_dma.c"`.
- I compiled exactly that: it builds against the machine headers and **fails against `reference/include`**: `am_denise_t`, `am_machine_denise_continue`, `am_chipset_state_equal`, `am_paula_state_equal` and `m->denise` do not exist there.
  - In the Reference, `spr_armed`, `spr_data` and the rest live in `chipset` (`reference/include/aminds/am_chipset.h:1765-1767`).
  - The machine reads them through `den()` (`test_sprite_dma.c:96-99`, 39 uses).
- The include option therefore serves one tree only. The new test needs the tree shim R0556's test uses (`R0556_TREE_REFERENCE`, `test_spooky_pictures.c:93-99`), and the copy-the-helpers option must carry a `den()` shim.
- The spec should say this now. T13 (the armed flag) is the case that needs the shim.
- The mutants run "in both trees", and the "29 + 3 fail" list exists for the machine only (no sprite test links the Reference). The Reference-side proof of the rule is this new test and the Oracle.

**4 - Two statements of the demo's timing and the sprite-7 mechanism are wrong in detail (ADR :13; spec :13, :21; findings :21, :24).** Class: CHANGE (the decision is not affected).

- **"From line 43 the Copper rewrites SPRxPOS".** In the scratch trace the first `SPR4POS..7POS` write is on **line 44** (`c5.txt:144-147`: `v=44 h=22..34 off=160/168/170/178 val=2C40..2C58`). Line 43 carries only bitplane-pointer and DMACON writes (`c5.txt:127-142`). The spec's T3 ("line 44 ... the Copper has written VSTART 44") already agrees with line 44, and its scenario text (spec :13) does not.
- **"256 + line never equals the beam" (T3 gloss, spec :21; ADR :14; findings :24).** It is false from line 256: the Copper writes `POS` = line & $FF, so with SV8 set `VSTART` = 256 + (line - 256) = line.
  - In the baseline trace `c3.txt` channel 7 *does* match at line 256. It is then a zero-height sprite (stale `CTL $001F` has EV8, so `VSTOP` = 256 = `VSTART`) and reads its control pair there from `$3AED8` (`D v=256 h=49/51 ch=7 kind=0/1 w=2C58/2C03`).
  - "Never displays" holds (no data delivery in the field), but the mechanism is "matches at 256 as zero height", not "never matches". The gloss should say so; a reader who sees the Copper's byte wrap will otherwise think the test is wrong.
- **The B1 header evidence is real but uncommitted.** I confirmed the four headers (`$2C40/$2C48/$2C50/$2C58`, `CTL $2C03` in all four, VSTART 44, VSTOP 300) at `c5.txt:42-52` (`D v=25 h=37..51`). Decoding `$2C03` checks: byte `$2C` = 44, bit 1 = EV8 gives VSTOP 300, bit 2 = SV8 clear.
  - The bound `L <= 43` also holds as intent: the first POS write is on line 44 at `h` 22-34, before channel 4's slot A at `h` 37, so a pair read on line 44 would overwrite the Copper's POS and lose line 44, the first presented line (ADR-0058 A3.D3: lines 44..299).
  - But `c5.txt` is outside the repository, and `copper_sprite_excerpt.txt` still carries only revision 1's stale lines. **Commit the sixteen text lines `c5.txt:42-52` (and the `R v=24` and `R v=44` Copper writes) to the evidence directory**, so the cited numbers are auditable. This does not touch ROM or ADF pixels.
  - It is worth one sentence that the premise "the bound is where the first presented line (44) is lost" is what gives `L <= 43` its meaning.

**5 - Candidate causes for the golden moves omit the in-memory sprite header (ADR A1.6 (4) :81; RD :71; spec).** Class: CHANGE.

- Candidate (3) reads "a sprite header read at line 25 instead of line 1 from a **pointer** the program rewrote in between". The same shift applies to the **header words in memory**.
  - The OS moves the mouse-pointer sprite by rewriting its `POS`/`CTL` words from the vertical-blank interrupt (node00C1:29-32: "moving the sprites becomes part of the vertical blanking tasks"). That runs after line 1.
  - Under A1 the machine reads them at line 25, so an update landing between lines 1 and 25 becomes visible one field earlier.
  - That is a likelier explanation for *Workbench 1.3*'s changes from field 530 (a pointer that moves) and for *State of the Art*'s one-field strip than the 68000's slot grants. This is [inferred] and untested, so Gate 3 must test it.
- **Fix:** widen candidate (3) to "a header read at line 25 from words or a pointer that changed after line 1" and name the mouse-pointer sprite's header as the first thing to check.
- **Related inconsistency:**
  - `adr_0028_a1.md:63` says "The 68000 is the likelier source of a title's golden moving" and, in the same paragraph, "the order is not a ranking". A1.6 (4) says "order of cost, not of likelihood".
  - `domande_ratifica.md:17` tells him "È la causa più probabile dei cambi nei goldens". It is untested [inferred] and now has a rival. Make all three consistent and hedge the question text.

**6 - The questions to Francesco (`domande_ratifica.md`).** Class: CHANGE.

- **S1 and S3 must be re-asked on corrected facts (finding 1).** Everything else in S1-S3 is well formed, and each carries an option, a recommendation and its cost.
- **S1 bundles three decisions in one yes/no.** These are the rule (25 on PAL), the evidence class and section 2.3.1 reading, and the 25-28 gap with the manual. Say that (a) accepts all three and that he can ask for the §2.3.1 reading to be handled separately.
- **S2 (a) asserts "Nessun titolo del set d'accettazione e nemmeno Spooky Town ci passano" (line 29).** The ADR defers this to a Gate 3 trace of the DMACON writes in lines 1-25 (`adr_0028_a1.md:40`). The question states it as fact with a parenthetical hedge. Say "si presume; lo verifica il Gate 3".
- **Add the in-memory-header consequence (finding 5)** to "Cosa cambia oltre alle immagini": the mouse-pointer sprite and any program that rewrites sprite words in lines 1-24 take effect one field earlier. It is a visible-behaviour change independent of the pictures.
- **Presented-area disclosure for lines 2-24:** the ADR could say exactly that presented lines are 44..299 (ADR-0058 A3.D3), so sprites with VSTART in 2-24 are not presented in any frame. The program-visible part is the sprite-sprite collision bits (finding 8).

**7 - The §2.3.1 and §4.3.1 evidence class statement needs one more correction beyond finding 1.** Class: CHANGE (folds into finding 1).

- `gate0_findings.md:7` states "the demo's own Copper list bounds the line from below at exactly 25" in the verdict, without the premise. The premise (the demo works as built on its author's machine) is [inferred] two sections later (`:47`). Hedge it in the verdict paragraph and in RD :52, where "the demo's lower bound" also stands unqualified.
- **The A1.8 section number:** the ADR runs A1.6 to A1.8 with no A1.7. Renumber, or note that A1.7 was absorbed into D-A1.7.

## NOTES

**8 - The literal edit: exact, minimal, applies to both trees; the disclosure list is complete except as noted.** Class: NOTE.

- The edit is `if (timing->standard == AM_TIMING_STANDARD_PAL && timing->vpos < 25u) { return; }`, placed as D-A1.2 says: after the `spr_slot_owner` return (`:4930`) and before `state = chipset->spr_state[channel];` (`:4945`). I applied it to both trees; it compiles and the anchor is unique in each.
- It leaves the 0 -> 1 reset (`:4915`) and the DMACON gate (`:4925`) ahead of it, precedes `can_fetch`'s use and `dma_slot_taken = 1u` (`:4979`) and any delivery, and makes `can_fetch`'s `vpos != 0u` term dead on PAL and live on NTSC.
- Other readers of `spr_state`, `spr_pt` or `spr_slot_owner`: none outside `spr_tick` (the hash `am_machine.c:1299`, the Denise comment `am_denise.c:414`). The barrier hash's field set is unchanged.
- **Disclosed, and verified:**
  - CPU grants (`am_bus.c:367-397`: a taken fixed slot denies, `am_chipset_fixed_slot_taken` is `dma_slot_taken != 0`);
  - the blitter's odd-slot rule (the 3 `test_blitter` failures);
  - sprites with `VSTART` in 2-24, which stop displaying (pinned by T12; the 29 `test_sprite_dma` failures include the line-1 pins);
  - the armed flag: `CTL` disarms and `DATA` arms (`am_chipset.c:1688-1700`, `am_denise.c:2180-2181`). Denise draws sprites outside the window (`am_denise.c:1644`), and `den_collide` still takes the not-in-window sprite operands (`:1687-1704`), so sprite-sprite collisions on lines 1-24 are a real observable.
    - Beyond Denise's armed flag and CLXDAT, nothing else is touched.
    - T13 depends on R0555's CLXDAT semantics (bits enter at a read). Gate 3 rebases after R0555, and the spec should say T13 reads CLXDAT through the bus, not from a struct.
- **Not in the ADR, only in the Release Document (`RD:79`):** both emulators suppress sprite DMA on the field's **last** line and the machine does not. D-A1.4's "agrees with both" (`:42`) is true for lines 0-24 only. One sentence in D-A1.4 that the last line differs (N3's row) stops "agrees with both" being read as comprehensive.
- **Comment sweep:** the list (`:4663`, `:4814-4880`, `:4962-4978`, the `spr_tick` header) is right. `:4703` and `:8147-8148` also mention CC-21 (the first in the "steal table and CC-21's demonstration" sentence). `:8147` stays true (the reset stays at line 1); `:4703` should be re-read.

**9 - Test spec: the table's cells and the remaining mutants.** Class: NOTE.

- Fails on the unchanged tree, checked against the code paths:
  - T1 (via channel 7: its pointer is advanced by the line-1 pair on the unchanged tree and not on the changed one, while `H7` is written after the slot at `h` 64);
  - T2, T3, T4;
  - T5 (a taken slot denies the 68000);
  - T8, T9, T12.
- **T6's "n/a" cell is wrong.** On the unchanged tree at line 25 the channels are in `WAIT_VSTART` with no match, so the slots are open and T6 *fails*, which is fine and should be stated.
- **"The constant 26" and "`vpos <= 25`" are the same mutant** (`vpos < 26` is `vpos <= 25`). Keep one and replace the other with a distinct mutant, for example `vpos != 24u` (fires on line 24 only) or the PAL test inverted (NTSC returns, PAL does not).
- **T11 must state how it puts an NTSC channel in `FETCH_CONTROL` or `ACTIVE` at line 0.** The state at line 0 is the previous field's; without a stated start the `can_fetch` line-0 mutant may survive for lack of a fetch to suppress.
- **Mutants "after `dma_slot_taken`" and "before the reset block"** are meaningful and killable (T5; T8 and T1). I reasoned each through the code and did not run the new test; it is not written.

**10 - Review 1's findings: discharged in the text.** Class: NOTE.

- **B1:** the bound `L <= 43` is recorded with its origin; "<= 30" is withdrawn; "proves" is replaced by "consistent with ... an intent bound" (`adr_0028_a1.md:23`). No stale "proves" or "25..30" remains in the five documents.
- **B2:** A1.8 exists with the three parts. Its *content* needs the correction in finding 1.
- **C1, C3:** disclosed in D-A1.2 and D-A1.4 and pinned by T12 and T13.
- **C2:** the literal edit is given. The mutant list is corrected except for finding 2.
- **C4:** stated, but on incomplete evidence (finding 1).
- **C5:** S2 (a) is labelled C-17 and T10 (a) is characterisation.
- **C6:** the widened causes are there, but incomplete (finding 5). The board rule and the Spooky host Oracle are in A1.6 and the RD gate table.
- **C7:** the 29 + 3 are reproduced.
- **C8:** the harness text is wrong for the Reference (finding 3).
- **C9:** the patch base wording follows the README precedent. The register rows are named. NTSC numbers 19 and 20 are right.
- **C10:** the questions were rewritten, but see finding 6.
- **Citations that carry their claim (re-opened):**
  - node00BE:33-34 ("during the vertical blanking interval, rewrite the sprite pointers"), node00C0:21-23, node00BF:20-22, node00C4:115-117 (reuse, as the ADR says), node0085:27-28 (PAL `$1D` (29), NTSC `$15` (21)), node02D2 (pointers written by a Copper list with no WAIT, so line 0);
  - WinUAE `custom.h:139-140`, `custom.cpp:7027, 7678-7685, 11326-11329, 11341-11420` (control fetch at 25 after `vb_end_line` at 24);
  - vAmiga `Agnus.cpp:834-846` (reset at `v == 25`, `executeFirstSpriteCycle` fetches when `pos.v == sprVStop`, the last-line disable);
  - `0023-interrupt-backbone.md:458` quotes "their independence is not established; they are one hypothesis, not two" faithfully;
  - `HISTORICAL_BOOT_MILESTONE_STATE.md:214` carries the CC-21 row and trigger as quoted.

**11 - Section 4.3.1 and the evidence class (focus 2).** Class: NOTE.

- The Manifest wording is exact (v2.2 line 437). The *Spooky Town* source evaluation (`adr_0028_a1.md:89`: unknown provenance, no capture, Amiberry is UAE's) is honest, and the "one hypothesis" disclosure is faithful to R0530's framing.
- The only correction is the one in finding 1: the class is "hypothesis-grade fetch line, anchored on a primary statement of the interval's extent", and the Ground Truth is not silent about the interval.

**12 - Pre-existing consistency checks that hold.** Class: NOTE.

- Interlace and the long and short fields (D-A1.5): `vpos` counts from 0 in both (`am_timing.c:68-80`), the reset is once per field (`test_interlace_timing.c:1040-1045`; the test passes with both trees patched), and line 25 is the same beam line in both. Sound.
- ADR-0028's node02D2 demonstration (pointers on line 0) is satisfied by both line 1 and line 25. The rejected rival (0,0) is unaffected.
- No process, state or interface is added; the Reference-correcting release shape is the same as R0549/R0551/R0556. No model escalation is indicated.
- **After R0555 merges:** `r0555-gate3` does not touch `am_chipset.c`'s sprite code or the sprite tests (`git diff main...origin/r0555-gate3`), so the cited line numbers stay valid up to the rebase. `am_machine.c` does change (`den()` continuation semantics are the thing to re-check in the shim).

## Summary of what revision 3 must do

1. **Finding 1 (blocking):** add node0169 (and node018A); withdraw "the manual would give 29"; restate A1.8 and A1.5 on the corrected reading; re-sweep on "vertical blank" alone; re-ask S1 and S3 (NTSC now has a primary 20).
2. **Finding 2:** drop the equivalent DMACON-gate mutant; fix T10 (b); add the reset-behind-the-gate mutant.
3. **Finding 3:** state the tree shim for the Reference build; T13 reads CLXDAT through the bus.
4. **Finding 4:** correct "from line 43" to line 44; correct the channel-7 mechanism (matches at 256 as a zero-height sprite); commit the header-trace text.
5. **Findings 5, 6, 7:** widen candidate (3) to header words in memory; make the "likelier" statements consistent and hedged; S1's bundle, S2's hedge and the in-memory consequence in the questions; hedge the verdict paragraph; fix the A1.7 numbering.
6. **Findings 8-9:** the last-line sentence in D-A1.4; the T6 cell, the duplicated mutant, the T11 start state.
