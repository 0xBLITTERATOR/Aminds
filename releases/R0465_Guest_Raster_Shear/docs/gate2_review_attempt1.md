# ADR-0026 Amendment A1 — Gate 2 attempt 1, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5 at Max
effort** (the agent's frontmatter default; the Machine Timing design-phase
Fable override is closed and the active milestone is Platform Input, so the
Gate Model Policy's ordinary rules apply — no substitution to record).

Run against commit **`f073511d`**, clean tree, revision 1 of the amendment. The
reviewer was given the artifacts and the questions, never this session's
conclusions. It modified nothing; its own re-derivations lived in the
scratchpad.

Reproduced here as returned. The session's verification of each finding and the
repairs are in `gate2_attempt1_disposition.md`.

---

## Verdict

**FAIL** — three blockers, all repairable without changing the rule. A
re-attempt should be short.

I want the release's credit on the record first, because the blockers are not
about it. **The diagnosis is correct and I re-derived it independently; the rule
is right; the arithmetic is right.** I re-implemented four spellings of the
fetch stop — today's rule transcribed from the code, Gate 0's block-enumeration
prose, A1.2's adopted rounding sentence read literally, and the scratch patch —
and swept the **full raw register range** (0..255 × 0..255, both modes, not just
the masked grid the committed checker uses): **zero divergences between the
three proposed spellings**, 552 differing windows on the masked grid, every one
hires, every one +1 word, every one span ≡ 4 mod 8, and **no lores window
changes anywhere** (provably: A1.2's rounding, applied unconditionally, equals
the patch's hires-gated rounding everywhere, so the lores no-op claim is a
theorem, not an observation). All six AHRM figures survive. I viewed the three
PNGs myself: `run_f00700.png` is sheared exactly as described, `pat_f00700.png`
renders the AmigaDOS window with "Copyright ©1987 Commodore-Amiga, Inc." and
"Release 1.3", and `pat_f03500.png` is the Workbench 1.3 screen with "887168
free memory" and both icons. The pointer evidence is in the model's own state
before any display code: `+78` on window lines with an 80-byte row and modulo 0,
`+80` patched.

**What is genuinely new.** Nothing in the architecture. This is one arithmetic
clause inside one static function — no new component, no new CPU state, no new
ownership, no new coupling, no new boundary. What is new is a *class of
interpretation*: the project sets aside a primary-source **relation** on a
window class that source never prints, using that source's own self-correction
plus admitted secondary evidence plus two non-independent emulators. That is the
thing Francesco is really being asked to ratify, and A1.8 says so plainly, which
is to its credit.

**Boundaries touched, and how.** §14.2 (Layer Responsibility) — untouched; the
change lives entirely inside `bpl_ddf_window` in `src/machine/am_chipset.c`.
§14.3/§14.4 (No Leakage / HAL) — untouched, and correctly so: the symptom
arrived through the display sink, and A1.6(F) refuses to treat it as a Platform
Output convention because the wrong quantity is a *fetch* quantity in the
model's own state. That is the right side of the line. §15.6 (State Ownership) —
unchanged; no field added, memcmp determinism untouched. §16.2 (Component
Isolation) — unchanged; the NULL-storage bench posture is unaffected. §16.3 (No
Hidden Coupling) — the one coupling that moves stays single-spelled: both
consumers call `bpl_ddf_window` (`:4097` fetch tick, `:9562` engine-profile
class — I verified these are the only two call sites), so the R0396
two-spellings hazard does not reappear. §7.3 — Historical Fidelity is the
deciding axis and outranks the convenience of leaving ratified text alone;
correct ordering. The one place fidelity is in tension *with itself* is B-1.
§24.2 — this is a controlled redefinition of validated behaviour, declared in
substance but not labelled (C-8).

**Does it need a new ADR? No — and here is why, since "no new ADR" is a
conclusion to justify.** §7.5 attaches ADRs to *significant architectural
decisions*. Nothing architectural moves: the decision belongs inside ADR-0026
Decision 3, which already owns the DDF→colour-clock mapping, and splitting one
rule across two documents is precisely the cross-artifact drift this ADR's own
history (and the counter at `am_chipset.c:192`) exists to prevent. The project's
established instrument is the in-place amendment with its own blind Gate 2 and
Francesco's ratification — ADR-0027 A1, ADR-0031 A1, ADR-0036 A1, ADR-0056
A1/A2. A1's structure matches those precedents. The amendment route is correct.

**Does this send the release backward?** Not in scope, but two repairs must
reach the **Gate 0 record** and not only the ADR (C-4, C-5, and B-1's
disclosure). R0410's third Gate 2 attempt failed on exactly this shape — a
repair applied where the reviewer pointed and not where the same claim also
lives — and the sprite release later read the unrevised record. Gate 1 must
additionally carry B-3 and C-1.

---

## Blockers

### B-1 — A1.3.5 misrepresents the NF-1 argument it claims survives, and the amendment re-incurs it. node0092's DDFSTOP sentence becomes inoperative exactly at the AHRM's own hires DDFSTRT.

R0410's attempt-2 NF-1 had four supporting arguments. Its **second** was
explicitly about DDFSTOP, not DDFSTRT
(`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt2.md:84`): *"`node0092` …
'bit H3 only respected in Hires Mode' is stated for **DDFSTOP** as well as
DDFSTRT. The design honours H3 in the mask and then quantizes the window to 8,
which makes DDFSTOP's H3 bit inert in most alignments."* I verified node0092
carries identical rows for both registers: `Bits 7-2 - pixel position H8-H3 (bit
H3 only respected in Hires Mode.)` appears at DDFSTRT and again at DDFSTOP.

A1.3.5 answers: *"H3 stays respected in the mask, so the `$3C` versus `$38`
anchor still matters (node0092)."* That defends **DDFSTRT's** H3 and drops
DDFSTOP's — the half NF-1 actually raised.

Measured, over every valid hires window (my sweep, split by DDFSTRT's own H3
bit, which is bit 2 per node002C's `H8..H3 = bits 7..2`):

| DDFSTRT | rule | DDFSTOP's H3 inert | live |
|---|---|---|---|
| H3 clear (e.g. `$38`) | today / amended | 0 / 0 | 300 / 300 |
| **H3 set (e.g. `$3C`)** | today | 0 | 276 |
| **H3 set (e.g. `$3C`)** | **amended** | **276** | **0** |

Worked: at DDFSTRT `$3C` — the AHRM's own *normal high resolution DDFSTRT*
(node0072) and Kickstart's — today gives `$D0` → 39 and `$D4` → 40; the
amendment gives **40 and 40**. DDFSTOP's H3 bit stops having any effect on the
word count, in every window, at the start value the manual itself prescribes for
hires.

**I am not asking for the rule to change,** and the reason is arithmetic:
`$3C/$D4` = 40 is printed (node02CD, node0085's Table 3-14), so keeping
DDFSTOP's H3 operative at `$3C` *forces* `$3C/$D0` ≠ 40 — i.e. the shear. The
two cannot both be had. There is also a defensible narrowing available:
node0092 says the bit is *respected* (decoded, unlike lores where it is masked
away), which is not the same claim as "it changes the word count" — and the
amendment does keep it in the mask.

What fails Gate 2 is that A1 asserts the opposite of the situation instead of
making that argument. Under the Gate 0 Protocol's **B-iv**
(`docs/guides/GATE0_RESEARCH_PROTOCOL.md:277-281`) a reopened resolution may
"never silently inherit half of the outlier's sentence", and under §6.4 a
primary-source tension may not be recorded as absent. Repair: state the tension,
argue the narrowing explicitly, and fold it into **I-8** — whose hardware
trigger already covers it.

### B-2 — §6.4: all three WinUAE anchors in A1.3.6 point into a commit that is not the one pinned, and the quoted formula does not exist in the pinned file.

A1.3.6 cites *"WinUAE 5.0.0 (`975a167c`, `custom.cpp`)"* with `:9310-9350`,
`:9455-9490`, and quotes *"the summary formula at `:10437` is
`units = ((stop − strt) + 7)/8 + 1`"*. Both pinned checkouts are on this
machine, so I checked. In **`975a167c`**: line 10437 is **empty**; `:9300-9360`
and `:9450-9495` are blitter register handlers (`BLTBDAT`, `BLTCDAT`,
`BLTAMOD`…`BLTSIZH`); and a tree-wide search for that formula returns only
`zfile.cpp`, `sana2.cpp`, `fdi2raw.cpp`, `disk.cpp`, `drawing.cpp`, `debug.cpp`,
`qemuvga/`, `pcem/`, `od-win32/` — never `custom.cpp`.

All three anchors belong to the **other** pinned checkout, `d9a702b5`, where
`:10437` is:

```c
int len = ((stop - ddfstrt) + fetchunit - 1) / fetchunit + 1;
```

and the OCS DDFSTOP trigger setting `ddf_stopping = 1` sits at `:9455-9492`.
This is a mix-up between two local trees, not invention — but as cited, the
named document does not carry the claim at the cited place, which this project
treats as blocking (Francesco's ruling of 2026-09-06; R0462's Gate 2 attempt 3
blocked on exactly this shape, "two ADR-0031 anchors off").

**The substance survives and the repair is mechanical re-anchoring inside
`975a167c`:** `fetchunits[] = { 8,8,8,0, 16,8,8,0, 32,16,8,0 }` at `:1761`
(8-CCK unit in OCS lores *and* hires — the claim holds); the
round-up-to-the-unit-grid at `:2123-2125`,
`starting_last_block_at = (fetch_cycle_at_stop + fetchunit - 1) & ~(fetchunit - 1)`,
plus `lastfetchunit`; the same shape in the SPEEDUP path at `:4970-4972` (`ddf2`
rounded up, `ddf3 = ddf2 + fetchunit` — the one further unit);
`bpl_dma_normal_stop` at `:4782` with the `ddf_stopping` 1→2→stop sequence at
`:4830-4840`; `HARD_DDF_STOP 0xd8` at `:1864`. One accuracy note for the
rewrite: `d9a702b5`'s `len` computes `l->bpllen`, a stored-bitplane-data length
inside `LINETYPE_BPL`, not the engine's stop rule — describe it as such rather
than as "the summary formula".

**The vAmiga citation, by contrast, verifies clean** and needs no repair:
`Core/Components/Agnus/Sequencer/SequencerBpl.cpp:31`
(`sigRecorder.insert(ddfstop, SIG_BPHSTOP)`), `:210-230` (`stopreq` → `lastFu`
at a unit boundary, `bprun = false` at the next), and OCS `fetchUnitSize = 1` in
lores, hires and shres (`:555`, `:574`, `:590`), with
`cntMask() = fetchUnitSize * 4 - 1` and `cnt` advancing on odd `j` — an
8-colour-clock unit, exactly as A1 states.

### B-3 — The blast radius is incomplete: the test's own DDF oracle implements the superseded rule and is not declared.

A1.5 and `research_gate0.md:284` declare one test change:
*"`tests/machine/test_bitplane_dma.c:949`: group 5's row `39u` → `40u`"*. But
group 5 checks that figure against the test's **own oracle**, not against the
machine alone (`tests/machine/test_bitplane_dma.c:962`):

```c
CHECK(ddf_units(k_cases[i].hires, k_cases[i].strt, k_cases[i].stop) == k_cases[i].figure, ...)
```

and `ddf_units` at `:270-285` transcribes today's rule
(`n = (stop - start)/unit + 1`, plus the hires unit), deliberately so — its
header says *"A test that took its expectation from am_chipset.c would prove
nothing"* (`:51`). Change `:949` to `40u` and leave `:270-285` alone and group 5
**fails**: the oracle returns 39.

The undeclared radius is therefore: `ddf_units` (`:270-285`), the rule statement
in its header comment (`:244-254`), the file-level description (`:46-51`), and
`ddf_end` (`:288-296`), which derives from `ddf_units` and feeds groups 1 and 3
at `:490` and `:734`. Those two call sites use `$38/$D0` lores and `$3C/$D4`
hires, so their *values* do not move — but the oracle must still be corrected
coherently. This is the "blast radius is itself a completeness problem" lesson
(Gate 0 Protocol, Family A founding case 5), in a document that says the radius
was "swept, not recalled".

---

## Conditions

**C-1 — A1.2's sentence diverges from the intended arithmetic at the CC-15
boundary; the existing acceptance case cannot catch it.** Read literally — *"The
masked-clamped DDFSTOP is first rounded up … to
`DDFSTRT + ⌈(DDFSTOP − DDFSTRT)/8⌉ × 8`"* — an **inverted** hires window is
rounded into validity. DDFSTRT `$3C`, DDFSTOP `$38`: span = −4, ⌈−4/8⌉ × 8 = 0,
rounded stop = `$3C` ≥ start, so the window claims 2 words per plane where
CC-15 today claims nothing. The measurement is safe only because
`scratch_patch.txt` sits *after* the CC-15 early return in `bpl_ddf_window`
(`src/machine/am_chipset.c:3956-3987`, the `if (stop < start)` branch). A1
states CC-15 is untouched; the text must say the rounding applies only to a
window still valid after the clamp. The existing CC-15 case is **lores** —
`tests/machine/test_bitplane_dma.c:1458-1466` uses `default_setup`, which sets
`hires = 0` (`:385`), with `$D0/$38` — where the rounding is a provable no-op.
Add a hires inverted case.

**C-2 — A1.5's cost figure is wrong except at BPU ≥ 4, and A1.8(3) repeats it to
Francesco.** From the hires cell table `[4,2,3,1]` and the claim site
(`src/machine/am_chipset.c:4097-4205`, `bpl_claimed` set only on an actual
fetch), the extra unit at hires `$3C/$D0` adds **min(BPU, 4)** claimed colour
clocks, not 4: BPU 1 → 39→40; BPU 2 → 78→80; BPU 3 → 117→120; BPU 4 → 156→160.
At Kickstart's own **BPU = 2** the arbiter sees **+2**, not +4. "+1 word per
plane per line" is right; "4 more colour clocks claimed per line" is the
*window's* widening. The qualitative half ("odd cells only at BPU ≤ 2, even
cells too at BPU 3–4") is correct — I confirmed even-cell claims are 0 at BPU
1–2 and non-zero at BPU 3–4. Restate as "+1 claimed colour clock per active
plane per line (up to four)".

**C-3 — Two of the "six printed figures" are derived, not printed, and the
argument turns on that distinction.** node0089 prints `DDFSTRT = $0030` and
*"DDFSTOP remains unchanged"* — no word count; **21** comes from node008C's
extra word or the relation. node008C prints **no register value and no number at
all**: *"Fetch one extra word per horizontal line and start it 16 pixels before
the normal (unscrolled) data-fetch start."* Both `$38/$D4` and **41** are
derived through F-BP2's 16-pixels = 4 hires clocks. A1.3.3 labels both rows
"(printed)" and A1.8 says the amendment "keeps every printed figure". R0410's
own artifacts were careful here — `tests/machine/test_bitplane_dma.c:950` and
`releases/R0410_Bitplane_DMA/host/validation_report.md:207` both say "(F-BP2 +
F-BP13)". Relabel; the derivation is sound and independent of the relation being
set aside, which is worth saying.

**C-4 — The "zero nodes contain both `$3C` and `$D0`" sweep cannot establish
what it is used for.** The AHRM writes DDF values zero-padded
(`MOVE.W #$003C,DDFSTRT`), so a literal `$3C` + `$D0` search cannot match a node
printing the pair in the manual's own spelling — it could not have detected the
counterexample it was run to exclude. I re-ran it with `\$0*3C` / `\$0*D0`:
**three** nodes match. I read all three and **the conclusion holds** — node0072
pairs `$38/$D0` (lores) with `$3C/$D4` (hires); node0085's Table 3-14 puts them
in different columns; node02D1's `$3C` hits are the HAM fill constants
`$CF3CF3CF`/`$3CF3CF3C`, its DDF pair being `$38/$D0`. Record the corrected
sweep (Family A, the A-iv-ter spelling lesson).

**C-5 — The Gate 0 record's "cannot discriminate" reason is arithmetically
false.** `releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:157-158`:
*"Every hires pair the manual does print — `$3C/$D4` = 40, `$18/$D8` = 49,
scroll `$38/$D4` = 41 — has span ≡ 0 mod 8."* `$D4 − $38 = 156 ≡ **4** mod 8`.
The conclusion survives for a different and better reason: at `$38/$D4` the
rounded stop lands exactly on the `$D8` clamp, so both rules give 41. The
corrected sentence is *stronger* — one printed hires pair does have span ≡ 4
mod 8 and still agrees.

**C-6 — The adopted form's equivalence is asserted, not shown.** A1.2 claims the
session "enumerated blocks under that prose and compared against the rounding
form over every legal window in both modes".
`releases/R0465_Guest_Raster_Shear/docs/analysis/ddf_rule_check.c` implements
today's rule and the **block** form only; A1.2's adopted rounding sentence
appears in no committed artifact. The claim is **true** — I implemented all four
spellings and found zero divergences over the full raw range — but as it stands
the ADR's load-bearing equivalence rests on an unshown check. Commit the
comparison or cite one. Related: the committed checker sweeps only the masked
grid (`strt`/`stop` stepped by 4 or 8 from `$18`), never raw register values.

**C-7 — I-8's registration names no destination file.** A1.7 gives the rows but
not where they go. CC-14/CC-15/CC-16/SRC-1 currently live in
`CUSTOM_CHIPSET_MILESTONE_STATE.md:598` and
`HISTORICAL_BOOT_MILESTONE_STATE.md:205`, both closed history; the active
register is `PLATFORM_INPUT_MILESTONE_STATE.md` ("Register — the rows this
milestone owns", `:61`). ADR-0026's own Consequences name the file for every row
it adds. Name it — every residual needs owner and trigger *in the live
register*.

**C-8 — §24.2 is not invoked.** The amendment redefines validated machine
behaviour (group 5's frozen 39, and the claimed slots of every hires span ≡ 4
mod 8 window). ADR-0026's own Amends block declares its redefinitions "(§24.2
controlled redefinitions, all declared)"; A1's "Amends:" line does not. Add the
declaration.

---

## Minors

- **m-1** — A1.3.7 identifies the secondary evidence as "Kickstart 1.3 v34.5 on
  an A500" without the sha256 the admitted class requires. The hashes exist one
  document away: `releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md:14-15`
  (ROM `ee05862d…`, ADF `921ccb7e…`). Cite them.
- **m-2** — A1.3.2's appeal to *"this ADR's own revision-1 history … 'failing
  its own hires anchor (39≠40)'"* concerns a different window: attempt 1's
  blocker was that rev 1's rule produced 39 for the **printed** anchor
  `$3C/$D4`, which must be 40
  (`releases/R0410_Bitplane_DMA/docs/gate2_review_attempt1.md:15`, `:28`). It is
  not precedent for changing an unprinted window from 39 to 40.
- **m-3** — A1 carries no "future implications" element (§7.5's fifth); I-8's
  trigger only partly covers it.
- **m-4** — Measurement comparability is undeclared: at BPU 2 the Kickstart
  workload gains ~512 fetches per frame (2 planes × 256 window lines), so any
  reading taken on that workload before this change is not comparable after it,
  under the identical-workload rule. I found no DDF literals anywhere in
  `src/hal/`, so the RTF-3 stage's own criterion appears unaffected — state that
  rather than leave it inferred.
- **m-5** — A1.3.6 calls the `d9a702b5` line "the summary formula"; in context
  it computes a stored-bitplane-data length, not the stop rule. Folds into
  B-2's repair.

---

## Two things worth keeping on the record, in the amendment's favour

**The `$D8` guard is load-bearing for Decision 2 and A1 does not notice.**
Because the rounding is suppressed when it would exceed `$D8`, `last ≤ $D8` and
`end = last + 4 ≤ $DC` always — so D2's "the `$D8` clamp ends every window by
`$DB` in hires" and its defensive-and-unreachable line-wrap backstop survive
untouched. Without that guard the window would reach `$E0` and D2's bound would
silently become false. Worth one sentence in A1.2, because it is the clause that
keeps a ratified property true.

**The honesty of the source reasoning is, on the whole, real** — and question 4
deserves a direct answer. The record does argue rather than assert on its
central move: it states plainly that the pair is never printed, that the
relation is falsified by the manual itself at its own printed extreme, that the
two emulators are one shared rule seen twice, and it discloses the dissent at
`$18/$D8` and confines it. That is better discipline than the R0410 record it
replaces. The three places it falls short are B-1 (the one primary-source
tension it denies instead of arguing), C-3 (printed-vs-derived inflation, in the
very distinction the argument rests on) and C-5 (a false reason for a true
conclusion). Repair those and the reasoning is sound enough to carry the
decision.

---

*Presented as a recommendation for Francesco's approval, not as a completed
gate-pass. Final authority over architecture and release approval rests with him
(Manifest, Human and AI Collaboration; Roadmap §3). Nothing in the repository
was modified by this review.*

**Files read (absolute paths):** `docs/adr/0026-bitplane-dma.md`;
`releases/R0465_Guest_Raster_Shear/R0465_Guest_Raster_Shear.md`,
`docs/research_gate0.md`,
`docs/analysis/{ddf_rule_check.c,ddf_rule_check_result.txt,shear_probe.c,scratch_patch.txt}`,
`docs/evidence/{run_lines_f00700.txt,pat_lines_f00700.txt,run2_copper_f00700.txt,run_f00700.png,pat_f00700.png,pat_f03500.png}`;
`src/machine/am_chipset.c`; `include/aminds/am_chipset.h`;
`tests/machine/test_bitplane_dma.c`;
`releases/R0410_Bitplane_DMA/docs/{gate2_review_attempt1.md,gate2_review_attempt2.md,gate2_review_attempt3.md,bitplane_dma_design.md}`,
`host/validation_report.md`, `specs/bitplane_dma_implementation.md`,
`tests/README.md`;
`releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md`;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
`Aminds_Development_Manifest_v1.3.md` (§6.4, §6.5, §7.2, §7.3, §7.5, §11.1,
§24.2, §28.3); `Aminds_Strategic_Roadmap_v1.5.md` (§9 Platform Input, §12);
`{PLATFORM_INPUT,HISTORICAL_BOOT,CUSTOM_CHIPSET,CPU}_MILESTONE_STATE.md`,
`CORRECTNESS_CAMPAIGN_STATE.md`; `docs/adr/` (index; 0027 and 0036 amendment
shapes); the AHRM node cache (746 nodes; read 0072, 0085, 0089, 002C, 0092,
008C, 02CD, 02D1); WinUAE `975a167c` and `d9a702b5` and vAmiga `db1d4e5a`.
