# R0428 — Gate 3 implementation notes (Denise, the sprites)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0428-denise-sprites`, four commits, **not merged**.
**Authority followed:** Manifest → `R0428_Denise_Sprites.md` →
**ADR-0038, RATIFIED by Francesco 2026-09-03** → the acceptance tests →
the code (§11.1). The ADR is the specification; nothing below overrides
it, and where it could not be followed literally the departure is named
here.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0428,
decided once by Gate 0's dependency analysis. This repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries `"model":
"opus"`. **Neither settings file contains an `effortLevel` key** — the
same finding R0427's Gate 3 and R0427's Gate 2 attempt 2 reported — so
the effort actually applied cannot be observed from inside the session
and is recorded as **unobserved** rather than claimed. No fallback was
observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone — and **the release is NOT declared frozen**: Gate 4
and Gate 5 remain separate, explicit steps for the orchestrating
session. This branch is not merged.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any implementation code:
   `releases/R0428_Denise_Sprites/specs/denise_sprites_implementation.md`
   (commit `b9529a4`). It restates ADR-0038 D1–D7 by D-number, adds only
   the code-level rendering, and marks **[READING]** the three places
   the ADR was silent and a choice had to be made to compile at all. Its
   §S-9 defines the fourteen acceptance-test groups — one per D8 Gate 4
   obligation, 1–11 with 9a/9b/9c — and names the Bare-Metal Target
   Validation this release will eventually need without performing it.
2. **Acceptance tests written next** (commit `fceddf5`), against a
   surface that did not exist yet — `tests/machine/test_denise_sprites.c`
   plus `check_denise_structure.sh`'s four new checks and the CMake
   registration. **That commit does not build on its own, deliberately**:
   it is what "define the acceptance tests before writing implementation
   code" means here, and the commit message says so.
3. **Implementation** (commit `3d79115`), inside D8's bounds.
4. **ADR-0028 and ADR-0037 annotated in place** (commit `07f5bc9`).
5. The full `verify`, then these notes.

---

## 2. What was implemented, decision by decision

| ADR-0038 | where it landed |
|---|---|
| **D1** state | five fields in `am_chipset_t` — `spr_sr_a[8]`, `spr_sr_b[8]` (u16), `spr_sr_left[8]`, `spr_out[8]` (u8) at the end of the R0412 sprite block, and `den_spr[2][912]` (u8) after `den_code`. All five reset by loops over their own indices (R0427's rendering R-3, reused). **`am_machine_t` 1,317,112 → 1,318,984 — exactly the ADR's predicted +1,872** (`am_chipset_t` 6,176 → 8,048), and the figure written into `main.c` and `mmu.h` is the compiler's, per D1's own rule. |
| **D2** registers | no decode row touched. `AM_CHIPSET_BPLCON2_PF2P_MASK`/`_SHIFT`, `_PF1P_MASK` and `AM_CHIPSET_SPRCTL_ATT` added to the header; SRC-3 (SPRxCTL bit 3) still stored and consumed by nothing, asserted positively by the suite. |
| **D3** the sprite pipeline | `den_sprites(...)` — one static helper, **one call site**, inside `den_tick`'s per-period loop between ADR-0037 D3's step 5 and step 6. The pixel boundary at `q` even only (no `hires` term — that absence is the whole of F-DS9); HSTART = `((spr_pos & $FF) << 1) \| (spr_ctl & 1)` compared against `p` at **offset 0**; the load, unconditional on `spr_sr_left` (C-DS2); the shift with bit 0 from DATA and bit 1 from DATB; a dry converter emitting 0. **No line-boundary reset** (C-DS7) and **no CTL handling inside the helper** (C-DS10 falls out of R0412's existing `spr_armed` clear). |
| **D3** codes/presence | per-pair `att`, `code4 = odd << 2 \| even`, `den_color[16 + code4]`; unattached `den_color[16 + 4k + code]`; presence per channel by its own code, written before every early return. |
| **D3** winner | the four pairs scanned in order, even before odd inside a pair, `group = k` in every case — one expression, not two. |
| **D4** resolver | `g < vn` from Table 7-2; the dual branch's four cases with **one playfield's own colour** where only that one blocks the sprite (node0159's cyclic case); the single branch reading **PF2P only**. |
| **D4** the HAM hold | `den_hold` takes `rgb`, not `merged` — C-DS9, argued at the assignment site and pinned by structural check (11). |
| **D5** representation | `den_line` takes the merged colour, `den_spr` the presence byte, `den_code` unchanged; `am_display_line_t` gains `sprites`; the accessor fills it from `den_spr[den_cur ^ 1]`, recomputing nothing. |
| **D6** order | `spr_tick` < `den_tick` < `blt_tick` — **no call moved**; the reason at the call site changed from a recorded freedom to a stated constraint, and `check_denise_structure.sh` check (1) already asserted it by name (D8's C10a). |
| **D7** stored bits | SRC-3 stored; CLXCON/CLXDAT still the window's placeholder; `spr_tick` gained no line. |

`den_colour`'s signature was **widened** to return `pf1`/`pf2` (D8's C2),
defined in every mode — the odd/even split has exactly one spelling.

**Every claim site D8 swept is edited as D8 says.** In `am_chipset.c`:
the sprite engine's block comment, the `spr_vstart` HSTART comment, the
BPLCON2 write case, the decode-table comment, the `den_colour` doc line,
the `den_colour` "no sprites in this release" comment, the C-DN5
`node00BE` comment, the tick-order comment. In `am_chipset.h`: the
BPLCON2 field paragraph, the `spr_armed` entry (whole entry, not only
its first line), the `bplcon2` doc line, the `den_code` doc line, the
`am_display_line_t` doc block, the accessor doc, and a new R0428
chronicle entry. The **dated** chronicle lines (R0412's "not sprite
pixels", R0427's "There is still no sprite pixel") are left as written,
with D8's own reason. `tests/machine/test_sprite_dma.c`'s two witness
claims are corrected; **`tests/machine/test_denise_playfield.c` is not
edited**, and its "read by nothing here" message stays — "here" is that
suite's own scope and nothing about R0427's machine changed.

---

## 3. THE DEVIATION GATE 4 MUST ACT ON

### D-1 — a SIXTH swept comment site in `am_chipset.c`, which D8's "exhaustive" bounds do not list

ADR-0038 D8 enumerates the claim sites R0428 falsifies, calls the sweep
exhaustive, and names five inside `am_chipset.c` plus two added by
attempt 3's C3 and three by attempt 2's C2. **One more had to change**:
the Denise block's own header comment, immediately above `den_load`,
whose two load-bearing sentences are

> *WHAT IT READS: bplcon0 …, bplcon2 (PF2PRI), diwstrt/diwstop …*
> *WHAT IT WRITES: only the ADR-0037 D1 scalars.*

Both became **incomplete the moment the sprite phase was added inside
that block** — the block now also reads `bplcon2`'s PF2P/PF1P and the
eight channels' POS/CTL/DATA/DATB/armed, and writes ADR-0038 D1's
scalars. Leaving them would have left a §7.2 violation in the file the
release's own reviewer reads first.

**What was done.** The header is corrected, the per-period work is
restated (eight comparisons and shifts at each lores boundary, four pair
evaluations and one resolver per period), and **the departure is named
in the comment itself**, exactly as R0427's D-1 was.

**Status: OPEN ITEM FOR GATE 4.** ADR-0038 is ratified, so amending
D8's "exhaustive" wording is not this Gate's to do. Gate 4 should decide
whether D8 gains a sixth name by annotation. The general fact worth
carrying into the live register is the one R0427's D-1 already suggested
and this release confirms: **a swept site list assembled by grepping for
the release number misses block comments that describe a FUNCTION's
inputs and outputs**, because those carry no release number at all.

---

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

Each had to be decided to produce compilable, testable code. In every
case the rendering with the **least invented state** was taken, and each
is carried in the specification, in a code comment, or in the assertion
that exercises it.

**R-1 — `den_sprites`'s parameter list (spec §S-4a).** D8 fixes the
helper's name, its single call site and that it "returns the merged
colour and the presence byte". The nine-parameter list is this Gate's:
`(chipset, q, p, in_window, rgb, code, pf1, pf2, &present)`. Every
parameter is a value `den_tick` has already computed for the period, so
nothing is re-derived — `p` is not recomputed, the window is not
recompared, and `pf1`/`pf2` are not re-extracted from `code` (which D8's
C2 forbids).

**R-2 — where the five D1 fields SIT (spec §S-2a).** D1 says "next to
R0412's `spr_*` and R0427's `den_*`" without fixing an order. The four
sprite arrays go at the END of the R0412 block so R0412's own seven
arrays keep their offsets; `den_spr` goes immediately after `den_code`
so the three Display Representation buffers are contiguous. No behaviour
rides on either choice; the struct's SIZE does, and it came out at D1's
own predicted figure.

**R-3 — where `sprites` sits in `am_display_line_t` (spec §S-6a).** D5
names the field and its type, not its position. It follows `code`, so
the three pointers appear in the order the D1 table lists their buffers.

**R-4 — obligation 7's "a later position", which contradicts obligation
6 on its face.** D8.7 asks for "a POS rewrite to a later position after
the match does nothing until the next line (equality, F-DS13)"; D8.6
asks for "a POS write moves it on the next line **unless the new
position is still ahead of the beam on this line, in which case it
re-matches now**". A position that is *later* and *ahead* is exactly
D8.6's re-match case. **Reading taken:** D8.7's "later position" means
*a position the beam has already passed*, which is the only reading
under which both obligations are true, and the single rule producing
both is F-DS13's equality. **Both cases are asserted** — group 6 drives
the re-match, group 7 the passed position — and the reading is stated
in group 7's own assertion message, not only here.

**R-5 — obligation 2's "the odd sprite moved one line down".** At the
register level that IS "on this line only one of the two channels has
non-zero data", which is what group 2 drives; the vertical placement is
R0412's DMA gate and this release changes nothing about it. A second,
smaller rendering inside the same obligation: for the *odd channel
alone* case the odd channel is fed the manual's own **even**-channel
words, because node00C6's printed SPRITE1 has DATB = 0 on every line and
its own words could therefore only ever produce register 20 — the
sentence's other two registers (24 and 28) would go untested. The
substitution is stated in the assertion message.

**R-6 — obligation 10's "byte-identical to R0427's for the three
listings".** Rendered in three layers rather than by re-authoring three
oracles: (a) `test_denise_playfield.c` is **unmodified** and its own 154
checks re-assert R0427's three pictures against this release's code
inside `verify` — that IS the byte-identity comparison, performed by the
frozen suite's own oracles; (b) for each of the three listings this
suite asserts that no channel is armed, every converter is empty and
`den_spr` is zero at every period, from which `den_sprites` provably
returned the playfield `rgb` unchanged at every period; (c) the lores
listing additionally has its whole published 908-period line checked
against the manual's own `$FF00` stripe pattern. Layer (b) is a proof
rather than a sample, which is why it is preferred to checking three
whole lines against oracles this Gate would have written itself.

**R-7 — obligation 8's vertical clause.** D8.8 says VSTART 238 with
VSTOP = VSTART + 6 "puts the sprite's last line at 243 = the window's
last line". That is a statement about the sprite's vertical EXTENT,
which the registers carry, not about a visible pixel: node02D2's
spaceship has five descriptor pairs plus node00BD's all-zero terminator,
so with a six-line span line 243 fetches the terminator and shows
nothing. The assertions are therefore made on **line 242** (the last
real-data line, checked pixel by pixel at lores 430–445) and on **line
244** being wholly border, with `spr_pos`/`spr_ctl` asserted to carry
VSTART 238 / VSTOP 244. Nothing is claimed about a pixel on 243.

**No ADR silence about MC68000 behaviour arose.** This release touches
no CPU, bus or memory behaviour (D8's own last bullet), so there was no
point at which a 68000 fact had to be guessed. §6.4's stop-and-flag rule
was not triggered.

---

## 5. Gate 4 obligation 1 — how the listing was driven, and what was substituted

`node02D2`'s **sprite_display.asm was assembled from the corpus text**
with `m68k-linux-gnu-as -m68000` (a development aid; the 141 words are
committed, because `verify` must run on a clean checkout with no cross
toolchain — the R0426/R0427 procedure) and **run as a program on the
model's own 68000**, to completion, returning to the harness's sentinel.

**What was substituted: nothing.** Unlike R0427's lores and HAM
listings, this one ends in a real `RTS`; no printed ellipsis had to be
encoded. `hw_examples.i`'s symbols are not in the Authorized Technical
Ground Truth (§4.3.1) and were therefore not transcribed from memory:
`CUSTOM` = $DFF000 and every offset come from node0060's address table
(COLOR17 = $180 + 2·17 = $1A2, and so on) and the DMACON bits from
node0170's Table 7-6. **The reading is cross-checked, not trusted:** the
listing prints its own DMACON value as the literal `$83A0`, and
SETCLR\|MASTER\|RASTER\|COPPER\|SPRITE is exactly $83A0.

`node02D3`'s **sprite_move.asm was NOT assembled** — it is used as an
*oracle of limits*, not as a program: group 8 writes its two extreme
positions the way that program writes them, single bytes into `$25000`,
`$25001` and `$25002` of node02D2's own sprite structure, and lets the
next field pick them up through the Copper list the listing installed.
That is deliberate: what obligation 8 needs is the two limits' meaning
on the display, and running the bounce loop for 151 fields would assert
the same two facts far more slowly. It is recorded so Gate 4 knows the
program itself was not executed.

---

## 6. Test-authoring bugs found and fixed — recorded, never silently corrected

**Three, and none of them was an assertion that measured the wrong
thing.** This is a smaller list than R0427's eight and it is reported
with that comparison rather than as a result, because a suite that
passes on its first successful run deserves suspicion, not credit —
§7 below says what was done about that.

1. **Five `snprintf` message buffers were too small** (160–220 bytes for
   messages of up to 428). `-Werror=format-truncation` caught every one
   at compile time; all five became 512. No assertion had run yet.
2. **`code_at()` was defined and unused**, which `-Werror` refused. The
   right fix was not to delete it: `den_code` staying the PLANAR code
   through the merge is ADR-0038 D5's own sentence and had no assertion.
   A check was added to group 4 asserting `den_code` at all sixteen
   dual-playfield positions with a sprite over them.
3. **`verify` failed on a shell quoting error, not on a test.** The
   CMake `echo` line this release adds to the `verify` target contained
   an apostrophe ("the machine's first non-transitive priority
   resolver"), which `/bin/sh` reported as *Unterminated quoted string*
   — the target aborted after the structural check and before the new
   suite ran. Every other `verify` echo line in `CMakeLists.txt` avoids
   apostrophes, some at the cost of grammar ("the model first input
   surface"); that convention was not written down anywhere and is
   recorded here. Fixed by dropping the apostrophe. **This is the one
   bug that could have made a red run look green to a careless reader**,
   because the exit code was 2 and the last thing on screen was a
   screenful of `[PASS]`.

**One repository-level finding that is not this release's bug.** While
this Gate was running, a concurrent session committed R0430's keymap
corrective onto **this branch** (`192ce4d`) because the branch was the
checked-out HEAD of the shared working tree, and the same patch later
landed on `main` (`894cfdd`). The branch was rebased onto `main`
(`988bbcd`); git skipped the duplicate as already-upstream and the four
R0428 commits replayed cleanly. A working-tree edit of
`releases/R0430_Keymap_Reachability/host/validation_report.md`, made by
that session and superseded by main's own frozen version of the same
file, was **copied to the session scratchpad before being discarded**
(`r0430_validation_report_worktree_copy.md`) rather than committed here.
No R0428 commit contains an R0430 file. Recorded because
`CONCURRENT_RELEASE_PROTOCOL.md` exists precisely for this and did not
cover a second agent committing into a first agent's branch.

---

## 7. Why a first-run-green suite was not taken at face value

**Every one of the release's load-bearing rules was mutation-tested.**
A deliberately broken copy of `am_chipset.c` was built for each of
thirteen implementation mutations and four structural ones, the failing
check count recorded, and the source restored and verified
byte-identical afterwards.

| mutation | failing checks |
|---|---|
| the withdrawn **+65** sprite/window offset | 48 |
| DATA and DATB swapped in the code | 43 |
| presence ORed by pair instead of per channel | 10 |
| ATT read from the EVEN channel's CTL | 8 |
| single playfield placed by PF1P instead of PF2P | 6 |
| the HIGHEST-numbered present sprite wins | 2 |
| presence follows the display window | 2 |
| `den_hold` takes the merged colour (C-DS9 denied) | 1 |
| B = {PF1} returns R0427's combined colour (D4's rejected reading) | 1 |
| sprites shift every hires period (F-DS9 denied) | 1 |
| a CTL write cuts the current sixteen bits (node00C8's outlier) | 1 |
| the converters reset at the line boundary (C-DS7's withdrawn "cut") | 1 |
| a match while shifting does not reload (C-DS2 denied) | 1 |
| **structural:** `den_spr` assigned outside the bound guard | 1 |
| **structural:** a missing R0428 reset line | 1 |
| **structural:** a second `den_sprites` call site | 1 |
| **structural:** `den_hold` assigned from the merged colour | 1 |

**All seventeen were caught.** The four mutations that fail exactly one
check each are the four conventions whose whole content is a single
discriminating case — C-DS9, C-DS7, C-DS10 and D4's one-playfield branch
— and one check is the right number for each, because each has exactly
one observable. The 48-check and 43-check figures are the two facts
three Gate 2 attempts spent themselves on (the axis, and which
descriptor word is which bit), and they are the two the suite is most
redundant about, deliberately.

---

## 8. What `verify` actually says

```
cmake --build build && cmake --build build --target verify
VERIFY_EXIT = 0
27,997 [PASS]      0 [FAIL]
154 suite/step invocations
```

* **Baseline measured, not assumed.** `main` at `988bbcd` was built in a
  detached worktree and its own `verify` run recorded: **27,811 [PASS],
  0 [FAIL], 153 invocations.** The delta is **+186 checks and +1
  invocation**, which is exactly `182` (the new suite) + `4` (the new
  structural checks) — **no pre-R0428 suite's check count moved.**
* **`test_denise_sprites`: 182 checks, all PASS**, fourteen groups, 41
  of them flagship (`***`) assertions.
* **`tests/check_denise_structure.sh`: 11 checks, all PASS** — R0427's
  seven, untouched, plus R0428's four.
* **`tests/check_blitter_structure.sh`: unchanged and still green.**
* **`test_denise_playfield.c`: unmodified and green**, which is
  obligation 10's first clause and R-6's layer (a).
* **The RPi4 freestanding syntax check ran** and the moved
  `_Static_assert(sizeof(am_machine_t) == 1318984u)` holds.
* Every pre-R0428 suite is green. The only pre-R0428 files touched are
  `am_chipset.c`, `am_chipset.h`, `main.c`, `mmu.h`,
  `check_denise_structure.sh`, `CMakeLists.txt` and the one witness site
  `test_sprite_dma.c` — every one of them named in D8's bounds, plus
  D-1's sixth comment site inside `am_chipset.c`.

---

## 9. What Gate 4 should look at

1. **D-1, the sixth swept comment site** — the one thing outside D8's
   stated bounds. Decide whether D8 gains a sixth name by annotation,
   and put the general fact into the live register: a release-number
   grep cannot find a block comment that describes a function's inputs
   and outputs.
2. **R-4, the contradiction inside D8's own obligations 6 and 7**, and
   the reading that resolves it. Both cases are asserted; what Gate 4
   owes is a decision on whether the ADR's wording should be annotated.
3. **R-6 and R-7**, the two obligations rendered rather than executed
   literally (byte-identity as a proof plus one whole line; obligation
   8's vertical clause asserted on line 242 and 244 rather than on a
   pixel at 243 that node00BD's terminator makes invisible).
4. **R-5's substitution inside obligation 2** — the manual's own
   even-channel words fed to the odd channel so that registers 24 and 28
   arise at all.
5. **§5's note that sprite_move.asm was used as an oracle of limits and
   not executed.** If Gate 4 wants the program itself run, it is a
   bounded addition to group 8; it would assert the same two facts.
6. **The conventions this release exercises but cannot settle** —
   C-DS1's ±1 residual, C-DS2, C-DS3, C-DS4, C-DS5, C-DS6, C-DS7, C-DS8,
   C-DS9, C-DS10 — each is asserted with its own trigger named in the
   assertion message, so the Gate 5 register rows can be written from
   the test output. **C-DS6 is the one this suite cannot touch at all**:
   it is about the SUM of C-DS1 and R0427's C-DN10, and its trigger is a
   hardware trace of a sprite's edge against a bitplane edge.
7. **The concurrent-branch incident in §6.** Not an R0428 defect, but
   `CONCURRENT_RELEASE_PROTOCOL.md` has no rule for a second agent
   committing into a first agent's branch, and this Gate hit it.
8. **Performance is unmeasured**, as ADR-0038's Consequences say it is:
   `den_tick` now does eight comparisons and shifts at each of the two
   lores boundaries plus four pair evaluations and one resolver per
   period, unconditionally, on top of R0427's 24 shift-and-tap steps.
   The whole `verify` run is unaffected (`test_denise_sprites` itself
   takes well under a second), but the Core 0 line budget on the Pi 4 is
   C-DN8's own reopening trigger and belongs to the Platform Output
   milestone.
9. **Bare-Metal Target Validation was not performed and must not be
   inferred from anything above.** §S-9 of the specification records
   what it will eventually have to show — node02D2's spaceship on a real
   monitor, node02D3's bounce touching both window edges (the single
   strongest available check on C-DS1's ±1 residual), and the per-line
   cost — and the step is Francesco's alone.
