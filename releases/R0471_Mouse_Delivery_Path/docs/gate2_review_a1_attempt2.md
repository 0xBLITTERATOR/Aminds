# R0471 — Gate 2 Architecture Review, attempt 2: ADR-0034 Amendment A1 revision 2, paired with ADR-0055 Amendment A1

**Subject, as one decision in two documents:**
`docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:569-861`
(`## Amendment A1 … revision 2`, PROPOSED 2026-09-18) and
`docs/adr/0055-disk-sense-lines-no-drive.md:387-468`
(`## Amendment A1`, PROPOSED 2026-09-18).

**Verdict: FAIL.** Six blocking findings, eleven conditions. Five of the
eight claimed repairs land and are correct; one lands and is incomplete in
a way that reaches Historical Fidelity; one lands and introduces a new,
non-backward-safe defect; and **one did not land at all — it is false
against the artefact it cites, and the obligation it derives would damage a
working guard.**

**Authority.** This is a recommendation, not a gate-pass. A1 amends two
ratified ADRs and a frozen cross-codebase artefact, so the decision is
Francesco's under Manifest §6.3 and Roadmap Sec 3. Gate 2 cannot approve it
forward.

**Model and effort, read rather than assumed (§7.2).** This review ran on
**Opus 5** (`claude-opus-5`), this Gate's frontmatter default. The Machine
Timing design-phase override in `CLAUDE.md` is CLOSED (2026-08-24), so the
ordinary Gate Model Policy applies; no Fable invocation was attempted and no
fallback was observed or is recorded. Settings actually opened: the
repository's `.claude/settings.json` carries a `permissions` block and **no
model key and no `effortLevel`**; the user-level `~/.claude/settings.json`
carries `"model": "claude-fable-5-1[1m]"` and **no `effortLevel`**. "Effort
Max" is therefore **not configured in either file** and this review does not
claim it; the effort in force is the CLI default.

**Blind-review discipline.** Every quotation below was re-read from the file
it comes from, every number recomputed from its source, and the two
load-bearing guard claims were **executed** rather than argued (§6 and §11).
Where this review says a file says something, the file was opened at the
line given.

---

## 1. What is genuinely new

Four things, separated because they carry different risk:

1. **A second Ordered Input Event family behind one link.** Since R0419 the
   offload has had exactly one — `{MAKE, BREAK, RESET, STATUS}`, all
   keyboard, all terminating in one model owning one CIA-A seam. A1 adds a
   family terminating in a *different* model owning *different* seams in a
   *different* component (the chipset, plus CIA-A port A), sharing one
   frame, one SEQ counter and one recovery rule.
2. **The first real caller of ADR-0033's three controller-port seams.**
   R0418 built them with an explicit computed call-granularity contract
   (`include/aminds/am_chipset.h:3706-3731`) and left them with no caller
   outside `tests/machine/test_ports.c` — verified. A1 is the release that
   fires ADR-0033 D3's and D9's own triggers.
3. **The first amendment to a frozen, two-codebase wire contract.**
   Everything else this project has amended lived in one tree; this one
   ships separately on an RP2040.
4. **A second named caller admitted to a deliberately fenced CIA-A seam**
   (ADR-0055 D5) — a fence whose own stated reason names this release.

**No new CPU state, and no new bus participant.** The pointing model sits
outside the per-CCK catch-up loop and outside `am_machine_t`, so
`machine_state_equal`'s whole-struct memcmps are unaffected, exactly as for
`am_kbd_model`. Determinism and reproducibility are untouched by
construction; that is worth stating once and is not revisited below.

---

## 2. Question 1 — the eight claimed repairs, one by one

### R1 (B-1, the fenced seam) — **LANDED, correct in substance.**

Verified independently:

- The guard passes on `main` today (executed: `rc=0`, four clauses PASS),
  so "the fence works" is a live fact, not a recollection.
- `0xC0u` occurs **nowhere** in `am_cia.c`, `am_chipset.c` or `am_cia.h`
  (grep returned empty) — A1's freeness claim is true.
- "PA6/PA7 exist today only in prose" is **true**: every
  `am_cia_port_a_pin` call in `src/` passes bit `0u` (OVL,
  `am_memory.c:685`, `am_machine.c:562`) or bit `1u` (LED,
  `guest.c:803,859`). Nothing reads 6 or 7.
- Two callers with **disjoint literal masks** preserve exactly the property
  D5 exists for — that *the disk derivation* cannot reach PA0/PA1/PA6/PA7.
  Widening `0x3Cu` is correctly rejected outright.
- **A1.2(3)'s `single_tu_link_stubs.c` reasoning is correct**, and this
  review checked it rather than accepting it: that file exists for symbols
  referenced *by `am_chipset.c`* (its own closing sentence), and the
  pointing model is not called from `am_chipset.c`, so no new cross-module
  reference appears and the two frozen harnesses stay byte-identical.
- **A1.2(4)'s stale-citation repair is correct**: `CMakeLists.txt:3058-3063`
  and `:3102` now carry CPU suites (`test_cpu_and`, `test_cpu_bra`,
  `test_cpu_tst` …), and the guard is registered at **`:3315`**.

See C-1 for the one defect: the admitted caller is not named.

### R2 (B-2, one model owns all four pot pins) — **LANDED; the decision is right, the argument is not sufficient.** See §3.

### R3 (B-3, the family-independent gap rule) — **LANDED and implementable; it creates a new coupling A1 does not consider.** See §4 and B-e.

### R4 (B-4, detach for the pointing device) — **LANDED, and it introduces a new defect.** See B-b.

### R5 (B-5, Amiga counts, scaling on the RP2040) — **LANDED, right placement, materially incomplete.** See §5, B-c and B-d.

### R6 (B-6, "annotated in place") — **LANDED and correct.**

The retraction is right and the remedy matches this project's own
precedent: ADR-0056:27 reads *"**Amends** (§24.2 …; each passage is
annotated in place at Gate 3)"* — verified. Deferring the D2/D4/D8
annotations to the Gate 3 addendum is the correct choice.

One over-statement, non-blocking (C-11): A1 says editing D2/D4/D8 now
*"would be the violation rather than the remedy"* under §11.1. §11.1 is an
authority **order**, not a prohibition on drafting an annotation marked
PROPOSED — and this ADR already carries a PROPOSED amendment in its own
body. The choice is sound; the justification claims more than the rule says.

### R7 (B-7, the margin withdrawn; latency-not-counts) — **LANDED; sound as far as it goes, and it stops one step short.** See §6.

### R8 (the session's own eighth finding) — **DID NOT LAND. It is false.** See §11.

---

## 3. Question 2 — is "one model owns all four pot pins" sufficient?

**The decision is correct. The argument for it is incomplete in four ways,
and two of them are blocking.**

Correct, and verified at the source: `am_chipset_pot_pins` is
`chipset->pot_pin = levels;` (`src/machine/am_chipset.c:3635`) — the whole
four-bit register, every call, no mask; ADR-0033 contemplates no masked
variant; so two per-port instances **would** clobber each other on every
call. A single instance is the right resolution and alternative (F) is
correctly rejected under §6.5. Note that `am_chipset_joy_pins` is *already*
per-port (`base = port * 4u`, `:3655-3663`), so the clobbering is specific
to the pot pins — which A1 states accurately.

What the decision does **not** yet answer:

**(a) Reset — BLOCKING, see B-f.** `am_chipset_init` and `am_chipset_reset`
both set `pot_pin = 0x0Fu` and `joy_pins = 0xFFu` (`am_chipset.c:277-279`,
`:794-804`); `am_cia_init` sets `port_a_input = 0xFFu` (`am_cia.c:39`) and
`am_cia_reset` *is* `am_cia_init` (`:434-443`). So a guest `RESET`
instruction clears every held button on all three surfaces at once. The
disk sense lines survive this because D3 re-derives them before every PRA
read — `tests/machine/test_disk_sense.c` case 9 pins exactly that
behaviour. **The buttons have no equivalent refresh.** Whether a held fire
button is silently released for ever, or heals within one sample, depends
entirely on a choice A1 never states: does the model write the seams every
tick, or only on change?

**(b) The model-side mirror — §15.6, and this ADR has already rejected this
shape once.** To compose a whole-register `pot_pins` write the single model
must hold a shadow of `pot_pin`, whose authoritative owner is
`am_chipset_t`. That is precisely the construct **ADR-0034 D9.4** rejected,
in this same document, in nearly these words: a model-side mirror that
*"counted bits clocked while no receiver was bound … and a model reset
zeroed it while the receiver kept its phase"*, repaired by *"asking the
owner"*. The mirror here may well be defensible — the model is the sole
writer — but "sole writer" is the argument D9.4 records as having failed,
and an amendment to this ADR owes that argument explicitly rather than by
omission.

**(c) Hot-plug.** A1.2(8) clears button and switch state on detach but never
says what the model writes to the three seams at that moment (`0x0Fu`,
`0xFFu`, `0xC0u` with both bits high?) or on re-attach.

**(d) Two clauses disagree about how many ports there are.** A1.2(5) gives
the single model *"a per-port device descriptor"* — two ports; A1.2(9) says
the port is *"declared, taken by the model at `bind` time — one constant"*.
Two devices need two constants. Worse, **the wire carries no port or device
index at all**: with a mouse and a joystick attached the model can only
infer the port from the packet TYPE (`PTR_*` → the mouse's port,
`SW_STATE` → the joystick's). That is a real wire-format property of a
frozen contract and it is nowhere stated. (C-2.)

**(e) A future second owner, named by ADR-0033 itself.** D9 records the
light-pen press switch and the paddle fire buttons as pot-pin observables
*"riding the same seams for free"*. "A single instance owning all four pot
pins" either forecloses a separate light-pen model or forces the light pen
into this one. Not a defect; a Future Implication the amendment owes
(C-3).

---

## 4. Question 3 — is the family-independent gap rule implementable, and does it lose state?

**Implementable: yes, and the reasoning is right.** The bridge detects the
gap on the packet *after* the loss (`src/hal/am_input_bridge.c:68-72`) and
records nothing about the lost packet, so the lost TYPE is genuinely
unknowable and a rule that does not need to know is the only implementable
one. Revision 1's "on a gap affecting pointing types" could not have been
written; revision 2's replacement can.

**State loss, sequence by sequence — no defect found in the rule itself:**

- `release_all()` runs **before** the current packet is applied
  (`am_input_bridge.c:68-74`), so if the packet that exposed the gap is
  itself a `PTR_BTN`/`SW_STATE`, the absolute state is re-established in
  the same call. Good.
- A gap between `PTR_DX` and `PTR_DY` of one sample applies one axis and
  loses the other — declared ("a lost displacement is simply lost"), and
  self-limiting. Acceptable.
- `SEQ` wrap `0xFF → 0x00` is contiguous and raises no false gap
  (`test_input_bridge.c:137-146`). Unchanged by A1.
- Resynchronisation is bounded because the absolute types are sent every
  sample — correct, but the bound is never **stated**: it is one sample
  period, 8 ms at the assumed 125 Hz. The prior review asked for the
  worst-case time a button can be wrong; it is still missing (C-4).

**The defect is not in the rule; it is in what the rule now costs the
keyboard.** See **B-e**.

---

## 5. Question 5 — is the Amiga-counts unit decision complete?

**No.** The unit and its placement are right, and verified at the primary
source rather than through the ADR: node0181, *"The mouse produces about 200
count pulses per inch of movement in either a horizontal or vertical
direction"*; node010A, *"For an Amiga with a 200 count-per-inch mouse …"*.
Putting the conversion on the RP2040 is the correct application of D5's
placement principle and keeps the Pi model device-neutral as claimed.

Three things are missing, and two of them are blocking (**B-c**, **B-d**,
and C-5). The decisive one is fractional scaling: the amendment says the
RP2040 *"converts from its device's CPI to Amiga counts before
packetising"* and stops there, which is not a specification of a conversion
— it is the name of one.

---

## 6. Question 4 — is the latency-not-counts argument sound?

**The withdrawal is right, the arithmetic is right, and the core argument is
right. It then stops one step short of the place it moved the risk to.**

Verified at the source:

```
static void ks_field(void *ctx)
{
    gov_field_paced(ctx);
    kbd_input_poll();                      /* drain UART0 RX into the bridge */
    am_kbd_model_tick(&g_kbd_model, AM_KS_FIELD_US);
}
```

`src/hal/rpi4/main.c:1583-1588`, with `#define AM_KS_FIELD_US 19967u` at
`:1146` → **50.08 calls/s**. The drain callback passed to the run is
`audio_drain_cb`, which touches no input. So revision 1's ~28,300 figure was
indeed computed for a call site the input path does not use, and withdrawing
it entirely rather than repairing it is correct.

**A single tick at the documented maximum, worked out.** 200 counts/inch ×
38 in/s = 7,600 transitions/s **per axis**; ÷ 50.08 = **151.8**, so ~152
phase transitions per axis per tick, ~304 `am_chipset_joy_pins` calls per
tick for a diagonally moving mouse, ~15,200 calls/s. Each call is a mask,
an OR and a two-axis loop — nothing downstream strains, no bus cycle is
taken, no slot is claimed (ADR-0033 D6). **Performance is a non-issue and
the seam contract is genuinely discharged inside the model.** The claim that
the tick bounds latency rather than counts is correct.

**Where it stops short.** D3's contract exists so that a *caller* cannot
lose **real** pin transitions. Under A1 there are no real pin transitions —
the model synthesises them from a displacement. The question therefore
ceases to be "is the seam called often enough" and becomes "does the
displacement survive the wire intact", and **that** bound is the int8 ARG,
the CPI truncation and the device's report rate — none of which A1
analyses. The honest restatement of D3's contract for this release is that
**the contract moves from the seam to the packet**; saying so is what makes
B-c and B-d obviously blocking rather than tidy-up.

**And the argument is made for displacements, then silently extended to
switches.** `SW_STATE` transports *absolute* pin states the model does not
synthesise. A diagonal joystick press closes two adjacent switches
(node0183) and two of the four diagonals change **both pins of one pair** —
ADR-0033's delta-2 case, where **CC-35** applies and the upper six bits are
held by convention. A1's sentence *"No transition is lost, because the
expansion is internal"* is true of motion and **false of switches**. The
prior review raised this as C-10; revision 2 does not mention CC-35
anywhere. (C-6.)

**What Gate 4 measures is mis-specified (C-7).** A1.3 commits Gate 4 to
*"measure the delivered presentation rate on the shipping image"*. Under
A1's own architecture that rate is a function of how far the tester moved
the mouse, not of the image — it is a measurement that cannot fail. What
actually discharges ADR-0033 D3's trigger is (i) that the field hook holds
~50 Hz under load, and (ii) the input-to-guest latency at that cadence.
Francesco's board sittings are this project's scarcest resource; an
unfalsifiable measurement spends one for nothing.

**One footnote for the restatement (C-8).** node010A's 38 in/s is derived at
`.017 sec`, the NTSC vertical blank. The shipping machine is PAL at
19.967 ms, where the same derivation gives 32.05 in/s and 6,410
transitions/s. 7,600 is therefore **conservative by ~19 %** on this machine
— not an error, but this release is the one that owes D3's restatement, so
it should say which standard the bound is stated at.

---

## 7. Question 7 — are the numeric claims right?

Recomputed independently, from the sources rather than from the ADR:

| claim | recomputation | verdict |
|---|---|---|
| 200 counts/inch | node0181, *"about 200 count pulses per inch"* | ✓ |
| 38 in/s is not a device limit | node010A: *"Velocity < (128 Counts * 1 inch/200 Counts) / .017 sec = 38 in/sec"* — the ceiling an 8-bit counter read once per vblank can represent | ✓ A1's corrected provenance is exactly right |
| 7,600 transitions/s | 200 × 38 | ✓ (per axis) |
| ~152 per axis per tick | 7,600 ÷ (10⁶/19967) = 151.8 | ✓ |
| "short by ~152×" | 7,600 ÷ 50.08 = 151.8 | ✓ |
| worse than the vblank sampling D3 rejects | D3 rejects 60 calls/s as short by ~127×; 50.08 < 60 and 152 > 127 | ✓ |
| 115200 8N1 = 11,520 B/s | 115200 ÷ 10 | ✓ |
| 3 × 5 B × 125 Hz = 1,875 B/s = 16.3 % | 1,875 ÷ 11,520 = 16.28 % | ✓ |
| (E) 7,600 × 5 = 38,000 B/s, over by 3.3× | 38,000 ÷ 11,520 = 3.299 | arithmetic ✓, **input wrong — see C-9** |

**C-9 — the alternative (E) budget uses the per-axis figure as a total.**
A1.3 states, correctly and in bold, that 152 is *"per axis"*. Two paragraphs
later A1.4(E) computes the rejected alternative's cost as `7,600
transitions/s × 5 bytes`. For a diagonally moving mouse both axes transition
independently, so the figure is ~15,200/s → **76,000 B/s → 6.6× over**, not
3.3×. The conclusion (reject (E)) is unchanged and unchallenged; the
internal inconsistency is the point, because it is the same class of defect
this release's own record has already withdrawn four times in a day.

---

## 8. Question 6 — does the ADR-0055 amendment preserve everything D5 exists to protect?

**Yes for what D5 protects. No for the adjacent guarantee D3 provides, and
that gap is not recorded.**

D5's purpose, in its own words, is that *"the disk derivation"* cannot reach
PA0 (OVL), PA1 (LED), PA6 or PA7 — *"not that those pins are unreachable by
anything"*. A1.1 states this accurately. Two callers with disjoint literal
masks preserve it exactly.

**Sequences I constructed to defeat it, and what happened:**

1. *Pointing model calls with `0xC0u`.* Writes PA6/PA7 only; the disk
   derivation's `0x3Cu` write preserves them (`am_cia.c:456`). **Safe.**
2. *Disk derivation runs between two button writes.* `am_chipset_disk_sense`
   composes `value = sel0 ? 0x3Cu : sense_bits` and passes literal `0x3Cu`
   as the mask (`am_chipset.c:3415-3435`), so bits 6-7 are untouched even
   when the drive answers `0xFFu` — which `test_disk_sense.c` already
   asserts. **Safe.**
3. *A machine `RESET`.* `am_cia_reset` → `am_cia_init` → `port_a_input =
   0xFFu`, inside `am_cia.c`, so clause (1) is satisfied and the guard is
   silent. The **disk lines self-heal** because D3 re-derives before every
   PRA read; **PA6/PA7 do not.** This is not a D5 violation — it is a hole
   in the guarantee D3 provides for the *other* bits of the same field, and
   the amendment extends the field's writer set without extending or
   disclaiming that guarantee. **This is B-f.**
4. *Staleness between writes.* Bits 2-5 are never stale to a guest by
   construction (D3). Bits 6-7 become a cache refreshed only at the model's
   own cadence — up to ~20 ms old. Defensible, but it is a new convention on
   a field whose entire Decision is about staleness, and it is undeclared
   (C-10).

**Three legs verified unchanged, by execution rather than assertion** —
A1.1's claim that the other three legs stand is true: the guard's run on
`main` reports `port_a_input` assigned only in `am_cia.c` (2 assignments),
`am_cia_port_a_input_bits` referenced from exactly one function, and
`am_chipset_disk_sense` referenced from exactly one site in
`timed_byte_read` — confirmed as the enclosing function at
`am_memory.c:532`, with the call at `:599`.

**C-1 — the second caller is admitted by description, not by name.** D5's
idiom is a counted set of **named** functions, and the script attributes
every reference to its enclosing function name. The amendment's table gives
the second member as *"the pointing/switch model's port-A entry"*. As
drafted, Francesco would ratify a named-set amendment one of whose members
is a function to be named later. Either name it now, or state explicitly
that the name is fixed by the Gate 3 addendum and recorded back into D5 at
ratification.

---

## 9. Question 8 — is the §28.3 split and the "one decision in two documents" framing correct?

**Yes in substance, with two repairs.**

- Mouse and joystick each meet §28.3 criteria (a new machine capability;
  new acceptance tests), so §28.3 forbids bundling them, and one shared
  amendment to a frozen cross-codebase contract is plainly better than two
  flag days. Revision 2's retraction of "R0472 consumes it unchanged" is
  correct and is exactly what A1.2(5) implies.
- **"Neither is implementable alone" is right for ADR-0055 A1 and
  over-stated for ADR-0034 A1.** Motion reaches the machine through
  `am_chipset_joy_pins`, and the right and middle buttons through
  `am_chipset_pot_pins` — neither touches the guarded seam. Only the
  **left** button needs PA6. ADR-0034 A1 is implementable alone minus one
  button: *unshippable*, not *unimplementable*. The pairing argument does
  not need the overstatement, and this project treats loose factual claims
  in ADR text as defects. (C-11.)
- **R0472 is still unregistered (C-12).** Verified: `R0472` occurs in
  `PLATFORM_INPUT_MILESTONE_STATE.md` exactly once, inside the prose of the
  Gate 2 FAIL row, and nowhere as a release. The §28.3 split is asserted in
  three artefacts and registered in none. *(The first half of the prior
  review's C-9 is discharged: `R0471_Mouse_Delivery_Path.md` now exists and
  is a good release document — it states the objective, the outcome, the
  affected subsystems, the exclusions and the honest limits, and it
  explicitly declines to claim the repairs are adequate.)*
- Record, rather than change: R0471 ships `AM_PKT_SW_STATE` with no producer
  until R0472, so its acceptance must cover SW_STATE's decode path and the
  type bound even though nothing emits it.

---

## 10. Blocking findings

### B-a — The eighth finding is false against the artefact it cites, and the obligation it derives would damage a working guard

`ADR-0034:786-795` states:

> **`tests/check_input_integration.sh`** — **found by this session, by no
> reviewer.** Its clause (2) pins `ks_field`'s body to exactly three
> statements in order, and clause (3) pins that exactly one call site passes
> `ks_field` while exactly three pass `gov_field_paced`. **Any mouse poll or
> tick added to `ks_field` fails a guard R0470 froze eleven hours earlier.**
> The guard is amended in the same release, never relaxed.

**Clause (2) does not do that.** It reads three line numbers for three
*named* calls and asserts `GOV < POLL < TICK`
(`tests/check_input_integration.sh:88-99`). It counts no statements and
forbids no fourth. Clause (3) counts *call sites of* `ks_field` and
`gov_field_paced` (`:101-126`) and is untouched by anything inside the body.

**Tested, not argued.** Three experiments against a copy of the tree:

| experiment | result |
|---|---|
| baseline, `main` unmodified | `rc=0`, all ten clauses PASS |
| **A:** `ptr_input_poll();` + `am_ptr_model_tick(&g_ptr_model, AM_KS_FIELD_US);` appended to `ks_field` | **`rc=0`, all ten PASS** |
| **B:** the mouse poll inserted between the governor and the keyboard poll | **`rc=0`** |
| **C:** `am_ptr_model_init(&g_ptr_model);` placed between `am_kbd_model_init` and `am_kbd_bind` in `ks_on_start` | **`rc=1` — clause (1) FAILS** |

So the operative claim is wrong in both directions: adding a mouse poll and
tick to `ks_field` **passes**, and the clause that actually bites is
**clause (1)**, in `ks_on_start`, against a *placement* the release can
simply avoid.

Two consequences, and both matter.

1. Under this project's own standing ruling — a citation to an artefact
   that does not carry the claim is blocking, §6.4 — an amendment that
   states a live guard says something it does not, and builds an obligation
   on it, is not ratifiable as written. That the artefact is one of this
   repository's own scripts rather than a manual node makes it worse, not
   better: it was executable and was not executed.
2. The derived obligation is **harmful**. "The guard is amended in the same
   release, never relaxed" would edit a guard that is passing and needs no
   edit — a gratuitous change to a frozen R0470 artefact, against §6.5, and
   the precise way a guard *does* get quietly relaxed.

**What must change.** Delete the claim. Replace it with what is true and
what this review verified: `check_input_integration.sh` clauses (2) and (3)
are unaffected by adding a pointing poll and tick to `ks_field`; **clause
(1) constrains `ks_on_start`**, where nothing may sit between
`am_kbd_model_init` and `am_kbd_bind`, so the pointing model's own init goes
after `kbd_input_init`; and **no amendment to that guard is required**. The
instinct was right and no reviewer found it — the diagnosis was not checked
against the script.

### B-b — Overloading `AM_PKT_STATUS`'s ARG is the one change in A1 that is not backward-safe, and a free alternative exists

A1.2(8) adds ARG values **`0x02` pointing detached, `0x03` pointing
attached** to the existing `STATUS` type. The four new **TYPEs** are safe
against an un-upgraded Pi: `am_pkt_valid` admits only
`f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_STATUS` (`am_packet.h:51`), so
`0x05..0x08` are rejected, counted as `bad_frame`, and resynced.

`STATUS 0x02` is different: it is a **well-formed v1 frame whose meaning
changed**, and the decoder's branch is

```c
case AM_PKT_STATUS:
    if (arg == AM_PKT_STATUS_DETACHED) { release_all(b); b->present = false; ... }
    else { memset(b->held, 0, sizeof(b->held)); b->present = true; ... }
```

(`src/hal/am_input_bridge.c:89-103`). An un-upgraded Pi receiving "pointing
detached" therefore executes **keyboard attached** — clears the held set,
marks the keyboard present and emits `AM_KBD_EV_STATUS` attached — silently,
with no counter incremented and no version signal. The version nibble exists
to prevent exactly this, and A1.4(B) explicitly keeps v2 in reserve rather
than spending it.

**What must change.** Spend one more TYPE instead: a fifth new type (e.g.
`AM_PKT_PTR_STATUS = 0x09`) with its own ARG space, raising
`am_pkt_valid`'s bound to it. Cost: one enum value. Benefit: every
mixed-version combination degrades to `bad_frame` rather than to a wrong
action. If the overload is kept instead, the amendment must state the
mixed-version behaviour explicitly and say why a silent misread is
acceptable.

**Related and also missing: mixed-version behaviour is unanalysed
generally.** Even the "safe" path is not benign — an old decoder counts
`bad_frame`, calls `resync()`, and the resulting SEQ discontinuity triggers
`release_all()` on the next good packet. So plugging a mouse into a
non-upgraded Pi does not merely ignore the mouse: **it makes the keyboard
unusable.** A contract shipped separately by two codebases owes this
analysis in the amendment that changes it.

### B-c — The CPI conversion has no residual rule, so slow motion is lost outright and all motion drifts

A1.2(3) is the whole of the conversion specification: *"The RP2040 converts
from its device's CPI to Amiga counts before packetising."*

That is a fractional scale — a 1000 CPI mouse is ×0.2, a 1600 CPI mouse is
×0.125 — applied to small per-report integers. With per-report truncation
and no carried remainder:

- a 1000 CPI mouse reporting +4 device counts yields +0 Amiga counts,
  **every report**, so a mouse moved slowly and steadily produces **no
  pointer motion at all**;
- faster motion loses up to one count per axis per report — up to 125
  counts/s at the assumed rate, a systematic ~0.6 in/s of under-travel that
  never averages out because the error has a fixed sign.

Both are guest-observable divergences with no documented reason: §7.3
priority 1 (Historical Fidelity) and §7.2 (No Magic).

**What must change.** State the conversion properly: a per-axis residual
accumulator carried across reports, the rounding rule, and when the residual
is cleared (detach, and on a SEQ gap, so a stale fraction cannot survive a
recovery). This is a wire-adjacent behavioural property of the RP2040 half
and belongs in the amendment beside the unit it completes, not in Gate 1.

### B-d — The int8 payload has no saturation rule, and the report rate that makes it safe is never made normative

`PTR_DX`/`PTR_DY` are `int8` two's complement, range −128…+127. At the
documented maximum (7,600 counts/s/axis) a sample carries:

| report rate | counts/axis/sample | fits int8? |
|---|---|---|
| 125 Hz (A1's assumed rate) | 60.8 | yes |
| 60 Hz | 126.7 | barely |
| 50 Hz, or any firmware coalescing | 152 | **no — silently wraps, reversing direction** |

The 125 Hz figure appears **only** inside the link-budget paragraph, as an
input to an arithmetic example. Nothing makes it a constraint on the
firmware, and A1.2(3) explicitly contemplates devices whose properties are
not known in advance.

**What must change.** Either state a minimum report rate as a normative
property of the RP2040 half, or — better, and the project's own idiom for a
bound that can be exceeded — specify clamp-and-count: saturate at ±127 and
increment a counted, reported degradation, the way the bridge already counts
`bad_sync`/`bad_frame`/`seq_gaps`. Silent wrap on an input axis is the one
outcome that must not be reachable.

### B-e — The gap rule ties the keyboard's reliability to mouse traffic, and the amendment claims the keyboard half is unchanged

A1.2(7)'s rule is correct and is the only implementable one. Its
**consequence** is not examined: one SEQ counter over one link, plus
release-all on any gap, means **any lost or corrupted mouse packet releases
every held key.**

Before A1 the link carried a few tens of packets per second and was idle
between keystrokes; after A1 it carries ~375 packets/s at 16.3 % duty
(A1's own figure). Every corruption event now has ~10× more chance of
landing between a key's MAKE and its BREAK, and each one is a guest-visible
phantom release — the precise hazard release-all exists to prevent, arriving
by a new route.

This is not hypothetical on this project's own evidence: A1.4(C) itself
cites that *"R0470's second sitting proved the receive pin already
contended, the Pi hearing its own console"* — and then uses that fact only
to reject a second link, never connecting it to the link it is loading
tenfold. §16.3: an implicit communication path between two components that
are meant to be isolated.

**What must change.** The amendment need not redesign anything — but it must
stop asserting that the keyboard half is untouched, and must record the
exposure with an owner and a trigger (the shape §16.3 and this project's
residual discipline require). If a cheap mitigation is wanted, a per-family
SEQ inside the existing frame is the obvious one and costs no frame bytes;
A1 should say whether it was considered and rejected.

### B-f — The model→seam write cadence is unspecified, and three separate hazards are closed or left open by that one unstated choice

A1 never says whether the pointing model writes `am_chipset_pot_pins`,
`am_chipset_joy_pins` and the port-A entry **every tick** or **only on
change**. That single omission decides:

1. **Machine RESET** (§3(a)): `pot_pin → 0x0F`, `joy_pins → 0xFF`,
   `port_a_input → 0xFF`. Under "on change", every held button is released
   for ever with no event able to restore it. Under "every sample", it heals
   within one sample. Kickstart executes `RESET` on the ordinary boot path,
   so this is reached on every run, not in a corner.
2. **The §15.6 mirror** (§3(b)): under "every sample" the model's shadow is
   re-asserted continuously and cannot drift observably; under "on change"
   it is exactly D9.4's rejected construct.
3. **Gap recovery** (§4): the bound on how long a button can be wrong is one
   sample only if the model actually re-presents on each sample.

**What must change.** State the cadence normatively — "the model presents
the full pin state of both ports on every sample it receives, not only on
change" closes all three at once and costs nothing (≈375 whole-register
writes/s) — and state the RESET interaction explicitly, since ADR-0055 D3
went to considerable trouble to make the *neighbouring bits* of the same
field immune to it and `test_disk_sense.c` case 9 pins that property.

---

## 11. Conditions (non-blocking; all must be applied before ratification)

- **C-1 — Name the second caller** in ADR-0055 A1's table, or state that the
  name is fixed by the Gate 3 addendum and written back into D5 at
  ratification. D5's idiom is a counted set of *named* functions and the
  script attributes by name. (§8.)
- **C-2 — Say how the port is selected**, and reconcile A1.2(5)'s "per-port
  device descriptor" with A1.2(9)'s "one constant". State that the wire
  carries no device index and that TYPE selects the port. (§3(d).)
- **C-3 — Record the light pen and paddles** as the future second claimants
  of `pot_pin` that ADR-0033 D9 already names. (§3(e).)
- **C-4 — State the worst-case time a button can be wrong** after a gap (one
  sample period; give the number). (§4.)
- **C-5 — The five under-specified encodings the prior review listed are
  still absent.** (i) Reserved bits: `PTR_BTN` 3-7 and `SW_STATE` 6-7 have
  no stated value and no validator behaviour. (ii) `am_pkt_valid` bounds
  TYPE only, so ARG is unvalidated on the new types. (iii) The existing
  decoder masks ARG with `0x7F` for MAKE/BREAK (`am_input_bridge.c:78,82`,
  pinned by `test_input_bridge.c:120-135`) — the new types must **not** be
  masked, and silence will be read as "follow the precedent". (iv) Polarity:
  the wire says "1 = pressed/closed" while `pot_pin` is "0 = pulling low /
  pressed" (`am_chipset.h:2300`) and `joy_pins` "an open switch reads 1"
  (node0183); the inversion is the model's, and stating it is what stops it
  being rediscovered as a defect. (v) The SW_STATE/PTR_BTN **bit → seam**
  routing table: bit 0 (left/fire 1) goes to CIA-A PA6/PA7, bits for
  right/middle and button 2 go to `pot_pin`, and the four direction bits to
  `joy_pins` — the exact mapping whose mis-statement this release's own
  Gate 0 record nearly shipped.
- **C-6 — Decide CC-35 for the joystick diagonal**, and correct the sentence
  "No transition is lost, because the expansion is internal", which is false
  for `SW_STATE`. Either present the two single-pin intermediate states
  (more faithful; it would retire an exposure) or accept CC-35 and say so.
  (§6.)
- **C-7 — Re-specify what Gate 4 measures**: the field hook's sustained
  cadence under load and the input-to-guest latency, not a "delivered
  presentation rate" that is a function of the tester's hand. (§6.)
- **C-8 — State which video standard the 7,600 bound is derived at** —
  node010A's `.017 sec` is NTSC; the shipping machine is PAL, where the same
  derivation gives 6,410. The figure is conservative, not wrong. (§6.)
- **C-9 — Repair A1.4(E)'s budget input**: it uses the per-axis 7,600 as a
  total; the diagonal case is ~15,200/s → 76,000 B/s → 6.6×. Conclusion
  unchanged. (§7.)
- **C-10 — Declare the PA6/PA7 staleness convention**: unlike bits 2-5,
  which ADR-0055 D3 makes never-stale-to-the-guest by re-deriving before
  every PRA read, the button bits are a cache refreshed at the model's
  cadence. Owner and trigger, per this project's residual discipline. (§8.)
- **C-11 — Two over-statements to soften**: "editing D2/D4/D8 would be the
  violation" (§11.1 is an authority order, not a drafting prohibition), and
  "neither is implementable alone" (true of ADR-0055 A1; ADR-0034 A1 is
  implementable minus the left button). (§2/§9.)
- **C-12 — Register R0472** in `PLATFORM_INPUT_MILESTONE_STATE.md` before
  the §28.3 split is claimed in a third artefact. Also still open from
  attempt 1 and unmentioned in revision 2: **C-6** (the bridge's pointing
  sink is unnamed — `am_input_bridge.h:33-34` types both sinks on
  `am_kbd_event_t` and the struct's `held[16]`/`present` are keyboard-scoped,
  and A1.2(7)'s gap rule cannot be written until the pointing state has a
  home), **C-8** (the `CFG_TUH_HID 4` reading — `am_hid_mount.h:29-31` says
  "four interfaces per device" while `main.c` records that one keyboard
  "routinely presents three"), and **§16.4 ordering between the two
  families** over one link.

---

## 12. Architectural boundaries touched

| Boundary | Touched? | How |
|---|---|---|
| **§14.2 Layer Responsibility** | Yes, correctly | The HAL produces ordered events; the model mutates the machine. The sibling-model decision is right and is itself the product of a withdrawn Gate 0 claim. |
| **§14.3 No Leakage** | Yes — repaired in principle, reopened in practice | The Amiga-counts unit puts the device's CPI on the RP2040, which is correct. B-c and B-d leave the host device's resolution and report rate still determining the emulated pointer's speed and its failure modes. |
| **§14.4 HAL Boundaries** | Yes | "Input acquisition" is a named HAL responsibility; the new family sits behind the same interface shape. No new HAL surface — but the pointing sink is still unnamed (C-12). |
| **§15.6 State Ownership** | **At risk** | §3(b): a model-side `pot_pin` shadow is the construct ADR-0034 D9.4 rejected in this same ADR. Resolvable by B-f's cadence statement plus an explicit argument. |
| **§16.2 Component Isolation** | Improved | One model replaces two mutually-clobbering instances. Correct. |
| **§16.3 No Hidden Coupling** | Partly repaired, newly widened | Repaired: five spellings, one named normative (`am_packet.h`), frozen copies left byte-identical — the right §10.1/§36.2 disposition. Widened: B-e's SEQ coupling; B-f's unstated cadence. |
| **§16.4 Event ordering** | Touched, unaddressed | Two families share one SEQ stream and one boundary; A1 says nothing about ordering *between* them. |

## 13. §7.3 priority-order assessment

- **Historical Fidelity** — not yet satisfied. The architecture is capable
  of exactness (the model synthesises every phase, so counts are exact), but
  B-c makes slow motion vanish and all motion drift, B-d lets fast motion
  reverse, and B-f can leave a held button released across a RESET. All
  three are guest-observable with no documented reason.
- **Architectural Correctness** — the shape is right (option A, expansion in
  the model, a sibling model, one model over both ports, two disjoint
  masks). The seams are not fully worked out: B-b, B-e, B-f, C-1, C-2.
- **Maintainability** — helped materially by naming a normative spelling and
  by the honest five-file count; hurt by B-a, which would put a false
  statement about a live guard into a ratified ADR.
- **Reproducibility** — unaffected. The transport carries no timing, the
  model is deterministic and host-testable, the model is outside
  `am_machine_t`, and the acceptance set (round-trip, the type bound, the
  mutation discipline with each mutation verified to have changed the file)
  is the right shape.
- **Performance** — a non-constraint, and correctly computed. ~15,200 seam
  calls/s and 16.3 % of the link.
- **Development Convenience** — correctly subordinated: v2 is declined for
  stated reasons and kept in reserve, and the larger-blast-radius
  alternative (F) is rejected on §6.5 rather than on effort.

## 14. Does this need a new ADR? (§7.5)

**No — and that is a conclusion, not a default.** §7.5 requires a record
carrying problem, alternatives, chosen solution, consequences and future
implications, understandable independently of its author. This change
*extends the scope of an existing Decision* (D8) and *amends one property of
another* (D4) on a surface ADR-0034 already owns end to end; ADR-0034's own
*Future Implications* pre-names this exact route (*"extend the packet type
set and the bridge"*); and ADR-0056's A1/A2/A3 establish the in-release
amendment procedure — blind Gate 2 → ratification → Gate 3 addendum — which
A1 cites accurately (verified at ADR-0056:27 and :750-765). A separate ADR
would split one wire contract across two records, the failure mode ADR-0033
rev 3 was rejected for.

**Two amendments rather than one is also correct**, and this review endorses
the split: ADR-0055 A1 amends a different ratified Decision, owned by a
different release, whose guard encodes it. Folding it into ADR-0034 would
hide a §6.3 change to R0452's baseline inside an amendment about a wire
format.

## 15. Does anything send the release backward?

**To Gate 1, narrowly — not to Gate 0.** The Gate 0 record is sound: its
Family A sweep is complete and honestly downgraded from "discovery" to
"corroboration", its Family B conflict (node010C's prose against its own
Figure E-1) is resolved on five witnesses with the rejected reading
recorded, and its four withdrawn claims are registered rather than quietly
fixed. Nothing in this review needs new research into Amiga hardware.

What must move to Gate 1 rather than proceed: the conversion specification
(B-c), the saturation rule (B-d) and the cadence statement (B-f) are
behavioural requirements of the RP2040 and model halves, and the amendment
is the artefact that must carry the *decisions*; their test plans are Gate
1's. **R0472's registration (C-12) should precede any further use of the
§28.3 split as an argument.**

## 16. What revision 2 gets right, recorded so revision 3 does not lose it

The direction is endorsed a second time and should survive unchanged: option
(A) over (B) and (C); the four new types inside the frozen v1 frame with the
packetizer untouched (verified: 28 lines, forwards `out.type`/`out.arg`
without interpreting them); expansion inside the model; a sibling model
rather than a widened keyboard one; one model over both ports; two disjoint
literal masks rather than a widened one or a route around the guard. Five of
the eight repairs land cleanly, and three of them — the `single_tu_link_stubs`
reasoning, the stale-CMakeLists citation, and the five-spellings count with
frozen copies left byte-identical — were checked here against the files and
found exactly right. The demotion of the F-5 precedent from "the rule" to
"an illustration" is the correct response to attempt 1's C-3, and the
withdrawal of the margin figure rather than its repair is the correct
response to B-7. The Release Document now exists and is good — in particular
it declines to claim its own repairs are adequate, which is the right thing
to have written down.

---

## Gate 2 verdict — recommendation to Francesco

**FAIL.** The design is right and should not be redesigned. The text is not
ratifiable, because as written it would put into a ratified ADR and a frozen
two-codebase contract: a **false statement about a live guard**, together
with an obligation to edit that guard for no reason (B-a); the one packet
change that is **not backward-safe**, where a free alternative exists (B-b);
a unit conversion that **loses slow motion entirely and drifts** (B-c); an
8-bit payload with **no saturation rule** and no normative report rate
(B-d); a recovery rule that **silently degrades the keyboard** in proportion
to mouse traffic while claiming the keyboard half is unchanged (B-e); and an
**unstated write cadence** on which a held button surviving a machine RESET
depends (B-f).

**To re-attempt Gate 2, revision 3 must:** resolve B-a through B-f, apply
C-1 through C-12, and register R0472. Nothing needs to return to Gate 0. The
re-attempt should be blind again, per this project's standing rule for
new-architecture ADRs.

*Reviewer's note on method: every numeric claim was recomputed from the
primary node text rather than from the ADR; every cited file was opened at
the line given; and the two guard claims on which a blocking finding turns
were executed against a mutated copy of the tree, with the baseline run
first so that a pass could not be mistaken for a guard that does not run.*
