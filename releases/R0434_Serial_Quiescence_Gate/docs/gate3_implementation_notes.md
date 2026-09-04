# R0434 — Gate 3 implementation notes (the serial quiescence gate)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0434-serial-quiescence-gate`, cut from `main` at
**`0f2d9b7`** — the ratification commit, verified with
`git branch --show-current` before every commit. **Three commits, the
shape ADR-0043 D4 makes mandatory plus the documentation commit. Not
merged, not pushed.**

| commit | what | parent |
|---|---|---|
| `c1225e1` | the suite and **eighteen goldens, generated from the pre-change engine** | **`0f2d9b7`** — the last commit before any engine edit |
| `16772fa` | the gate (ADR-0043 D1–D3, D5) | `c1225e1` |
| (this commit) | mutation testing and the group it forced, the sweep, the ADR annotations, these notes | `16772fa` |

**Authority followed (§11.1):** Manifest →
`R0434_Serial_Quiescence_Gate.md` → **ADR-0043, RATIFIED by Francesco
2026-09-04 ("ok ratifico"), as it stands after Gate 2 attempt 2** → the
acceptance tests → the code. ADR-0043 is the specification; nothing here
overrides it, and where implementing it produced a fact the ADR did not
predict, the ADR is ANNOTATED and the code follows the ratified text
(§5, finding (a)).

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0434,
decided once by Gate 0's dependency analysis. Both settings files were
READ, not assumed: this repository's `.claude/settings.json` carries a
`permissions` block and **no `model` and no `fallbackModel` key**; the
user-level `~/.claude/settings.json` carries exactly three keys —
`permissions`, `"model": "opus"` and `agentPushNotifEnabled` — and **no
`fallbackModel` and no `effortLevel`**, so the effort actually applied
cannot be observed from inside the session and is recorded as
**unobserved** rather than claimed. This is the fourteenth consecutive
record of it, and it means `CLAUDE.md`'s claim that the user file
"already forces `effortLevel: max` globally" remains untrue of the files
as they stand. No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone, and ADR-0043 D5 obligation 7's *target* figure is
explicitly owed to RTF-3's shared campaign, his session. **The release
is NOT declared frozen**: Gates 4 and 5 remain separate, explicit steps.
The branch is not merged and not pushed.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any test or implementation code:
   `releases/R0434_Serial_Quiescence_Gate/specs/serial_quiescence_implementation.md`.
   It restates ADR-0043 D1–D5 by D-number, adds only the code-level
   rendering, marks **[READING]** every place the ADR was silent (R-1 to
   R-12), and its S-8 defines the acceptance groups and names the
   Bare-Metal Target Validation this release will eventually need
   without performing it.
2. **Acceptance tests and the goldens next** (`c1225e1`), against a
   surface that did not exist yet. That commit **does not build on its
   own, deliberately** — check mode reads a field the engine does not
   have — and its message says so; the
   R0428/R0429/R0431/R0432/R0433 precedent.
3. **Implementation** (`16772fa`), inside D5's bounds.
4. **Mutation testing, the group it forced, the sweep, the ADR-0032 and
   ADR-0043 annotations and these notes** (this commit).

## 2. The goldens: provenance, determinism, hashes

**Parent of the goldens' commit: `0f2d9b7`**, with `src/` and
`include/` untouched by this release and containing **zero occurrences
of `ser_quiet`** — D5's own deliberate zero-hit sweep term, whose
validity criterion is ZERO rather than ≥ 1 (a name-collision check, the
opposite instrument). Run before the edit:

```
$ LC_ALL=C grep -rn -a "ser_quiet" src include tests        →  0
$ LC_ALL=C grep -rln -a "ser_quiet" docs/adr | grep -v 0043 →  0
$ grep -c -a "ser_quiet" CUSTOM_CHIPSET_MILESTONE_STATE.md  →  0
$ grep -c -a "ser_quiet" CPU_MILESTONE_STATE.md             →  0
```

The fourteen hits in `docs/adr/0043-serial-quiescence-gate.md` and the
twenty-five in this release's own Gate 0 record and Gate 2 reviews are
this release's own documents. The name was free.

The generator is the suite itself compiled with `-DAM_R0434_PREGATE`,
under which the mask accessor returns the constant 0x03, the poison
helper compiles to nothing and **check mode refuses to run** (exit 2,
with the reason printed). Nothing else differs; neither guarded function
writes machine state, and no check-mode group runs under `--generate`,
so the record stream cannot depend on the macro. The goldens are
re-derivable by anyone:

```
git worktree add <dir> 0f2d9b7
gcc -std=c17 -Wall -Wextra -Werror -Wframe-larger-than=4500000 -O1 \
    -I<dir>/include -DAM_R0434_PREGATE -DAM_SOURCE_DIR='"<dir>"' \
    <dir>/tests/machine/test_serial_quiescence.c <dir>/src/machine/*.c -o gen
./gen --generate <out>
```

*(The suite as committed at `c1225e1` is what that command compiles; the
G9 group added in this commit changes no record and no scenario — it
only counts. Re-deriving with the current suite reproduces the same
eighteen files, which is what check mode asserts on every `verify`.)*

**Determinism, shown before anything was frozen:** generated twice into
two directories from the same build and diffed — **identical, byte for
byte** (`diff -r`, no output).

**Reproduced by the GATED engine, byte for byte:** all eighteen, on
every run of `verify` since `16772fa`.

**sha256 of the eighteen frozen goldens:**

```
e1ead066adb9c719480af68a7e6ca2b433fe7a326395fba0e6b187f9061169d2  serial_state_breakrx.golden
dc473fe487f4f4d6aeabac97ab4752b491908336d19689919b7aaf1e68149191  serial_state_g2anchors.golden
c749069d406d4faf1015bffd232d35707073b8b21cba21cf20c49d04517ae824  serial_state_g2stream.golden
f0eac83c56ab6e36af69eb4a015faa1d37eb6005cb3a293ffa6911b525592c81  serial_state_g3uartbrk.golden
fa363d601bf18c7b6b7e11af5f5aa31ed9709be07ded08e4df82f8f3dbfa450b  serial_state_g4rx8.golden
7cb81c20a2160f9a3576067156fa751f18479bad11991ae10efa9143cc67644e  serial_state_g4rx9600.golden
bae35473d1c3cb529bd5a38cf2dbb13cfb201692bb286a0b425f36830aeb2105  serial_state_g5ovrun.golden
01991f1887d2f77fb3cfd65e151d4a19bd04131ca265b3dd4bfc3c929854331c  serial_state_g6ints.golden
4f62ab3828284452dcdde371a057ba6565c2100d60eb7fb97c723a569dd6797d  serial_state_g7ntsc.golden
f0effca9a00d20c8c3276149911ba0f8f1cba2be4158e850c5c353304f49be6b  serial_state_g7pal.golden
4c3545f342896b9ef67e64b890d573a76b6a3b14a2a139131520cb12a799ec46  serial_state_g8break.golden
cda85a21a269403a2183fc9fd9359008f2f2d4c87f2436f4b181f110092040f6  serial_state_g8det.golden
0b9489fc15fe735a8e179694357260d81f5b2b0aa8d074e16c4b4e83da3624fd  serial_state_idle100.golden
94ac03049dc6bf34f37a6d88d54d1534fdb8a3d7619956a93d6fec64cee964eb  serial_state_lastbit.golden
28de28d41bbc99fc46e4c792f67d609fc97d5d19df644bc19901b649f3bbd03d  serial_state_peridle.golden
9b2cfa02d7cceb1bd9f6cc08400dcf4d0d8ae1e49ae33d3743c62b3426ab2b2f  serial_state_rxbounce.golden
e2ee2628dcbd04c55f8731c3270985b25657f1e52cde68b7b84234ee18eabea1  serial_state_serdatidle.golden
a8bf9aba40268dd104c9b45ac43f58e3a57131dfb4294fefeceee7ce002ac2e8  serial_state_txbrk.golden
```

**163,772 records in total, 5.8 MB of text.** The two-machine
determinism run is 70,824 of them and the hundred-frame idle run is
31,200 (sampled once per line over 7,082,400 colour clocks, as D4
requires); every scenario is inside D4's two-PAL-frame bound of 141,648
records.

Three witnesses worth quoting from the frozen bytes, because each is a
fact this release's argument turns on and each was written by the
UNGATED engine:

* **The 372-clock window** (`serial_state_lastbit`): at cck `17d` the
  shifter reaches `1` with `ser_tx_cnt` = `174` (372), the count runs
  down to `1` at cck `2f0`, and at cck `2f1` the rest arc zeroes it.
  Exactly 372 clocks in which the first two TX terms hold and only the
  third excludes quiescence — Gate 2 attempt 1's C-7, in bytes.
* **PAL and NTSC agree** (`serial_state_g7pal` vs `g7ntsc`): strip the
  `cck` column and the two files are byte-identical over 4,464 records.
  R0417 group 7's own finding, reproduced by a different instrument.
* **The break yields one character** (`serial_state_g8break`): a single
  clock carries `intreq & $0801` = `800`, and `ser_datr` is `0`
  throughout — the behaviour that decided edge-hunting over
  level-hunting (ADR-0032 D1/D3, B-4), unchanged with the gate in.

## 3. Deviations (rule 14)

**D-1 — a NINTH assertion group (G9) was added beyond S-8's list, and
the reason is a defect in D5 obligation 8's own prediction.** See §5.
This is the substantive deviation of the release and the one Gate 4
should read first. It is R0433's D-5 in the same place for a different
reason: there, mutation testing forced a new *scenario*; here it forced
a new *measurement*, because no scenario can exist.

**D-2 — `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` are NOT edited.**
D5 puts them in bounds so that the **measured** figure, whatever it is,
is what they state. Measured three ways:

| toolchain | `sizeof(am_machine_t)` | `sizeof(am_chipset_t)` |
|---|---|---|
| host `gcc`, header BEFORE the edit | 1,319,000 | 8,056 |
| host `gcc`, header WITH `ser_quiet` | **1,319,000** | **8,056** |
| `aarch64-none-elf` (`build-rpi4`) | 1,319,000 — `main.c`'s own `_Static_assert` compiles green | — |

`offsetof(am_chipset_t, den_spr_quiet)` is **8,050**, so R0433's second
flag was the last live byte of an 8,056-byte struct and five bytes of
tail padding followed it; the new byte lands there. **Erratum 3b's
registered trigger ("the next release that touches `src/hal/rpi4/`")
therefore does NOT fire** — stated, as D5 requires, and not silent.
Editing those files would have been a change with no reason (§6.5). The
mutation that edits the figure without measuring is M10, and it is
caught by the compiler twice.

**D-3 — the live register is NOT touched at Gate 3.** D5 lists
`CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d as this release's interim
register, and the Consequences specify the row ("R0434 — target figure
owed" on the RTF-3 campaign row). The release document's own Gate plan
assigns those to **Gate 5**; writing them now would duplicate or
pre-empt that step. Recorded so Gate 5 does not find them already done,
or half done. The ADR-0032 annotations themselves ARE done here, in the
ADR (§7).

**D-4 — one comment site OUTSIDE D5's enumerated list was annotated:
`ser_tx`'s own header.** Its sentence "at rest every colour clock is a
bit boundary, so the first boundary after the write performs the move"
is now a statement about colour clocks the function may not be called
on. The function's BODY is untouched; one paragraph was added saying
why the sentence still holds (the SERDAT write clears bit 0 in the write
itself, so the clock after a write is always ungated). §7.2 forbids
leaving a now-conditional claim unexplained, the file is in bounds, and
ADR-0039 D5's standing "re-read the neighbouring comment" rule is the
house precedent. Recorded rather than taken silently.

**D-5 — the `(ADR-0032 Decision 6)` → `Decision 7` correction in
`src/machine/am_chipset.c` is Gate 2 attempt 2's bounded remediation
item 1 (attempt 1's O-6), executed here.** Both ADR-0032 items were read
before the citation was changed: item 6 is the register table, item 7 is
the ordering decision the comment describes. The same stale citation at
`tests/machine/test_serial_uart.c:1064` is left, because D5 and the
release document both put that file out of bounds — dispositioned in the
sweep with an owner and a trigger (§6).

**No MC68000 behaviour was uncertain at any point.** This release
touches no CPU instruction, no addressing mode, no CCR and no exception,
and the CPU is not exercised by any scenario (every scenario drives the
bus directly). §6.4's stop-and-flag rule was not triggered: every
hardware fact used is one of F-SQ1–F-SQ5 or a decision of ADR-0032, and
where the model's own behaviour was the question the oracle is the
pre-change engine's own output.

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

R-1 to R-12 are stated in the specification, S-2 to S-7, and are not
repeated here. The three worth carrying to Gate 4:

* **R-1/R-3 — the field's placement and its two reset lines.** After
  `den_spr_quiet`, MEASURED free; the reset line at the end of the
  UART's own eleven-scalar block, the init line with the other two
  gates' flags. Unlike R0432 and R0433, init is named by ADR-0043's own
  D1 *and* D2, so it is a required site rather than a recorded sibling
  deviation.
* **R-6 — how the structural check attributes a source line to a
  function.** Column-0, non-comment, contains `(`, does not end in `;`.
  All 74 such lines in `am_chipset.c` are function definitions
  (verified). The check asserts the *set* of attributed names, not just
  their count, and additionally requires the SERDAT clear to fall
  between `case AM_CHIPSET_CUSTOM_SERDAT:` and the next `case` label —
  a clear in the wrong case would satisfy a function-level count and be
  wrong.
* **R-10/R-12 — group 6 runs both halves on ONE machine at RATE 7, and
  the feeder sets the pin once per BIT.** R0417 uses two machines and
  two SERPERs for group 6; a scenario is one machine. The feeder's
  cadence is R0417's own `feed_bits` ("which is what a wire does"), so
  the receiver's half can gate between characters — only `g8det` drives
  the seam on every colour clock, because that is what R0417's own
  determinism run does.

## 5. Test-authoring and specification findings — recorded, never silently corrected

**Three, and the first is the one this release will be remembered for.**

### (a) Two of D5 obligation 8's ten mutations CANNOT be caught, and a third term nobody had flagged is redundant too

Applied to the finished implementation:

* **"`ser_dat == 0` dropped"** — D5 obligation 8 names scenario (ii) as
  its witness. It survived with **ZERO failing checks** in
  `test_serial_quiescence`, `test_serial_uart` and `test_cia_serial`,
  and all eighteen goldens still reproduced byte for byte.
* **"`ser_rx_prev == ser_rxd` dropped"** — obligation 8 names scenario
  (iv), and ADR-0043's Alternative (C) rejects exactly this predicate as
  "the R0432 B-1 class". It also survived with **ZERO failing checks**.

**The cause is not the mutation and not the implementation; it is the
placement D2 chose, working exactly as designed.** Each flag is
re-derived immediately after its own arc, and at that instant the
dropped terms are implied by the ones that remain:

* `ser_tx` has four exits. Three of them — the countdown, the shift and
  the buffer→shifter move — leave `ser_tx_cnt = ser_bit_interval() ≥ 1`.
  The fourth, the REST branch, is guarded by `ser_tsr == $0001 &&
  ser_dat == 0` and is the only one that sets the count to 0. So at a
  re-derivation `ser_tx_cnt == 0` implies **both** other TX terms.
* `ser_rx` assigns `ser_rx_prev = level` on **every** exit, and `level`
  is `ser_rxd` normalised. So at a re-derivation `ser_rx_prev ==
  ser_rxd` always holds.

Gate 3 therefore also measured — and this one no review had raised — that
**`ser_tsr == $0001` is redundant at that site as well**, and confirmed
it by a further mutation (M11: the whole TX predicate reduced to
`ser_tx_cnt == 0`, survived with zero failing checks).

**Why the terms are KEPT.** D1 is ratified, and §11.1 puts an approved
specification above the implementation; a Gate 3 that "optimised" a
predicate its own ADR states would be code overriding a spec. The terms
are also correct as *definitions of quiescence* — the suite's oracle
evaluates them in full at every post-tick instant and the flag equals
them — and §7.2's redundant-defence reading has this project's own
precedent in ADR-0042 D1, which keeps `den_out` for exactly the reader
who does not carry the implication.

**Why the redundancy is not a weakness.** It is a CONSEQUENCE of the
invalidation being complete. Remove a term *and* its invalidation site
and the pair is caught immediately: the combined mutations M2+M5 (the
`ser_dat` term and the SERDAT clear) and M3+M6 (the `ser_rx_prev` term
and the seam clear) fail with exactly the same counts as M5 and M6
alone. The safety of the gate rests on the two clears, and those two
clears are the most heavily detected things in the release.

**What was added, and it is the minimum that pins the finding.** A ninth
group, **G9**, which counts over every post-tick instant of every
scenario — 7.2 million of them, including `idle100`'s per-clock ones —
how many times each of the five terms is the SOLE falsifier of its
predicate:

| term | sole-falsifier instants | verdict |
|---|---|---|
| `ser_tsr == $0001` | **0** | redundant defence (found here) |
| `ser_dat == 0` | **0** | redundant defence (obligation 8 predicted a witness) |
| `ser_tx_cnt == 0` | **4,760** | **load-bearing** — the 372-clock windows |
| `ser_rx_cnt == 0` | **71,434** | **load-bearing** |
| `ser_rx_prev == ser_rxd` | **0** | redundant defence (obligation 8 predicted a witness) |

The group turns an argument into a measurement, and it fails loudly if a
later release changes an arc and makes one of the three reachable. No
scenario, no golden and no engine line changed to add it.

### (b) A COMMENT turned `verify` red

The first wording of the helpers' comment read "…keeps the two halves'
order free (see ser_tick below): ser_requiet_tx reads…".
`tests/check_no_dynamic_allocation.sh` greps
`\b(malloc|calloc|realloc|free)\s*\(` over `src/machine/` and `src/hal/`
— **prose included** — so the comment reported dynamic allocation in the
engine and `verify` exited 2 with one `[FAIL]`. Reworded to "order FREE
- see ser_tick below." The check is a regex over the whole file, not
over code, and that is worth knowing before the next comment that wants
to say "free (".

### (c) D1's "at every inter-tick instant" needs one precision, and the suite now carries it

ADR-0043 D1 says both bits "each equal their definition at every
inter-tick instant". At **post-tick** instants that is exact, and G1
asserts it at every one of them. **Between** two ticks it is not, in one
direction only: D2 makes the SERDAT clear UNCONDITIONAL on purpose, so a
value-neutral write — SERDAT $0000 while the transmitter is already at
rest — leaves bit 0 at 0 with its predicate still true until the next
tick puts it back. That is over-approximation in the SAFE direction, the
same shape R0432 took; the unsafe direction (a set bit whose definition
is false) is asserted absent at the mid-instants as well as the post-tick
ones. Scenario `serdatidle` performs the write deliberately and G8
checks the instant directly, so the precision is a checked fact rather
than a footnote. **No Decision changes**; ADR-0043's Status carries the
same finding.

**No implementation defect was found by the suite.** That is a claim
that deserves suspicion rather than credit, which is what §6 is for.

## 6. Mutation testing

Every mutation ADR-0043 D5 obligation 8 lists, plus three of Gate 3's
own, applied to a working tree; the affected suites rebuilt and run; the
failing counts recorded; the source restored and verified byte-identical
afterwards (`md5sum -c` on `src/machine/am_chipset.c` and
`src/hal/rpi4/main.c`: **OK before and after every pass**).

| # | mutation | caught by | failing checks |
|---|---|---|---|
| **M1** | `ser_tx_cnt == 0` dropped | **the new suite only** — G1's equality at the 372-clock windows, G3's obligation-4 checks | quiescence **25** |
| **M2** | `ser_dat == 0` dropped | **NOTHING — equivalent mutant.** See §5(a) | **0** |
| **M3** | `ser_rx_prev == ser_rxd` dropped | **NOTHING — equivalent mutant.** See §5(a) | **0** |
| **M4** | `ser_rx_cnt == 0` dropped | the goldens, the equality invariant, **and R0417's own suite** | quiescence **15**, serial_uart **16** |
| **M5** | the SERDAT clear removed | the goldens (a word never sent), **and R0417's own suite** | quiescence **40**, serial_uart **21** |
| **M6** | the seam clear removed | the goldens (`breakrx`, `g4rx*`, `g8det`), the equality invariant, **and R0417's own suite** | quiescence **28**, serial_uart **18** |
| **M7** | both re-derivations moved BEFORE their arcs | the goldens and the invariant | quiescence **16** |
| **M8** | the early return keyed on `!= 0` instead of `== 0x03` | the goldens **and R0417's own suite** | quiescence **29**, serial_uart **38** |
| **M9a** | `am_chipset_reset` leaving bit 1 clear | **G2's DIRECT post-reset check, and nothing else** | quiescence **1** |
| **M9b** | `am_chipset_init` leaving bit 0 clear | G2's composition and both reset checks | quiescence **4** |
| **M10** | the HAL `sizeof` figure edited without measuring (1,319,000 → 1,319,008) | **the compiler**, twice: `tools/check_rpi4_driver_syntax.sh` (inside `verify`) and the `build-rpi4` cross build | build failure |
| **M11** | *(Gate 3's own)* the whole TX predicate reduced to `ser_tx_cnt == 0` | **NOTHING — equivalent mutant**, the corollary of M1/M2 | **0** |
| **M2+M5** | *(Gate 3's own)* the `ser_dat` term AND the SERDAT clear | the goldens and R0417's suite | quiescence **40**, serial_uart **21** |
| **M3+M6** | *(Gate 3's own)* the `ser_rx_prev` term AND the seam clear | the goldens and R0417's suite | quiescence **28**, serial_uart **18** |

**M9a is the one worth reading rather than counting.** Leaving a bit 0
at reset costs the saving and nothing else — nothing is set, so nothing
can be unsound, and no golden moves because the gated model and the
ungated model behave identically when the gate simply does not engage.
Exactly ONE check in the whole repository catches it: G2's direct
post-`am_chipset_reset` assertion, which is why obligation 2 asked for
it.

**M5 and M6 are the second.** Each removes one line and turns 40+21 and
28+18 checks red **including in R0417's own frozen suite**, which has no
knowledge of this release and which this release does not touch. The
invalidation is what the equivalence rests on, and it is the most
heavily detected thing here.

**M2, M3 and M11 are the third, in the other direction** — see §5(a).

## 7. The sweep, and what it found

ADR-0043 D5's full term list, run at the implementation commit across
`src/`, `include/`, `tests/`, `docs/adr/`, both state files, the release
folder and `CLAUDE.md`:

```
LC_ALL=C grep -rn -aE "ser_tick|ser_quiet|at rest|hunting|UARTBRK IS NOT HERE|every DMA channel off|order between them is|am_chipset_serial_rx\(|chipset->ser_rx_prev|chipset->ser_tx_cnt|chipset->ser_dat =|every colour clock" \
  --include=*.c --include=*.h --include=*.sh --include=*.md \
  src include tests docs/adr CUSTOM_CHIPSET_MILESTONE_STATE.md \
  CPU_MILESTONE_STATE.md releases/R0434_Serial_Quiescence_Gate CLAUDE.md
```

**313 hits across 28 files.** Dispositioned by family where a family is
honest and site by site where it is not.

### `ser_quiet` — the ZERO-HIT term, and its criterion is met

Before the edit: **0** in `src/`, `include/`, `tests/`, in every ADR
except 0043, and in both state files (§2). After the edit it appears in
`src/machine/am_chipset.c` (9 sites: 2 clears, 2 sets, 3 reads in
`ser_tick`, 2 in comments), `include/aminds/am_chipset.h` (4: the
declaration and three comment sites) and
`tests/machine/test_serial_quiescence.c`. **Nowhere else in code.** The
name was free and is now the release's alone.

### The four code patterns — the single-site claims, all VERIFIED

| pattern | sites in `src/machine/am_chipset.c` | disposition |
|---|---|---|
| `chipset->ser_dat =` | `am_chipset_reset`, the SERDAT case, `ser_tx`'s move | **UNCHANGED.** The SERDAT case is the only writer outside the arcs, reset and init — D2's invalidation set, confirmed by re-reading each site, and pinned by the structural check. |
| `chipset->ser_tx_cnt` | `am_chipset_reset` and `ser_tx`'s four exits | **UNCHANGED**, and the four exits are what §5(a)'s case analysis is built on. |
| `chipset->ser_rx_prev` | `am_chipset_init`, `am_chipset_reset` and `ser_rx`'s five assignments | **UNCHANGED.** Every `ser_rx` exit assigns it — the fact that makes the RX equality term redundant at the re-derivation site. |
| `am_chipset_serial_rx(` | the definition, plus six call sites in `tests/machine/test_serial_uart.c` (`:367`, `:906/:911/:914/:918`, `:1232`, `:1274-1275`) | **STILL NO CALLER IN `src/`.** Gate 2 attempt 2's B-1 fact re-confirmed at Gate 3. The keyboard path goes through `am_cia_serial_input`, and the new suite adds callers only in `tests/`. |

### `ser_tick`

| site | disposition |
|---|---|
| `src/machine/am_chipset.c` — the function and its own comment | **REWRITTEN (the body, per D3) AND ANNOTATED (the comment, per D5).** The "order between them is FREE" sentence is kept and re-verified; the "(ADR-0032 Decision 6)" citation is corrected to Decision 7 (deviation D-5). |
| `src/machine/am_chipset.c:1981` — the SERDAT case's "inside `ser_tick`, which is the one place the move is spelled" | **VERIFIED TRUE, and EXTENDED**: still the one place, and the case now says why a gated tick cannot delay it. |
| `src/machine/am_chipset.c:6285` — "the `ser_tick` feed, and the ONE in-tick `derive_ipl` call now runs after it" (R0417/R0423) | **VERIFIED TRUE, unchanged.** The gate changes when the arcs run, never when `derive_ipl` runs, and a gated tick raises nothing to derive. |
| `src/machine/am_chipset.c:8198` — the call site in `am_chipset_tick` | **UNCHANGED.** ADR-0032 D7's ordering among the engines is untouched. |
| `include/aminds/am_chipset.h:1018` — "BOTH ARE EDGES RAISED INSIDE `ser_tick`" | **VERIFIED TRUE, unchanged.** A gated half raises neither TBE nor RBF because a gated half does nothing at all; an ungated half raises them exactly where it did. |
| `docs/adr/0032-serial-uart.md` (4 hits, items 3, 7 and the Consequences) | **ANNOTATED IN PLACE AND DATED** — §8. |
| `tests/machine/test_serial_uart.c:1064` — "which is why `ser_tick` runs before the derive block (ADR-0032 D6)" | **NOT EDITED — out of bounds**, and its citation is stale in the same way the code comment's was. **Owner: the next release that edits R0417's suite for a reason of its own; trigger: any edit to that file.** Recorded in ADR-0032 D7's annotation too, so the trigger is not only here. |

### `at rest` / `hunting`

| site | disposition |
|---|---|
| `src/machine/am_chipset.c:5405` — `ser_tx`'s "at rest every colour clock is a bit boundary" | **ANNOTATED IN PLACE** (deviation D-4): still true, because the SERDAT write clears bit 0 in the write itself. |
| `src/machine/am_chipset.c:5458/:5466` — the boundary comment and the rest arc's own `/* nothing to send - at rest */` | **VERIFIED TRUE, unchanged.** That store is the whole of what the TX gate skips. |
| `src/machine/am_chipset.c:5488/:5584` — `ser_rx`'s "0 means hunting" and `/* back to hunting */` | **VERIFIED TRUE, unchanged.** `ser_rx_cnt == 0` is the RX predicate's load-bearing term, and its meaning here is exactly the one the predicate uses. |
| `src/machine/am_chipset.c:708` and `include/aminds/am_chipset.h:2032` — the reset posture and edge-vs-level hunting | **VERIFIED TRUE, unchanged.** |
| `src/machine/am_chipset.c:3991` — a Copper/disk sentence containing "restart" | **FALSE POSITIVE** (matched "at rest" inside "that restart"). |
| `include/aminds/am_input_bridge.h:56` — "bytes dropped while hunting for FRAME_VER" | **FALSE POSITIVE** — a different subsystem's word. |
| `tests/machine/test_serial_uart.c:858`, `:1248-1249` | **NOT MODIFIED**, by ADR-0043's Constraints, and green. Their being unchanged is what makes them evidence; M4, M5, M6 and M8 are caught by them. |

### `UARTBRK IS NOT HERE` / `every DMA channel off` / `order between them is`

| site | disposition |
|---|---|
| `am_chipset.c` — `ser_tx`'s "UARTBRK IS NOT HERE, deliberately" | **VERIFIED TRUE, unchanged, and now DRIVEN**: scenario `peridle` and group G7 show UARTBRK moving TXD while `ser_quiet` stays 0x03, which is what makes D2's non-invalidation of ADKCON safe rather than merely untested. |
| `am_chipset.c` — the engine banner's "it can run with every DMA channel off" | **ANNOTATED IN PLACE AND SHARPENED** (D5's instruction): the gate is keyed on the halves' own state and reads DMACON nowhere, so the sentence is unchanged and a reader meeting the early return is answered on the spot. |
| `am_chipset.c` — `ser_tick`'s "so the order between them is FREE" | **ANNOTATED IN PLACE AND RE-VERIFIED**, not deleted. |

### `every colour clock`

| family | disposition |
|---|---|
| **four hits in `tests/machine/test_serial_uart.c`** (`:592`, `:657`, `:819`, `:832`) — D5 names this count exactly | **ALL FOUR VERIFIED TRUE AND UNMODIFIED.** Each is a statement about the TXD LEVEL at every colour clock of a bit, not about the tick running: `:592`/`:657` the transmit walk, `:819` "while ADKCON bit 11 is set, TXD reads 0 at every colour clock", `:832` the resumed levels outside the break. The gate changes none of them — `am_chipset_serial_tx` is a pure read and is never gated — and all four are green in `verify`, which is the evidence. |
| `include/aminds/am_timing.h:246`, `src/machine/am_bus.c:55` — the mirror equalling its source | **FALSE POSITIVE, named as a family**: the bus/timing mirror, not the UART. |
| `include/aminds/am_chipset.h:128`, `:1277`, `:1593`; `tests/machine/test_blitter.c`, `test_denise_sprites.c`, `test_disk_dma.c`, `test_interlace_timing.c`, `test_timing_master_clock.c`, `check_blitter_structure.sh`, `check_denise_structure.sh`; ADR-0016/0036/0037/0040/0041/0042 | **FALSE POSITIVE, named as a family**: each is another engine's or the clock's own per-CCK property, and none can be falsified by a serial change. |
| `docs/adr/0041`, `docs/adr/0042` | **LEFT**: R0432's and R0433's ADRs, out of bounds, and each already dispositioned this release's shape as "outside D5's bounds" in the mirror direction. |

### The release's own documents and `CLAUDE.md`

`docs/adr/0043`, the Gate 0 record, both Gate 2 reviews, the release
document and the specification carry 132 hits between them: **this
release's own text, left as written.** A Gate 0 record or a Gate 2
review retro-fitted to the answer would stop being a record.
**`CLAUDE.md`: zero hits** for every term.

`CUSTOM_CHIPSET_MILESTONE_STATE.md`: **one hit**, the R0434 row already
opened at Gate 1 ("Gate 3 in progress"). **Left for Gate 5**, per
deviation D-3.

## 8. The ADR annotations (in place, dated 2026-09-04)

| ADR | what |
|---|---|
| **ADR-0032 D7** | the ordering decision **annotated, not changed**: the gate reads only serial fields, so the freedom among `ser_tick`'s three neighbours is untouched; the SECOND freedom — between the two halves — is attributed to **the code comment**, not to this ADR, and is re-verified with the argument (each helper reads only its own half's fields, so no cross-half read is added — the opposite of what R0432 found in ADR-0029 D7, recorded side by side so the two are not confused); the code comment's own "(Decision 6)" citation corrected, with the out-of-bounds twin in `test_serial_uart.c` given an owner and a trigger. |
| **ADR-0032 D5** | the TXD observable **satisfied UNCHANGED**, stated explicitly because a gate is exactly the kind of change that erodes a polling contract quietly: `am_chipset_serial_tx` is not called from `ser_tick`, neither predicate reads `adkcon`, and the level a consumer reads once per colour clock after the tick is the pre-change level at every colour clock of all eighteen goldens. |
| **ADR-0043 Status** | a **Gate 3 annotation block**: the branch, the commits, the verify counts, the measured `sizeof`, the host figure, and the three findings of §5 — including that D5 obligation 8 names two mutations that cannot be caught. **The ratified Decisions are not rewritten.** |

## 9. Verification

| check | before (`0f2d9b7`) | after |
|---|---|---|
| `cmake --build build --target verify` | **28,462 [PASS] / 0 [FAIL]**, exit 0 | **28,567 [PASS] / 0 [FAIL]**, exit 0 |
| the delta | — | **+105**: the new suite's 105 checks, exactly. **No frozen suite moved.** |
| `tests/check_bus_discipline.sh` | 6 green | 6 green |
| `tests/check_blitter_structure.sh` | 5 green | 5 green |
| `tests/check_denise_structure.sh` | 16 green | 16 green |
| `tests/check_no_dynamic_allocation.sh` | green | green (after §5(b)) |
| `tools/check_rpi4_driver_syntax.sh` | green | green |
| `cmake --build build-rpi4` (aarch64-none-elf) | green | **green** — `main.c`'s `_Static_assert`s evaluated; `sizeof(am_machine_t)` still 1,319,000 |
| `test_serial_uart` (R0417's 111 checks) | green | **green, file unmodified** |
| `timed68k` R0365 bit-identity | 26,916,013 steps / 134,782,603 CCK | **unchanged** |

## 10. The host figure (obligation 7) — the HOST PROXY, not a target figure

`timed68k`, Release (`build_release`, `-DCMAKE_BUILD_TYPE=Release`),
same host, same session, three runs each, over the guest's own
134,782,603 colour clocks. **The "before" configuration is commit 1,
whose `src/` and `include/` are `0f2d9b7`'s — so this measurement IS the
post-R0433 host base measured in this session, which is what obligation
7 (attempt 1's C-6) asks it to be compared against.** R0433's own Gate 3
notes §10 recorded 24.15 ns/CCK for that base; this session measures
24.19, a 0.2 % agreement across sessions.

| | run 1 | run 2 | run 3 | **median** | ns/CCK |
|---|---|---|---|---|---|
| **before** (`c1225e1`) | 3.261 s | 3.267 s | 3.244 s | **3.261 s** | **24.19** |
| **after** (`16772fa`) | 3.154 s | 3.141 s | 3.196 s | **3.154 s** | **23.40** |

**Saving: 0.107 s, or 0.79 ns/CCK of 24.19 — 3.3 %.** Speed against real
Amiga time: **11.65× → 12.05×**. The expectation ADR-0043 D5 obligation
7 records is "≈ 1 ns/CCK, i.e. ≈ 4 % of that base"; 0.79 and 3.3 % are
under it and in the right place.

**Two honest caveats, stated rather than buried.** First, the saving is
only about three times the run-to-run spread of these sets (0.023 s
before, 0.055 s after), so three runs each is thin evidence for a figure
this small; it is reported as medians with the raw runs so the reader
can judge, and nothing in this release's acceptance depends on it.
Second, and much more importantly, **this is the HOST PROXY and the host
under-weighs this engine by a factor of about seventy against the
reference target** — session 1 measured the same engine at 87.7 ns/CCK
on the Pi 4 against the host's 1.25 (`attribution.md` §7.3), which is
exactly why RTF-3 ranked this release last on the host and first on the
target. **The target figure is the point of the release, it is owed to
RTF-3's shared validation campaign, and it is Francesco's session
alone.** None of it was attempted, simulated or estimated here.

**Confirmed, as the obligation requires: the R0362 guest writes NO
custom register at all** (`tests/execution/rulez.c` contains no
`$DFF000` reference of any kind; its only I/O is a `trap #15` to the
harness). The UART therefore runs the whole guest with SERPER 0, an
empty buffer and an undriven pin — `ser_quiet` is 0x03 from
`am_machine_reset` onwards and `ser_tick` returns at its first line on
every one of the 134,782,603 colour clocks. That is the fully-gated best
case, the right instrument for this release and the wrong one to
generalise from.

## 11. Bare-Metal Target Validation this release will eventually need

Named, not performed (Manifest §5.5):

1. The R0362 guest under `aminds_rpi4_boot.elf` on the reference Pi 4,
   wall clock per modelled second, before and after this change, folded
   into RTF-3's shared campaign — ADR-0043 D5 obligation 7's target
   figure, expected large (session 1's 87.7 ns/CCK of the ungated 1,042,
   about half of the gated machine's remaining 85).
2. Confirmation that the `_Static_assert` on `sizeof(am_machine_t)`
   holds in the image actually booted. The cross build compiles it here,
   which is the strongest host-side evidence available and is not the
   same thing as running it.

Nothing else. The gate adds no register, no bus participant, no
interrupt and no HAL surface.

## 12. What could not be done, and what is left open

* **The target figure** (above) — Francesco's, by rule.
* **The state-file rows** — Gate 5's, per deviation D-3: "R0434 — target
  figure owed" on the RTF-3 campaign row of
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d, and closing the R0434 row's
  "Gate 3 in progress".
* **`tests/machine/test_serial_uart.c:1064`'s stale "(ADR-0032 D6)"** —
  out of bounds (§6.5); owner and trigger recorded here and in ADR-0032
  D7's annotation.
* **The three redundant predicate terms** — kept, by rule (§11.1) and by
  §7.2's redundant-defence reading, and now MEASURED as redundant rather
  than assumed load-bearing (§5(a), G9). Whether ADR-0043 D1 should say
  so in its own clean text is **Gate 5's clean-text question, not Gate
  3's**: Gate 3 does not edit ratified decision text.
* **`CLAUDE.md`'s `effortLevel` claim** — outside this release's bounds,
  carried forward for the fourteenth time.
* **Nothing was left uncertain about MC68000 or Amiga hardware
  behaviour.** No §6.4 stop-and-flag was required.
