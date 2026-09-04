# R0433 — Gate 3 implementation notes (the Denise quiescence gate)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0433-denise-quiescence-gate`, cut from `main` at
**`026a8d8`**. **Four commits, the shape ADR-0042 D4 makes mandatory
plus the one mutation testing forced. Not merged, not pushed.**

| commit | what | parent |
|---|---|---|
| `e0cfef8` | the suite and **twenty-three goldens, generated from the pre-change engine** | **`026a8d8`** — the last commit before any engine edit |
| `d9381e4` | the gate (ADR-0042 D1–D5) | `e0cfef8` |
| `87c39ec` | scenario **(iv-b′)** and its golden, also from the pre-change engine — the mutation gap of §5 | `d9381e4` |
| (this commit) | the sweep, the ADR annotations, these notes | `87c39ec` |

**A note on the branch point, recorded rather than silently taken.** The
Gate 3 instruction named `main` at `86c01be` (the R0432 merge). `main`
had since advanced one commit to `026a8d8` (R0432's Gate 5 freeze), and
the branch was cut from that. `git diff --stat 86c01be 026a8d8` touches
`docs/adr/0041-audio-quiescence-gate.md` and
`releases/R0432_Audio_Quiescence_Gate/docs/adr_history.md` and nothing
else: `src/`, `include/` and `tests/` are byte-identical between them.
The goldens' provenance claim is about which ENGINE wrote them, and that
engine is the same either way.

**Authority followed (§11.1):** Manifest →
`R0433_Denise_Quiescence_Gate.md` → **ADR-0042, RATIFIED by Francesco
2026-09-04 ("i ratificate, go ahed"), as it stands after Gate 2 attempt
2** → the acceptance tests → the code. ADR-0042 is the specification;
nothing here overrides it, and where it could not be followed literally
the departure is named in §3.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0433,
decided once by Gate 0's dependency analysis. Both settings files were
read, not assumed: this repository's `.claude/settings.json` carries a
`permissions` block and **no model pin**; the user-level
`~/.claude/settings.json` carries exactly three keys — `permissions`,
`"model": "opus"` and `agentPushNotifEnabled` — and **no `fallbackModel`
and no `effortLevel`**, so the effort actually applied cannot be
observed from inside the session and is recorded as **unobserved**
rather than claimed. This is the thirteenth consecutive record of it,
and it means `CLAUDE.md`'s claim that the user file "already forces
`effortLevel: max` globally" remains untrue of the files as they stand.
No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone, and ADR-0042 D5 obligation 9's target figure is
explicitly owed to RTF-3's shared campaign, his session. **The release
is NOT declared frozen**: Gates 4 and 5 remain separate, explicit steps.
The branch is not merged and not pushed.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any test or implementation code:
   `releases/R0433_Denise_Quiescence_Gate/specs/denise_quiescence_implementation.md`.
   It restates ADR-0042 D1–D5 by D-number, adds only the code-level
   rendering, marks **[READING]** every place the ADR was silent (R-1 to
   R-9), and its S-8 defines the acceptance groups and names the
   Bare-Metal Target Validation this release will eventually need
   without performing it.
2. **Acceptance tests and the goldens next** (`e0cfef8`), against a
   surface that did not exist yet. That commit **does not build on its
   own, deliberately** — the check mode reads two fields the engine does
   not have — and its message says so; the R0428/R0429/R0431/R0432
   precedent.
3. **Implementation** (`d9381e4`), inside D5's bounds.
4. **Mutation testing, the scenario it forced** (`87c39ec`), **the
   sweep, the three Denise ADRs' annotations, ADR-0042's own Gate 3
   annotation and these notes** (this commit).

## 2. The goldens: provenance, determinism, hashes

**Parent of the goldens' commit: `026a8d8`**, with `src/` and
`include/` untouched by this release and containing **zero occurrences
of `den_pf_quiet`, `den_spr_quiet` or `AM_RESEARCH_SKIP`** (all three
verified by grep, the third because R0432's Gate 3 was nearly poisoned
by a stray checkout of `research/rt-fidelity`, which carries engine
instrumentation).

The generator is the suite itself compiled with `-DAM_R0433_PREGATE`,
under which the two flag accessors return 1 and **check mode refuses to
run** (exit 2, with the reason printed). Nothing else differs, neither
accessor writes machine state, and no check-mode group runs under
`--generate`, so the record stream cannot depend on the macro. The
goldens are re-derivable by anyone:

```
git worktree add <dir> 026a8d8
gcc -std=c17 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -O1 \
    -I<dir>/include -DAM_R0433_PREGATE -DAM_SOURCE_DIR='"<dir>"' \
    <dir>/tests/machine/test_denise_quiescence.c <dir>/src/machine/*.c -o gen
./gen --generate <out>
```

**Determinism, shown before anything was frozen:** generated twice into
two directories from the same build and diffed — identical, byte for
byte.

**And the provenance was RE-DERIVED, not merely asserted.** When
scenario (iv-b′) was added (§5), the whole set was regenerated from a
worktree at `026a8d8` with the enlarged suite, and **the twenty-three
already-frozen goldens compared byte-identical to the committed files**;
only `denise_state_sprwrap.golden` was new. R0432's Gate 3 had to make
this re-derivation to repair a provenance doubt; here it fell out of the
work and is recorded as the stronger evidence it is.

**sha256 of the twenty-four frozen goldens:**

```
40b76539ca03546b52010dc4d46b4e44e0c8bbc0c8b575ae7dc4a241fabb006d  denise_state_bpuraise.golden
98b425c1f2cc43e6a526223e3b920510461dcd8c9d65342d86486a60c45df565  denise_state_clxidle.golden
fb1a209a1a0a56121b8fdf440d5e34ce46cc1e4e8a13751df7140e7356b21938  denise_state_clxsweep.golden
2f1226541e33c17b1a13909b00a9c232332473c9ece2788b2de5a1c329790944  denise_state_color00.golden
c22bddfdbede7e5395b091dba0e73bc05741246eb6f0efa138ac6322a039216c  denise_state_dmawake.golden
a9ea49739e5219d48d39c437c396d3241c336b34df2ffee6d0581cb31aae2fd1  denise_state_ham.golden
122c22e0679d6b8d34ae1f5c9552c6bb3b1c33134d2bc7e8356c3cfac353a45b  denise_state_hires0.golden
114714d89bd9ff9d70994f3c74967b683c97043b7c480e87ad884cf9be8c1ab2  denise_state_hires1.golden
7710d9c58fc21d7362e33ea533e4d8585e98c35607380cb47f34d1d533f1d2b2  denise_state_idle100.golden
f4742d47f5c4e2fd26f18ab4a3dad96153f642eb177336b95e452a66bacf0ba9  denise_state_lores.golden
434a83ef186c5816624313c88447563bf99918474ad0727c059f8e896745fea3  denise_state_ntsclong.golden
9737f0e4bc0e078d7696e042864cf5dd6abbc767ace10a7187502abf8b11511f  denise_state_pal313.golden
c03236fc81f426dbcc4d3f4ff12126aff479efc1abea5e3faf602c4ad853a63d  denise_state_pfdual.golden
9aa1fd469ba55043646d214ea130414d3dc995f637faee8afd7c7488ddd7c448  denise_state_pfham.golden
c2b60b9a14ebde61584a213bca5e804bf3265daf921b4787234113b631757d1d  denise_state_pfprobe.golden
4b18875c35d6b0424920ce3c367c80e4a12ca6076e58e28fedc4fa696f62846d  denise_state_pfscroll.golden
09c71a53c2bfe87b217ba268d3aa57d7ff443e19c9a384154197c40f4c79041b  denise_state_rundry.golden
339a96a5eb35c684301a083305cffe061547fed17483b872f75f41b8eaad7606  denise_state_sprarm.golden
7db214909b98b1290b4b99c2c84f540b2bfe68b4fa876d967d10254a9ca0ba45  denise_state_sprctlmid.golden
6897349b5274018c05cb7772dcd2d60c2e1388d947ddf377b3734c8d84407bde  denise_state_sprmerge.golden
c22e4eaa2b2a60d98eae79f8837418f686e5772863db621672500e4c25c7369f  denise_state_sprmove.golden
f7e4e4b144047f9097a8973da2d1242ffd13112e75e9dd247e5a46d8196c1df8  denise_state_sprpri.golden
0bb744ca2303a701376999a54005e61c438aa4ff7e4e61f15e4d987153a1ef8d  denise_state_sprwrap.golden
3f7343e5fdcb086715fdfc216e26fb90e46d61f6f2a71c57dad21298eb6c10e0  denise_state_window.golden
```

**90,624 records in total, 4.3 MB of text.** The 100-frame idle run is
62,400 of them (31,200 per-clock samples plus 31,200 published lines),
sampled once per line as D4 requires; every scenario is far inside D4's
two-PAL-frame bound.

Two witnesses worth quoting from the frozen bytes, because they are the
facts the ADR's two Gate 2 attempts turned on:

* **B-1** (`denise_state_dmawake`, published line `65`): with BPLEN
  turned on mid-line 101, the line carries real pixels. Under the Gate 1
  draft's invalidation — at the BPL1DAT register case alone — this line
  would have been a single run of COLOR00.
* **The two LOF arms** (`denise_state_hires0` line `2c` vs
  `denise_state_hires1` line `2c`): the same listing, the same line
  number, two different pictures, because node02CD's own `MOVE.W 4(A0),D0
  / BPL` arm test reads VPOSR's LOF bit and the listing sets LACE. R0427
  could only ever see one of them; R0431 corrected that, and both are
  frozen here.

## 3. Deviations (rule 14)

**D-1 — `am_chipset_init` gains the two lines, although ADR-0042 D1
names reset only, and the fifteenth structural check therefore enforces
THREE setting functions rather than D5's predicted two.**
`am_chipset_init` does not call `am_chipset_reset`; it memsets the
struct and then writes every field whose canonical value is not zero
(`ser_tsr`, `pot_open`, `pot_pin`, `joy_pins`, `ser_rxd`, `ser_rx_prev`
and R0432's `aud_quiet`). Flags of 0 after init would still be SOUND and
would converge — the playfield half after one tick, the sprite half
after at most one line — but D1's own placement argument is that two
machines in the same state carry the same flags at every instant, and
that is exactly what the sibling lines exist for. This is R0432's
ratified deviation D-1, applied unchanged. The check names all three
functions (`am_chipset_init`, `am_chipset_reset`, `den_tick`); the
constraint it exists to protect — one clear site per flag, at the right
site, and a spelled reset line — is unchanged by the count.

**D-2 — `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` are NOT edited.**
D5 puts them in bounds so that the **measured** figure, whatever it is,
is what they state. Measured, three ways:

| toolchain | `sizeof(am_machine_t)` | `sizeof(am_chipset_t)` |
|---|---|---|
| host `gcc` | **1,319,000** (unchanged) | **8,056** (unchanged) |
| `aarch64-linux-gnu-gcc` | 1,319,000 (`_Static_assert`) | 8,056 (`_Static_assert`) |
| `aarch64-none-elf` (`build-rpi4`) | 1,319,000 — `main.c`'s own assertion compiles green | — |

`offsetof(am_chipset_t, den_cur)` is **8,048**, so `den_cur` was the
last live byte of an 8,056-byte struct and seven bytes of tail padding
followed it; the two new bytes land there. **Erratum 3b's registered
trigger ("the next release that touches `src/hal/rpi4/`") therefore does
NOT fire** — stated, as D5 requires, and not silent. Editing those files
would have been a change with no reason (§6.5).

**D-3 — the two state files are NOT touched at Gate 3.** D5 lists
`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d as this release's interim live
register, and the Consequences specify the rows (the RTF-milestone
naming row, "R0433 — target figure owed" on the RTF-3 campaign row, and
the annotation of ADR-0039's "No early-out on the continuous collision
path" row at ~line 503). The release document's own Gate plan assigns
those to **Gate 5**. Writing them now would duplicate or pre-empt that
step. **The ADR-0039 annotation itself IS done here, in the ADR** (§7);
only the state file's row is left. Recorded so Gate 5 does not find them
already done, or half done.

**D-4 — the goldens live under `tests/machine/frozen/`, not D4's
`tests/machine/golden/`.** ADR-0041 carried the identical discrepancy,
R0432's Gate 3 chose `frozen/` (its deviation D-4), and R0432's **Gate 5
froze that choice into ADR-0041's clean text**. `frozen/` is therefore a
settled convention with a ratified precedent, and it is also where the
project's one older golden lives (`tests/execution/frozen/rulez68k.golden`).
The stale mention in ADR-0042 D4 is Gate 5's clean-text step; Gate 3
does not edit ratified decision text.

**D-5 — one scenario was ADDED beyond D4's list, and the reason is a
defect in D5 obligation 10's own prediction.** See §5. This is the
substantive deviation of the release and it is the one Gate 4 should
read first.

**No MC68000 behaviour was uncertain at any point.** This release
touches no CPU instruction, no addressing mode, no CCR and no exception.
The only 68000 code involved is Commodore's own four listings, used as
programs, and they are the arrays the R0427/R0428 suites already carry.
§6.4's stop-and-flag rule was not triggered: every hardware fact used is
one of F-DQ1–F-DQ5 or a finding of ADR-0037/0038/0039, and where the
model's own behaviour was the question the oracle is the pre-change
engine's own output.

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

* **R-1 — where the two fields sit.** After `den_cur`, at the end of the
  struct — "after `den_hist`" as D1 requires, and MEASURED to be free
  (D-2). Every existing field keeps its offset, so both frozen prefix
  `memcmp`s (`test_timing_master_clock.c:919`,
  `test_denise_collisions.c:1252`) keep their meaning and are untouched.
* **R-2 — the init lines** (deviation D-1).
* **R-3 — the SPRx clear sits BEFORE the inner `switch`.** The only
  position that is one statement for all four register kinds. Clearing
  early is always sound.
* **R-4 — the two re-derivations only ever SET, never assign 0.** An
  assignment form (`flag = predicate ? 1 : 0`) would be identical in
  behaviour and would put a `= 0` for each flag inside `den_tick` —
  precisely the site check (15) exists to forbid. Guarded on
  `flag == 0` and setting only, `den_tick` is a setter and the check is
  exact. It also keeps the mutation "the sprite re-derivation at every
  clock" a one-line change rather than a rewrite.
* **R-5 — `den_collide`'s closed form is an `if/else` around the
  existing evaluation, with the SINGLE existing store after it.** An
  early `return` after its own store would have been a smaller diff and
  a THIRD `clxdat` writer, which check (14) forbids and which D3
  explicitly rules out ("one `hits`, the ONE store"). The existing block
  is therefore indented one level; nothing inside it changed.
* **R-6 — the goldens' home** (deviation D-4).
* **R-7 — the published buffers are RUN-LENGTH ENCODED in the golden**,
  `value*count` per maximal run, left to right. This is lossless and
  canonical — a sequence has exactly one maximal-run encoding, so two
  encodings are identical iff the two buffers are — and it is what keeps
  the artifact proportionate: an idle published line is one run of 908
  rather than 908 numbers, and the 100-frame idle scenario costs 2.8 MB
  instead of ~300 MB. D4 requires "the three published buffers over
  `den_done_units` entries"; that is exactly what is recorded, in a
  different spelling.
* **R-8 — where a scripted register write lands.** R0432's R-6
  unchanged: the script runs BEFORE the colour clock's `am_bus_elapse`
  and writes through `am_chipset_custom_write`, which costs no machine
  time; the record is taken AFTER the elapse.
* **R-9 — the listing scenarios have their own driver, and it switches
  at the RTS.** Two of the four listings return (the lores and HAM
  ones, through the `RTS` this project substitutes for their printed
  `BRA ....` ellipsis, and node02D2's own real one), and from that
  moment the display is driven by the Copper list and the DMA channels
  they left running. Stepping the 68000 past the harness's sentinel
  would execute whatever chip RAM holds at `HALT_ADDR` — which is what
  the three Denise suites avoid by switching to the bus at exactly that
  point. `advance_one()` does the same: `am_machine_step` while
  `cpu.pc != HALT_ADDR`, `am_bus_elapse` after. The hires listing never
  returns and is stepped throughout, or its own VLOOP stops servicing
  VERTB. **This was found by reading the first `sprmove` golden**, in
  which the spaceship appeared in one field and never again.
* **R-10 — listing scenarios sample once per LINE.** One 68000
  instruction is the finest granularity `am_machine_step` exposes, so a
  per-colour-clock record is not available while a program runs; the
  per-line record is, and it is the one that carries the picture. Stated
  because it means `den_spr_quiet`'s liveness check has no instants to
  look at in those five scenarios, and the suite reports the count it
  saw rather than passing vacuously.
* **R-11 — `-DAM_R0433_PREGATE` makes the accessors return 1, not
  R0432's 0.** 1 is the honest value for an engine that has no gate: it
  always ran the path a quiescent engine would skip. Neither value is
  asserted on, because check mode refuses to run under the macro and
  returns 2 with the reason printed.

## 5. Test-authoring bugs found and fixed — recorded, never silently corrected

**Two, and the second is the more important half of this release's
evidence.**

### (a) The CLXCON sweep ran on a window that was open for barely half of every line

G5 walks all 4,096 combinations of CLXCON's six ENBP and six MVBP bits
against the rule computed independently from node0025 and node0026, one
colour clock per combination, and it **failed on its first run**. Not
because of the closed form: because the group had opened with an
*unprogrammed* machine and never widened the window. The reset window —
DIWSTRT = DIWSTOP = 0 — is HSTART 0 and HSTOP **256 lores positions**,
so its four periods are in the window only while `2·hpos < 256`, i.e.
for colour clocks 0..127 of a 227-clock line. On the other 99 clocks
`den_collide` returns at its `in_window` test and CLXDAT stays 0
whatever CLXCON says — and a sweep that steps one colour clock per
combination walks straight through them. The fix is two register writes
(DIWSTOP $00FF is HSTOP 511, past the 454 positions a line has) with the
arithmetic stated in the comment, so the next reader does not
rediscover it.

### (b) The mutation ADR-0042 D5 predicted would be caught was NOT, and the ADR's own reasoning is what explains why

Applied to the finished implementation, **"the `spr_out` term dropped"
survived with ZERO failing checks** across all five affected suites —
including scenario (iv-b), which D5 obligation 10 names as its witness.

The cause is not the mutation and not the implementation. It is the
PLACEMENT D2 chose, working exactly as designed: the sprite flag is
re-derived at the **END** of the `hpos == 0` tick, and that tick's own
`q = 0` has already cleared the `spr_out` of any converter that finished
earlier in the line. At the one instant the re-derivation looks,
`spr_sr_left == 0` therefore implies `spr_out == 0` — **unless the
sixteenth shift landed inside the boundary tick itself.** The term is
not dead; it is reachable on exactly one class of line, and none of
D4's twenty-three scenarios produces one. (iv-b) puts its sixteenth
shift at q = 2 of colour clock 107, mid-line, which is the B-2 state as
a fact about the engine — the golden records it, and G3 asserts it — but
not at the instant the flag is derived.

Scenario **(iv-b′)** produces two such lines in one run, from the shift
boundary's own arithmetic (shifts at q = 0 and q = 2, sixteen over eight
colour clocks):

* **HSTART 438** — match at q = 0 of clock 219, sixteenth shift at
  q = 2 of clock **226**, the last clock of the line. At the TOP of the
  next `hpos == 0` tick `spr_out` is still non-zero; at its END it has
  been cleared. This is the witness for the *other* mutation D5 names —
  "the sprite re-derivation placed at the TOP of the `hpos == 0` tick" —
  which every other scenario also missed.
* **HSTART 440** — match at q = 0 of clock 220, sixteenth shift at
  q = 2 of the **next line's clock 0**, inside the boundary tick. At the
  END of that tick `spr_sr_left` is 0 and `spr_out` is not, so the
  predicate is false and the flag must stay 0. Dropping the term sets
  it, the next clock's `den_sprites` is skipped, and the gated model
  carries a stale `spr_out` the ungated model clears.

Both channels are disarmed mid-word, so the runs finish (C-DS10) and
quiescence is re-entered. The golden was generated from the pre-change
engine in a worktree at `026a8d8`, in the same run that re-derived the
other twenty-three byte-identically (§2). With it, both mutations are
caught.

**What this says about the release.** ADR-0042's B-2 reasoning was
right — the `spr_out` term IS load-bearing — but the obligation that was
supposed to prove it named the wrong witness, and only mutation testing
could have found that. It is recorded here rather than repaired
quietly, and ADR-0042's Status carries the same finding.

**No implementation defect was found by the suite.** That is a claim
that deserves suspicion rather than credit, which is what §6 is for.

## 6. Mutation testing

Every mutation ADR-0042 D5 obligation 10 lists, applied to a working
tree, the affected suites rebuilt and run, the failing counts recorded,
the source restored and verified byte-identical afterwards (`md5sum -c`:
OK for all three touched sources, before and after every pass).

| # | mutation | caught by | failing checks |
|---|---|---|---|
| **M1** | the `den_load` clear removed | the goldens, safety, **and all three frozen Denise suites** | quiescence **36**, playfield **36**, sprites **23**, collisions **6**, structure **1** |
| **M2** | the SPRx clear removed | the goldens + safety + R0428's and R0429's own suites | quiescence **22**, sprites **48**, collisions **10**, structure **1** |
| **M3** | the `spr_out` term dropped | **(iv-b′) only** — the golden and safety at the same instant; see §5 | quiescence **2** |
| **M4** | the `den_hist` term dropped | the goldens, G7's short-stretch resume, R0427's own suite | quiescence **30**, playfield **6**, sprites **1**, collisions **1** |
| **M5a** | the closed form's MVBP mask dropped | **G5's 4,096-combination sweep, and nothing else** | quiescence **1** |
| **M5b** | the ENBP shift replaced by MVBP's (shift 0) | G5 + the `clxsweep` golden + R0428/R0429 | quiescence **3**, sprites **1**, collisions **1** |
| **M6** | `den_hold` not written on the skip path | the goldens (`den_hold` is a per-clock field) | quiescence **10** |
| **M7** | the sprite re-derivation at EVERY clock | **G3's placement contract, and nothing else** — no golden moves, because it paints identical pixels | quiescence **1** |
| **M8** | the sprite re-derivation at the TOP of the `hpos == 0` tick | **(iv-b′)'s liveness instant, and nothing else**; see §5 | quiescence **1** |
| **M9** | reset leaving `den_pf_quiet` 0 | **G4's DIRECT post-`am_chipset_reset` check** + check (15)'s reset line | quiescence **1**, structure **1** |
| **M10** | the `den_sprites` skip returning a stale `sprite_rgb` | the goldens + R0427's and R0428's own suites | quiescence **18**, playfield **39**, sprites **5** |
| **M11** | the HAL `sizeof` figure edited without measuring (1,319,000 → 1,319,008) | **the compiler**, twice: `tools/check_rpi4_driver_syntax.sh` (inside `verify`) and the `build-rpi4` cross build | build failure |

**M7 and M8 are the pair worth reading rather than counting.** Both move
the sprite re-derivation, both leave EVERY pixel of EVERY scenario
unchanged, and neither is visible to any golden. M7 is caught only by
the placement contract — the flag must STAY 0 from the clock the last
converter finishes to the line's end — and M8 only by liveness on a line
whose sixteenth shift lands on the last clock. They are the reason
ADR-0042 D5 obligation 2 asks for an instant-by-instant contract and not
just an equivalence, and the reason (iv-b′) had to exist.

**M1 is the second.** Removing one line from `den_load` turns 65 checks
red across the three frozen Denise suites, which had no knowledge of
this release: a gate that missed the fetch engine's landing would not
have been a subtle regression.

**M5a is the third, in the other direction.** Dropping the MVBP mask
from the closed form is caught by exactly one check in the whole
repository — the 4,096-combination sweep this release authored. Nothing
else in the model exercises CLXCON widely enough, which is why
obligation 10 named it.

## 7. The sweep, and what it found

ADR-0042 D5's full term list — the prose terms AND the code patterns
attempt 2's C-9 added — run at the implementation commit across `src/`,
`include/`, `tests/`, `docs/adr/`, both state files, `CLAUDE.md` and the
release folder:

```
LC_ALL=C grep -rn -aE "den_tick|den_pf_quiet|den_spr_quiet|four hires periods|every colour clock|per period|continuous|no early-out|chipset->den_spr\[|chipset->den_hold|chipset->clxdat|bpl_vertical_open\(chipset|den_load\(chipset\)|offsetof\(am_chipset_t|gated clock|hits_idle|end of every ungated clock" \
  --include=*.c --include=*.h --include=*.sh --include=*.md \
  src include tests docs/adr CUSTOM_CHIPSET_MILESTONE_STATE.md \
  CORRECTNESS_CAMPAIGN_STATE.md releases/R0433_Denise_Quiescence_Gate CLAUDE.md
```

**555 hits across 36 files.** Dispositioned by family where a family is
honest and site by site where it is not.

### The code patterns — the six single-site claims, all VERIFIED TRUE

| pattern | sites | disposition |
|---|---|---|
| `chipset->den_spr[` | one assignment in the engine, inside the `AM_CHIPSET_DEN_LINE_PERIODS` guard; two in the check script's own greps | **UNCHANGED.** The skip paths write `*out_present` before returning, so the buffer keeps one writer and one guard (check 8 green). |
| `chipset->den_hold` | one assignment outside reset (`= rgb`), three READS in the HAM path, one reset line | **UNCHANGED.** The skip sets `rgb = den_color[0]` and the hold takes it at the same single site, so C-DS9's override and check (11) are untouched. The mutation that guards the hold is M6. |
| `chipset->clxdat` | reset; `am_chipset_custom_read_effect`'s report-and-clear (two lines, one function); `den_collide`'s single OR | **UNCHANGED at two writers in two functions** (check 14 green). The closed form is an `if/else` around the evaluation, not a second store — rendering R-5. |
| `bpl_vertical_open(chipset` | two callers, `bpl_tick` and `den_tick` | **UNCHANGED** (check 6 green). Nothing moved above the loop, so no second spelling of node0071's rule was needed. |
| `den_load(chipset)` | two call sites, `am_chipset_custom_write` and `bpl_tick` | **UNCHANGED** (check 3 green). The invalidation went INSIDE the callee precisely to keep this count. |
| `offsetof(am_chipset_t` | two frozen prefix `memcmp`s (`test_timing_master_clock.c:919`, `test_denise_collisions.c:1252`) and two header sentences | **UNCHANGED and still green.** Both new fields are declared after `den_hist`, so the prefix they compare is untouched — the placement rule ADR-0039 D1 recorded, honoured for the second time. |

### `gated clock` / `hits_idle` / `end of every ungated clock` — the rejected shape

**ZERO hits in `src/`, `include/` and `tests/`.** Every hit is in a
document, and each is correct where it stands:

| site | disposition |
|---|---|
| `docs/adr/0042` Alternatives (G) and (H) | **CORRECT AS WRITTEN**: they name the shapes the ADR REJECTED. |
| `docs/adr/0042` D1/D2/D5 "per ungated clock", "every ungated clock" | **CORRECT**: an ungated clock is one on which the flag is 0, which is exactly when the re-derivation runs. |
| `releases/.../R0433_Denise_Quiescence_Gate.md:34` "no gated clock" | **CORRECT**: it states what is NOT there, and it is the sweep attempt 2 already performed. |
| `releases/.../docs/research_gate0.md` F-DQ4 and "What the ADR must decide" | **HISTORICAL, already annotated at Gate 2 (C-1).** Gate 0 records the QUESTION put to the ADR — including a `den_hits_idle` field — and the ADR answered it differently (Alternative H, rejected). A Gate 0 record that was retro-fitted to the answer would stop being a record. Left, with this disposition. |
| the two Gate 2 review files | **HISTORICAL, left**: they are the reviews of the drafts that carried that shape. |

### `den_tick`

| site | disposition |
|---|---|
| `src/machine/am_chipset.c`, the R0427/R0428/R0429 block header (`:6441`, `:6455`) | **RE-READ AND EXTENDED**, under ADR-0039 D5's standing rule ("every function whose body this release edits has its own header comment re-read, whether or not the sweep matched it"). Two sentences had gone imprecise: the per-period cost list, which now says which steps are skipped and under which predicate; and "WHAT IT WRITES: only the ADR-0037 D1, ADR-0038 D1 and ADR-0039 D1 scalars", which now names ADR-0042 D1's two and says no register read can see them. |
| `src/machine/am_chipset.c`, `den_sprites`' own header | **EXTENDED**: "WHAT IT WRITES … may also write NONE of them", with the skip's placement inside the function and why check (10) is untouched. |
| `src/machine/am_chipset.c`, `den_collide`'s header ("NO EARLY-OUT …", `:7054`) | **AMENDED IN PLACE**, as D5 requires: the write survives on every in-window period and is what the warning guards; the six-plane loop that computed a constant does not. |
| `src/machine/am_chipset.c`, `den_tick`'s banner ("A scan line is not an event in Denise") | **AMENDED IN PLACE** (C-5): nothing about the PIXEL PIPELINE happens at the boundary, and the one thing that now does is a derived flag no pixel depends on. |
| `tests/check_denise_structure.sh` (41 hits) | **EXTENDED BY ONE CHECK.** The fourteen existing checks are not edited and are re-run green; the header's "FOURTEEN facts" becomes "FIFTEEN" and the banner names ADR-0042 D5. |
| `include/aminds/am_chipset.h` (33) | the field block **EXTENDED** with the two flags; every other sentence **VERIFIED TRUE, unchanged**. |
| `docs/adr/0037/0038/0039` (72) | **ANNOTATED IN PLACE AND DATED** — §8 below. |
| `tests/machine/test_denise_playfield.c`, `test_denise_sprites.c`, `test_denise_collisions.c`, `test_interlace_timing.c` | **NOT MODIFIED**, by ADR-0042's Constraints, and green. Their being unchanged is what makes them evidence; M1, M2, M4 and M10 are caught by them. |

### `every colour clock` / `per period` / `continuous` / `four hires periods`

| family | disposition |
|---|---|
| `include/aminds/am_chipset.h:979`, `:2386` and `src/machine/am_chipset.c:7135` — node0025's "collisions will be continuous" and the CLXDAT-$0001-from-reset fact | **VERIFIED TRUE, unchanged, and asserted directly at Gate 3** (G5). The closed form computes the same bit; it is the whole point of D3's derivation. |
| `tests/machine/test_denise_collisions.c:424`, `test_denise_playfield.c:1993` — "four hires periods" | **VERIFIED TRUE, unchanged**: four periods still run on every colour clock. Neither file was touched. |
| sixteen `every colour clock` hits in other engines' suites and headers (`test_serial_uart.c`, `test_cia_core.c`, `test_blitter.c`, `am_bus.c`, `am_timing.h`, ADR-0033/0036/0040/0041 …) | **FALSE POSITIVE, named as a family**: each is a different engine's or the clock's own per-CCK property, and none can be falsified by a Denise change. |
| `docs/adr/0041` (6) | **LEFT**: R0432's ADR, out of bounds, and its own D5 already dispositioned this release's ADR as "outside D5's bounds" in the mirror direction. |

### `den_pf_quiet` / `den_spr_quiet`

**Zero hits outside this release's own files**, which is the expected
result for fields that did not exist before `d9381e4`.

**`CLAUDE.md`: zero hits** for every term.

## 8. The ADR annotations (in place, dated 2026-09-04)

| ADR | what |
|---|---|
| **ADR-0037 D3** | the skip over steps 1–3 and the colour skip, with the constant-output argument spelled per step; **and D3's "a scan line is not an event in Denise" rendering amended** (C-5). |
| **ADR-0037 D5** | **satisfied UNCHANGED**, stated explicitly because a gate is exactly the kind of change that erodes a publication contract quietly; C-DN8's trigger **touched, not discharged**. |
| **ADR-0037 D6** | the two-site rule gains one line INSIDE `den_load`; B-1's history recorded. |
| **ADR-0038 D3** | the skip inside `den_sprites`, with the `spr_out` term's justification and Gate 3's own sharpening of where it is reachable. |
| **ADR-0038 D5** | presence unchanged; the skip writes `*out_present` before returning; the `sprite_rgb` mutation named. |
| **ADR-0039 D3** | the closed form, its derivation, the single store, the named constants, and the 4,096-combination sweep. |
| **ADR-0039 D4's "no early-out" row** | **DISPOSED, narrowly**: the write survives on every in-window period; the loop that computed a constant does not. The state file's own row is Gate 5's, and that is said in the annotation. |
| **ADR-0042 Status** | a Gate 3 annotation block: the commits, the three-not-two setting functions, the mutation gap and (iv-b′), the measured `sizeof`, the host figure. The ratified Decisions are not rewritten. |

## 9. Verification

| check | before (`026a8d8`) | after |
|---|---|---|
| `cmake --build build --target verify` | **28,324 [PASS] / 0 [FAIL]**, exit 0 | **28,462 [PASS] / 0 [FAIL]**, exit 0 |
| the delta | — | **+138**: the new suite's 136 checks and the structural script's two new `[PASS]` lines. **No frozen suite moved.** |
| `tests/check_denise_structure.sh` | 14 checks green | **15 green** — the fourteen unmodified and passing, plus check (15) |
| `tests/check_bus_discipline.sh` | green | green |
| `tests/check_blitter_structure.sh` | green | green |
| `tests/check_no_dynamic_allocation.sh` | green | green |
| `tools/check_rpi4_driver_syntax.sh` | green | green |
| `cmake --build build-rpi4` (aarch64-none-elf) | green | **green** — `main.c`'s `_Static_assert`s evaluated; `sizeof(am_machine_t)` still 1,319,000 |
| `test_denise_playfield` / `_sprites` / `_collisions` / `test_interlace_timing` | green | **green, files unmodified** |
| `timed68k` R0365 bit-identity | 26,916,013 steps / 134,782,603 CCK | **unchanged** |

## 10. The host figure (obligation 8) — the HOST PROXY, not a target figure

`timed68k`, Release (`-DCMAKE_BUILD_TYPE=Release`), same host, same
session, three runs each, over the guest's own 134,782,603 colour
clocks:

| | run 1 | run 2 | run 3 | **median** | ns/CCK |
|---|---|---|---|---|---|
| **before** (`e0cfef8`) | 7.668 s | 7.696 s | 7.628 s | **7.668 s** | **56.89** |
| **after** (`87c39ec`) | 3.235 s | 3.260 s | 3.255 s | **3.255 s** | **24.15** |

**Saving: 4.413 s, or 32.74 ns/CCK of 56.89 — 57.5 %.** Speed against
real Amiga time: **4.94× → 11.64×**. The `NO_DENISE` attribution
variant's 42.19 ns/CCK is the ceiling for this guest, so the in-loop
shape recovers **77.6 %** of it; the shortfall is exactly what D3's own
Consequences predict, and it is **a FINDING for RTF-3 and not a Gate 4
pass criterion** (attempt 2's C-9): four loop iterations, four window
tests, eight helper entries, twelve buffer stores and four hold stores
still run on every gated clock. F-DQ4's own observation — that a colour
clock's four periods occupy only TWO lores positions, so "any period in
window" is one range test — is the obvious follow-on and is left to
RTF-3 to scope.

**Confirmed from the listing, as obligation 8 requires: the R0362 guest
writes NO custom register at all.** `tests/execution/rulez.c` contains
no `$DFF000` reference of any kind; its only I/O is a `trap #15` to the
harness. Denise therefore runs the whole guest with the reset-value
window (DIWSTRT = DIWSTOP = 0, open) and both flags set throughout —
the fully-gated best case, the right instrument for this release and the
wrong one to generalise from.

**This is the host proxy and is labelled one.** ADR-0042 D5 obligation
9's target figure — the same guest on the Raspberry Pi 4 reference
hardware — is owed to RTF-3's shared validation campaign and is
**Francesco's session alone**. None of it was attempted, simulated or
estimated here.

## 11. Bare-Metal Target Validation this release will eventually need

Named, not performed (Manifest §5.5):

1. The R0362 guest under `aminds_rpi4_boot.elf` on the reference Pi 4,
   wall clock per modelled second, before and after this change, folded
   into RTF-3's shared campaign (obligation 9).
2. Confirmation that the `_Static_assert` on `sizeof(am_machine_t)`
   holds in the image actually booted — the cross build compiles it
   here, which is the strongest host-side evidence available and is not
   the same thing as running it.

Nothing else. The gate adds no register, no bus participant, no
interrupt and no HAL surface.

## 12. What could not be done, and what is left open

* **The target figure** (above) — Francesco's, by rule.
* **The state-file rows** — Gate 5's, per deviation D-3: the
  RTF-milestone naming row, "R0433 — target figure owed" on the RTF-3
  campaign row, and the annotation of ADR-0039's "No early-out on the
  continuous collision path" row in
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d. The ADR-0039 annotation
  itself is done, in the ADR.
* **ADR-0042 D4's stale `tests/machine/golden/`** — Gate 5's clean-text
  step, per deviation D-4. Gate 3 does not edit ratified decision text.
* **The per-clock window test** — F-DQ4's two-lores-position closed form,
  the obvious remaining saving, is OUT OF SCOPE here (§6.5) and is
  recorded as an RTF-3 finding in §10.
* **`CLAUDE.md`'s `effortLevel` claim** — outside this release's bounds,
  carried forward for the thirteenth time.
* **Nothing was left uncertain about MC68000 or Amiga hardware
  behaviour.** No §6.4 stop-and-flag was required.
