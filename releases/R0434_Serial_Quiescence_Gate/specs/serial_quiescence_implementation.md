# R0434 — Technical Specification: the serial quiescence gate

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code and before
any test code, per §4.1.
**Branch:** `release/r0434-serial-quiescence-gate`, cut from `main` at
**`0f2d9b7`** — the commit that records Francesco's ratification of
ADR-0043 and opens Gate 3. Verified before the branch was cut and
before every commit on it.
**Authority (§11.1):** Manifest → `R0434_Serial_Quiescence_Gate.md` →
**ADR-0043, RATIFIED by Francesco 2026-09-04 ("ok ratifico") as it
stands after Gate 2 attempt 2** → the acceptance tests → the code. This
document adds NO decision. It restates ADR-0043 D1–D5 by D-number with
the code-level rendering each needs to compile and be testable, inside
D5's bounds, and marks **[READING]** every place the ADR was silent or
under-determined and a choice had to be made. Every [READING] is
repeated in the Gate 3 notes for Gate 4 to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0434,
decided once by Gate 0's dependency analysis ("Opus for Gates 2 and
3"). Both settings files were READ, not assumed: this repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin and no `fallbackModel`**; the user-level `~/.claude/settings.json`
carries exactly three keys — `permissions`, `"model": "opus"` and
`agentPushNotifEnabled` — and **no `fallbackModel` and no
`effortLevel`**, so the effort actually applied cannot be observed from
inside the session and is recorded as **unobserved** rather than
claimed. This is the fourteenth consecutive record of it, and it means
`CLAUDE.md`'s claim that the user file "already forces `effortLevel:
max` globally" remains untrue of the files as they stand. No fallback
was observed.

**Authority boundary.** Host-testing layer only. **No Bare-Metal Target
Validation is performed or simulated** — that step is Francesco's
alone, and ADR-0043 D5 obligation 7's *target* figure is explicitly
owed to RTF-3's shared campaign, his session. The release is **not**
declared frozen; Gates 4 and 5 remain separate, explicit steps. The
branch is not merged and not pushed.

---

## S-1 — What this release makes the machine do

Nothing, observably. The deliverable is an **equivalence**, which is
why the acceptance suite's job is to try to falsify it rather than to
assert new behaviour.

Since R0417 `ser_tick` has run both UART arcs on every colour clock.
On a machine whose transmitter is **at rest** the whole per-clock
effect of `ser_tx` is `ser_tx_cnt = 0`; on a machine whose receiver is
**hunting on an unchanged pin** the whole per-clock effect of `ser_rx`
is `ser_rx_prev = ser_rxd`. Both are no-ops exactly when the third TX
term and the second RX term of ADR-0043 D1's predicates hold (F-SQ1,
F-SQ4). After this release a colour clock on which a half is in that
state skips that half's arc entirely, and a colour clock on which both
are skips the whole function at its first line.

The target measurement is the reason: session 1 weighed the ungated
serial engine at 87.7 ns/CCK of the idle guest's 1,042, and with the
audio and Denise gates in it is essentially the whole remaining gap
between the gated machine (23.5 s) and the floor (12.1 s)
(`research/RealTime_Fidelity_Recovery/attribution.md` §8.1). The host
proxy weighs the same engine at 1.25 ns/CCK — a ~70× host→target
factor — so **the host figure this Gate produces is a proxy and is
labelled one** (S-10).

---

## S-2 — D1 rendered: the field, its type, its placement, its reset

**The field.** `am_chipset_t` gains exactly one byte:

```c
    uint8_t  ser_quiet;      /* R0434 (ADR-0043 D1) */
```

**Bit 0 (TX)** is 1 iff

```
ser_tsr == AM_CHIPSET_SER_TSR_IDLE && ser_dat == 0 && ser_tx_cnt == 0
```

**Bit 1 (RX)** is 1 iff

```
ser_rx_cnt == 0 && ser_rx_prev == ser_rxd
```

Both are pure functions of `am_chipset_t`'s own serial scalars. Neither
is readable through any register: no `am_chipset_custom_read` case, no
accessor, no HAL surface.

**[READING] R-1 — where the byte is declared.** D1 says "after
`den_hist`, beside R0433's flags". Rendered as: immediately after
`den_spr_quiet`, i.e. the last declaration of the struct. Two frozen
suites compare this struct's PREFIX up to `offsetof(am_chipset_t,
den_hist)` — `test_timing_master_clock.c:919` and
`test_denise_collisions.c:1252` — and a field declared before
`den_hist` would break them for a reason no reader would connect to
quiescence. **Measured, not predicted** (D5's own obligation), with the
byte actually inserted into a copy of the header and a probe compiled
against both trees:

| | `sizeof(am_chipset_t)` | `sizeof(am_machine_t)` |
|---|---|---|
| `0f2d9b7` as it stands | 8,056 | 1,319,000 |
| with `ser_quiet` inserted | **8,056** | **1,319,000** |

`offsetof(am_chipset_t, den_spr_quiet)` is 8,050, so `den_spr_quiet`
was the last live byte at 8,050 of an 8,056-byte struct and five bytes
of tail padding followed it. The byte lands there. **Erratum 3b's
registered trigger ("the next release that touches `src/hal/rpi4/`")
therefore does NOT fire**, and `src/hal/rpi4/main.c` and
`src/hal/rpi4/mmu.h` are NOT edited — D5 puts them in bounds precisely
so that the *measured* figure is what they state, and the measured
figure is the figure already in them.

**[READING] R-2 — where the byte is DOCUMENTED.** The declaration sits
with the Denise flags at the end of the struct; the field is the
UART's. So the paragraph that defines it is appended to the **UART's
own field-documentation block** (the one that closes with `ser_ovrun`),
and the declaration carries a one-line pointer to it. The alternative —
documenting a serial field inside the Denise block because that is
where the bytes happen to be — would put the definition where no reader
looking for it would go.

**Reset and init: 0x03, each with its own line.** From ADR-0032 D1's
reset column: `ser_tsr` = $0001 = `AM_CHIPSET_SER_TSR_IDLE`, `ser_dat`
0, `ser_tx_cnt` 0 (so bit 0 holds); `ser_rx_cnt` 0, `ser_rxd` = 1 =
`ser_rx_prev` (so bit 1 holds). Both functions get the line: `init`
memsets and then writes every field whose canonical value is not zero,
and `reset` may not memset (`initialized` has to survive), so a field
left out of either is a machine that is not the same machine after a
`RESET` instruction as it was after composition. This is R0432's
ratified deviation D-1 and R0433's R-2, applied a third time — and here
D1 and D2 name init explicitly, so it is not a deviation at all.

**[READING] R-3 — the two lines' positions.** In `am_chipset_reset`,
immediately after `chipset->ser_ovrun = 0u;`, i.e. at the end of the
UART's own eleven-scalar reset block: every other engine's quiescence
flag sits inside its own engine's reset block (`aud_quiet` at the
audio block, `den_pf_quiet`/`den_spr_quiet` at the Denise block). In
`am_chipset_init`, immediately after `chipset->den_spr_quiet = 1u;`,
i.e. with the other two gates' flags: init's non-zero block is
organised by *release*, not by engine, and the three quiescence flags
are already grouped there.

---

## S-3 — D2 rendered: the invalidation sites, and the sites that are not

**Cleared in exactly two places.**

1. **The SERDAT write case** (`am_chipset_custom_write`, `case
   AM_CHIPSET_CUSTOM_SERDAT`): `chipset->ser_quiet &= (uint8_t)~(uint8_t)0x01u;`

   **[READING] R-4 — the clear goes at the TOP of the case, before the
   `if (value != 0u)` guard.** D2 requires the clear to be
   unconditional ("a rule with no exception is the one a reader can
   verify"); putting it above the existing guard is the only position
   in which the source itself shows that, and it keeps the guard — the
   node01A5 all-zeros no-op — byte-identical.

2. **The RXD seam** (`am_chipset_serial_rx`): `chipset->ser_quiet &=
   (uint8_t)~(uint8_t)0x02u;`, immediately after the `ser_rxd` store.
   The seam has **no caller in `src/` at all**; its only callers in the
   repository are six sites in `tests/machine/test_serial_uart.c`
   (groups 1, 4 and 8). Several seam calls between two ticks each clear
   the bit; the next tick's arc compares the final level with
   `ser_rx_prev`, exactly as the ungated model does.

**Set in exactly four places:** `am_chipset_init`, `am_chipset_reset`
(S-2), and the two re-derivation helpers, which are **`|=`-only and
never clear** (D2, *attempt 2: C-6*). Each helper is entered only when
its bit is already 0 — that is the condition under which its arc ran —
so a set-only helper is exact, and a full re-assignment
(`flag = predicate ? 1 : 0`) would introduce a third and a fourth
CLEARING site and falsify the very statement D5 pins. This is R0433's
rendering R-4, applied for the same reason.

**Not invalidated, with the reason (F-SQ1, F-SQ4), and each one is
directly tested (S-8, scenario `peridle`):**

| write | why no invalidation |
|---|---|
| SERPER | neither predicate reads `ser_per`; the interval is consumed only when a bit is loaded |
| ADKCON's UARTBRK | a mask applied in `am_chipset_serial_tx`, the TXD observable (ADR-0032 D5) — never in the tick |
| INTREQ / INTENA | the arcs raise TBE/RBF and never read them; `ser_rx`'s OVRUN test reads INTREQ but only inside a character, i.e. with `ser_rx_cnt != 0`, where the RX bit is 0 already |
| SERDATR reads | they compose from state and clear nothing |

---

## S-4 — D3 rendered: the two helpers and the tick

```c
static void ser_requiet_tx(am_chipset_t *chipset)
{
    if (chipset->ser_tsr == AM_CHIPSET_SER_TSR_IDLE
            && chipset->ser_dat == 0u
            && chipset->ser_tx_cnt == 0u) {
        chipset->ser_quiet |= 0x01u;
    }
}

static void ser_requiet_rx(am_chipset_t *chipset)
{
    if (chipset->ser_rx_cnt == 0u
            && chipset->ser_rx_prev == chipset->ser_rxd) {
        chipset->ser_quiet |= 0x02u;
    }
}

static void ser_tick(am_chipset_t *chipset, int *changed)
{
    if (chipset->ser_quiet == 0x03u) {
        return;                         /* at rest AND hunting on an unchanged pin */
    }
    if ((chipset->ser_quiet & 0x01u) == 0u) {
        ser_tx(chipset, changed);
        ser_requiet_tx(chipset);        /* the one place bit 0 is SET */
    }
    if ((chipset->ser_quiet & 0x02u) == 0u) {
        ser_rx(chipset, changed);
        ser_requiet_rx(chipset);        /* the one place bit 1 is SET */
    }
}
```

Byte-for-byte D3's own code block for `ser_tick`; the two helpers are
D2's "one line after `ser_tx` and one after `ser_rx`" spelled as the
functions D3's block already calls. **The arcs are not touched.**

**The direct comparison `ser_rx_prev == ser_rxd` is exact and not a
truncation**, because both fields are normalised to 0/1 at every
writer: the seam stores `(level != 0) ? 1 : 0`, `ser_rx` stores its own
normalised `level`, and reset and init store 1.

**[READING] R-5 — the helpers are placed immediately above `ser_tick`
and below `ser_rx`.** They must be after both arcs' definitions (C
needs the declarations only, but keeping them adjacent to their one
caller is this file's habit) and they are `static`, so nothing outside
this translation unit can call them — which is half of what D5's site
count asserts.

**The order between the halves stays free.** Each re-derivation reads
only its own half's fields: `ser_requiet_tx` reads `ser_tsr`,
`ser_dat`, `ser_tx_cnt`; `ser_requiet_rx` reads `ser_rx_cnt`,
`ser_rx_prev`, `ser_rxd`. The two sets are disjoint, and disjoint from
the other half's arc's writes. So the gate adds **no cross-half read** —
the opposite of what R0432 found in ADR-0029 D7, and the reason
ADR-0043's Amends clause annotates rather than amends.

---

## S-5 — D5's comment sites, annotated in place and not deleted

Three comment sites in `src/machine/am_chipset.c`, all inside D5's
bounds:

1. **The engine header's "it can run with every DMA channel off".**
   UNCHANGED and SHARPENED in place: the gate is keyed on the halves'
   own state, never on DMACON, so the sentence stays true and the
   annotation says why a reader who has just met a gate should not
   suspect otherwise.
2. **The `ser_tick` comment's "so the order between them is FREE".**
   RE-VERIFIED and kept, with the re-verification stated (S-4).
3. **The same comment's citation "(ADR-0032 Decision 6)".** CORRECTED
   to Decision 7. ADR-0032's item 6 is the register table ("SERDAT
   $030 W … Three rows; ADKCON bit 11 consumed"); item 7 is the
   ordering decision ("`ser_tick` with aud/dsk before `derive_ipl`;
   ordering among the three FREE"), which is what the comment is
   about. Both were read in `docs/adr/0032-serial-uart.md` before the
   edit, not taken on the reviewer's word. This is Gate 2 attempt 2's
   bounded remediation item 1 (attempt 1's O-6) carried into Gate 3:
   the line is being annotated anyway, so §6.5 is satisfied, and
   leaving a known-wrong citation in the file this ADR has just drawn
   attention to is the worse outcome.

   **Out of bounds and therefore NOT corrected:** the same stale
   citation in `tests/machine/test_serial_uart.c:1064` ("which is why
   `ser_tick` runs before the derive block (ADR-0032 D6)"). D5 and the
   release document both put that file out of bounds; it is
   dispositioned in the sweep with an owner and a trigger instead of
   being edited (S-9).

---

## S-6 — D5 rendered: the structural site count, inside the C suite

**The constraint.** `ser_quiet` is **cleared in exactly two places** —
the SERDAT write case and `am_chipset_serial_rx` — and **set in exactly
four** — `am_chipset_init`, `am_chipset_reset`, `ser_requiet_tx` and
`ser_requiet_rx` — and the two helpers are **called only from
`ser_tick`**.

**The mechanism, chosen explicitly and stated as new.** The project's
only precedent for a site-count constraint of this shape is R0433's
`tests/check_denise_structure.sh` check (15), a shell structural
script; R0432 pinned its invalidation behaviourally instead. No serial
structural script exists and creating a fourth engine script is new
scope (§6.5). So the constraint is pinned inside the new C suite as a
**source-text site count over `src/machine/am_chipset.c`**, read
through the `AM_SOURCE_DIR` compile definition that
`tests/machine/test_cpu_move_matrix.c` already uses for the opcode
table. **This is the first source-text site count inside a C suite for
an engine flag in this project**, and it is recorded as such rather
than presented as routine. The behavioural pin — the goldens and the
invariant — stands beside it, as R0432's did.

**[READING] R-6 — how the check attributes a line to a function.** The
suite scans the file line by line and maintains a "current function":
any line that begins at column 0, is not a preprocessor or comment
line, contains `(`, and does not end in `;` yields the identifier
immediately before its `(`. All six sites of interest live in
functions whose signature opens at column 0 on one line
(`am_chipset_init`, `am_chipset_reset`, `am_chipset_custom_write`,
`am_chipset_serial_rx`, `ser_requiet_tx`, `ser_requiet_rx`), so the
attribution is exact where it matters; a stale attribution elsewhere
cannot produce a false PASS, because the check asserts the *set* of
attributed function names, not merely their count. The SERDAT site is
additionally required to fall between `case AM_CHIPSET_CUSTOM_SERDAT:`
and the next `case` label inside `am_chipset_custom_write`.

---

## S-7 — D4 rendered: the serial-state golden

**The artifact.** `tests/machine/frozen/serial_state_<stem>.golden`,
one file per scenario, two header lines and then one record per
sampled colour clock. Fields, space-separated lower-case hex, no
padding, no prefix:

```
cck
ser_per ser_dat ser_tsr ser_tx_cnt ser_rsr ser_rx_cnt ser_rx_nbits
ser_datr ser_rxd ser_rx_prev ser_ovrun          <- ADR-0032 D1's own order
intreq&0801     <- TBE (bit 0) and RBF (bit 11)
txd             <- am_chipset_serial_tx(chipset)
ipl             <- am_chipset_ipl; ff if it does not return AM_OK
```

Fourteen columns plus `cck`. `ser_quiet` is **deliberately absent**:
the golden's whole value is that it was written by an engine that has
no such field.

**[READING] R-7 — the goldens live under `tests/machine/frozen/`.**
D4 says so directly for this release (ADR-0041 and ADR-0042 each
carried a stale `tests/machine/golden/`; R0432 and R0433 chose
`frozen/`, and R0432's Gate 5 froze the choice). No discrepancy to
record here.

**Provenance.** Commit 1 carries the suite and the goldens and its
parent is **`0f2d9b7`**, the last commit before any engine edit;
`src/` and `include/` at that commit contain **zero occurrences of
`ser_quiet`** (verified by grep before the edit — D5's deliberate
zero-hit sweep term). The generator is the suite itself compiled with
`-DAM_R0434_PREGATE`, under which the mask accessor returns a constant,
check mode refuses to run (exit 2, reason printed) and only
`--generate` is available.

**[READING] R-8 — `-DAM_R0434_PREGATE` makes the accessor return
0x03.** R0433's R-11 applied: the honest value for an engine with no
gate is "quiescent", because such an engine always ran the arcs a
quiescent engine would skip. The value is never asserted on — check
mode refuses to run under the macro — and the record stream cannot
depend on it, because the accessor is read-only, no caller of it writes
machine state, and no check-mode group runs under `--generate`.

**Determinism** is shown before anything is frozen: generate twice into
two directories from the same build and diff.

**The scenarios (D4's list, rendered).** Two PAL frames of records is
the bound; every scenario is inside it, and the hundred-frame idle run
is sampled once per line as D4 requires.

| # | stem | D4 clause | records |
|---|---|---|---|
| 1 | `g2anchors` | group 2 — the four transmit anchors at SERPER 371, end to end | 16,000 |
| 2 | `g2stream` | group 2 — a second word written three bit times into the first: no idle gap | 8,200 |
| 3 | `g3uartbrk` | group 3 — UARTBRK set mid-bit-3 and released mid-bit-6 under a running word | 4,200 |
| 4 | `g4rx8` | group 4 — LONG=0, LONG=1 and a 0 stop bit, at RATE 7 | 400 |
| 5 | `g4rx9600` | group 4 — the same frame at SERPER 371 | 4,200 |
| 6 | `g5ovrun` | group 5 — two characters with gap 0: OVRUN and CC-29's overwrite | 300 |
| 7 | `g6ints` | group 6 — TBE and RBF through the R0407 backbone, in the IPL column | 700 |
| 8 | `g7pal` | group 7 — $03AB at SERPER 371 on PAL | 4,464 |
| 9 | `g7ntsc` | group 7 — the same on NTSC | 4,464 |
| 10 | `g8break` | group 8 — the break looped back through the seam: one character, then silence (320 seam calls) | 320 |
| 11 | `g8det` | group 8 — one PAL frame, every DMA channel live, **70,824 seam calls** and a SERDAT write every 2,003 clocks: the seam's heaviest client | 70,824 |
| 12 | `idle100` | (i) a hundred idle PAL frames, sampled per line | 31,200 |
| 13 | `serdatidle` | (ii) SERDAT while idle, then $0000 **while at rest**, then a second word before the first finishes | 12,000 |
| 14 | `lastbit` | (iii) the final bit interval — 372 clocks with the shifter at $0001 and the count running down | 900 |
| 15 | `rxbounce` | (iv) RXD 1→0→1 by two seam calls between one pair of ticks, three times | 400 |
| 16 | `breakrx` | (v) a break of forty bit times, then released: one character, then silence | 600 |
| 17 | `peridle` | (vi) SERPER and UARTBRK changed while idle — D2's "not invalidated" list, directly | 400 |
| 18 | `txbrk` | (vii) a word transmitted under UARTBRK: the shifter runs, the pin reads 0 | 4,200 |

**[READING] R-9 — group 8's two-machine determinism run is recorded as
ONE machine's golden.** D4 says so (*attempt 2: C-2*). The run's
cross-machine agreement needs no new code at all: R0417's group 8
already `memcmp`s the whole `am_chipset_t` between two machines driven
identically, so the moment `ser_quiet` exists that check covers the new
field for free, under 70,824 seam calls (attempt 2's O-2). That suite
is not modified.

**[READING] R-10 — group 6's two halves run on ONE machine at one
SERPER.** R0417 runs the TBE half at SERPER 371 on one machine and the
RBF half at RATE 7 on another; a scenario is one machine, so both halves
run here at RATE 7 with INTENA enabling both bits. The observables — the
IPL the backbone presents, the edge/level distinction, the clear — are
the same ones; only the baud rate differs, and the UART's arithmetic is
the SERPER counter's (group 7's own finding).

**[READING] R-11 — where a scripted write or seam call lands.** R0432's
R-6 and R0433's R-8 unchanged: the script runs BEFORE the colour clock's
`am_bus_elapse` and writes through `am_chipset_custom_write` or calls
`am_chipset_serial_rx`, neither of which costs machine time; the record
is taken AFTER the elapse.

**[READING] R-12 — the receive feeder's cadence is R0417's own.**
`feed_bits` sets the pin ONCE PER BIT, before the interval's colour
clocks, "which is what a wire does". The scenarios here do the same:
one seam call at each bit boundary of a frame, and none between frames,
so the pin rests where the last bit left it and the receiver's half can
gate between characters. Only `g8det` drives the seam on every colour
clock, because that is what R0417's own determinism run does.

---

## S-8 — Acceptance tests: `tests/machine/test_serial_quiescence.c`

Written BEFORE the implementation and committed before it (D4's
two-commit shape). Groups:

- **G1 — the goldens and the invariant.** Every scenario replayed and
  compared byte for byte against its frozen file, with the first
  differing record printed on both sides. In the same pass, **obligation
  2 in both directions at every recorded colour clock**: `bit ⟹
  predicate` and `predicate ⟹ bit`, per bit, with the predicates
  computed in the suite's own words from ADR-0043 D1 and never read out
  of the engine.

  **The instants, stated precisely.** The recorded instants are the
  post-tick ones. At those, equality is exact for both bits: if a bit
  was 0 the arc ran and the helper re-derived it; if it was 1 nothing
  ran and nothing its predicate reads could have changed. The suite
  ALSO checks the mid-instants — after the setup and after every script
  step, i.e. between two ticks — but there it checks **soundness only**
  (`bit ⟹ predicate`), and the reason is a precision this Gate owes
  D1's sentence "each equals its definition at every inter-tick
  instant": the SERDAT clear is UNCONDITIONAL by D2's own decision, so a
  value-neutral write — SERDAT $0000 while the transmitter is already at
  rest, which scenario `serdatidle` performs deliberately — leaves bit 0
  at 0 with its predicate still true until the next tick puts it back.
  That is over-approximation in the SAFE direction, identical in kind to
  R0432's, and the unsafe direction is what soundness forbids at every
  instant. Recorded here, not glossed.

- **G2 — obligation 2's direct reset checks.** `ser_quiet == 0x03`
  directly after `am_chipset_reset` with no colour clock in between,
  AND after `am_machine_reset` (whose twenty colour clocks both halves
  spend quiescent), AND after `am_machine_init`. Soundness alone cannot
  reach a reset that leaves a bit 0 — nothing would be set, so nothing
  could be unsound, and the only symptom is a saving that silently is
  not there.

- **G3 — obligation 4, the last-bit interval.** On scenario (iii)'s
  driver: the TX bit is 0 on **every** clock from the shift that brings
  `ser_tsr` to $0001 until the count reaches 1 — **372 clocks at
  SERPER 371** — and 1 on the clock the rest arc zeroes the count. The
  count 372 is asserted, not assumed, and it is derived in the suite
  from node01A1's own rule (`RATE + 1`).

- **G4 — obligation 5, the seam between two ticks.** Two seam calls
  1→0→1 between one pair of ticks: each call clears the RX bit
  (observed between the calls), no character starts (`ser_rx_cnt`
  stays 0, `ser_datr` stays 0, RBF stays clear), and the bit is set
  again after the next tick.

- **G5 — obligation 6, the break.** A break longer than a character,
  then released: exactly one character completes, the word is $0000,
  and nothing follows.

- **G6 — the structural site count (S-6).**

- **G7 — D2's "not invalidated" list, directly.** SERPER and ADKCON
  written on an idle machine leave `ser_quiet` at 0x03 across the
  whole scenario, while the TXD observable follows UARTBRK — which is
  the pair of facts that makes the omission safe rather than merely
  untested.

- **G8 — the two clears observed directly**, before any tick: a SERDAT
  write clears bit 0 and only bit 0; a seam call clears bit 1 and only
  bit 1.

**Invariance (obligation 3).** `tests/machine/test_serial_uart.c` is
**not modified** — D5 and the release document both forbid it, and its
111 checks are evidence precisely because this release does not touch
them. The keyboard suites are unaffected by construction: they feed
CIA-A's SP/CNT through `am_cia_serial_input` and never call this seam.

**Bare-Metal Target Validation this release will eventually need —
NAMED, NOT PERFORMED (§5.5):**

1. The R0362 guest under `aminds_rpi4_boot.elf` on the reference Pi 4,
   wall clock per modelled second, before and after this change, folded
   into RTF-3's shared campaign — ADR-0043 D5 obligation 7's target
   figure.
2. Confirmation that `src/hal/rpi4/main.c`'s `_Static_assert` on
   `sizeof(am_machine_t)` holds in the image actually booted. The cross
   build compiles it here, which is the strongest host-side evidence
   available and is not the same thing as running it.

Nothing else. The gate adds no register, no bus participant, no
interrupt and no HAL surface.

---

## S-9 — Bounds: every file this Gate may touch

| file | what |
|---|---|
| `include/aminds/am_chipset.h` | the field; the UART block's paragraph; the engine's description |
| `src/machine/am_chipset.c` | `ser_tick`, the two helpers, the SERDAT case, `am_chipset_serial_rx`, reset, init, the three comment sites of S-5 |
| `tests/machine/test_serial_quiescence.c` | new |
| `tests/machine/frozen/serial_state_*.golden` | new |
| `CMakeLists.txt` | the target, `add_test`, the `verify` line |
| `releases/R0434_Serial_Quiescence_Gate/**` | this spec, the notes, the validation report |
| `docs/adr/0032-serial-uart.md` | D7 (and D5 if the TXD observable's description needs the gate mentioned) — annotated in place, dated, never rewritten |
| `docs/adr/0043-serial-quiescence-gate.md` | the Status block gains a Gate 3 annotation; the ratified Decisions are not rewritten |

**Not touched, each for a stated reason:** `src/hal/rpi4/main.c` and
`mmu.h` (the measured `sizeof` does not move — S-2);
`tests/machine/test_serial_uart.c` and every other frozen suite (D5,
and their being unmodified is what makes them evidence);
`CUSTOM_CHIPSET_MILESTONE_STATE.md` (the release document's Gate plan
assigns the live-register rows to Gate 5 — R0433's deviation D-3, the
same boundary).

---

## S-10 — The figures, the builds and the mutations

**The host figure (obligation 7).** `timed68k`, Release build, same
host, same session, three runs before (at commit 1) and three after (at
commit 2), medians reported, **against the post-R0433 host base
measured in that same session** — R0433's Gate 3 notes §10 recorded
24.15 ns/CCK over 134,782,603 CCK, and that capture, not
`attribution.md` §4's superseded 62.77, is the number this release is
measured against. The expectation is ≈ 1 ns/CCK, i.e. ≈ 4 % of that
base. **It is the host PROXY and is labelled one**; the target figure —
expected large, about half of the gated machine's remaining 85 ns/CCK —
is owed to RTF-3's campaign and is Francesco's session alone.

**The builds:** `cmake --build build --target verify` before and after;
`tests/check_bus_discipline.sh`, `tests/check_blitter_structure.sh`,
`tests/check_denise_structure.sh`, `tests/check_no_dynamic_allocation.sh`;
`tools/check_rpi4_driver_syntax.sh`; the `build-rpi4`
(`aarch64-none-elf`) cross build, for `main.c`'s `_Static_assert`.

**The mutations (D5 obligation 8), each applied to a working tree, the
affected suites rebuilt and run, the failing counts recorded, the
source restored and verified byte-identical afterwards:**

| # | mutation | expected detector |
|---|---|---|
| M1 | `ser_tx_cnt == 0` dropped | G3 / `lastbit` |
| M2 | `ser_dat == 0` dropped | `serdatidle` |
| M3 | `ser_rx_prev == ser_rxd` dropped | G4 / `rxbounce`, and the goldens |
| M4 | `ser_rx_cnt == 0` dropped | any receive scenario |
| M5 | the SERDAT clear removed | a word never sent — every transmit golden |
| M6 | the seam clear removed | `breakrx`, `g4rx*`, and obligation 2's `bit ⟹ predicate`; **`rxbounce`'s golden CANNOT see it** (attempt 2's O-1) and its bit assertion is what kills it |
| M7 | a re-derivation placed BEFORE its arc | the goldens and the invariant |
| M8 | the early return keyed on `!= 0` instead of `== 0x03` | one half frozen — every scenario in which one half runs while the other rests |
| M9 | reset or init leaving a bit 0 | G2's direct post-reset checks and the structural count |
| M10 | the HAL `sizeof` figure edited without measuring | the compiler, twice (`check_rpi4_driver_syntax.sh` inside `verify`, and the `build-rpi4` cross build) |

---

## S-11 — Out of scope, restated so the tests do not drift

The arcs; the bit interval; CC-28's sampling phase; SERDATR's
composition; UARTBRK's pin mask; the input bridge; other engines; the
build reserve; next-event scheduling (ADR-0043's Future implications,
E1); the target measurement. Nothing in this suite may assert a *new*
behaviour of the UART — every behavioural fact it touches is R0417's,
and the only new object in the world is a derived flag no register can
see.
