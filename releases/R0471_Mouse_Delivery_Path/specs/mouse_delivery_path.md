# R0471 — Gate 1 specification: the pointing device's delivery path

**2026-09-19.** Written against the tree at commit `2053015d` — `am_packet.h`,
`am_input_bridge.{c,h}`, `am_kbd_model.h`, `am_chipset.{c,h}`, `am_cia.h`,
`src/hal/rpi4/{main.c,kbd_input.c,kbd_input.h}`, `tests/machine/test_ports.c`
and the two structural guards — **read, not recalled**. Every line number below
was produced by reading the file it names.

**Authority.** ADR-0034 Amendment A1 revision 8 and ADR-0055 Amendment A1
revision 2, **both RATIFIED 2026-09-19**. Where this specification and the
amendments differ, the amendments win (§11.1); where the amendments are silent,
this specification decides and says so.

**Baseline, counted on this tree rather than quoted from a previous run:**
`cmake --build build --target verify` → **rc=0, 29 386 `[PASS]`, 0 `[FAIL]`**.
*(The `verify` target prints no tree-wide total of its own; the figure is the
count of `[PASS]` lines in its output, which is how every previous release in
this milestone obtained it.)*

---

## 1. What this release adds, and the one thing it must not become

**A device model, not a driver.** ADR-0034 **D2** fixes the invariant *"No
physical input driver directly changes CIA state"*, and the shipped keyboard
path honours it literally: a sweep of `src/hal/` finds no call to any
`am_cia_*` or `am_chipset_*` seam, the **model** holds the chipset pointer, and
the driver only posts events. This release adds the pointing/switch sibling of
`am_kbd_model` and changes nothing about that shape.

**Four files are created, four are edited, and nothing else moves.**

| file | action | why |
|---|---|---|
| `include/aminds/am_pointing_model.h` | **new** | the model's interface, in `am_kbd_model.h`'s shape |
| `src/machine/am_pointing_model.c` | **new** | the model; added to `aminds_machine` beside `am_kbd_model.c` (`CMakeLists.txt:45`) |
| `tests/machine/test_pointing_model.c` | **new** | the host oracle — see §8, this is the part R0470 could not have |
| `tests/check_pointing_integration.sh` | **new** | the cross-only wiring, which no host test can reach |
| `include/aminds/am_packet.h` | edited | three edits, A1.2(3) |
| `src/hal/am_input_bridge.{c,h}` | edited | the third sink, A1.2(7) |
| `src/hal/rpi4/{kbd_input.c,kbd_input.h,main.c}` | edited | the driver's second model and the field hook |
| `src/machine/am_chipset.{c,h}`, `tests/check_disk_sense_structure.sh` | edited | `am_chipset_fire_pins` and its guard clause, ADR-0055 A1 |

**`am_chipset_fire_pins` does not exist.** Verified by grep over `src/` and
`include/`: zero occurrences. ADR-0055 A1 specifies it; this release creates it.

---

## 2. The packet header — three edits, and they are the frozen contract's

`include/aminds/am_packet.h` today declares four types (`:22-23`) and bounds
`am_pkt_valid` at `AM_PKT_STATUS` (`:51`). Per A1.2(3):

```c
enum { AM_PKT_MAKE = 0x01, AM_PKT_BREAK = 0x02,
       AM_PKT_RESET = 0x03, AM_PKT_STATUS = 0x04,
       AM_PKT_PTR_DX = 0x05, AM_PKT_PTR_DY = 0x06,
       AM_PKT_PTR_BTN = 0x07, AM_PKT_SW_STATE = 0x08,
       AM_PKT_DEV_STATUS = 0x09 };
```

the bound becomes `f[2] >= AM_PKT_MAKE && f[2] <= AM_PKT_DEV_STATUS`, and two
ARG constants join the two that already exist at `:31-32`:

```c
#define AM_PKT_DEV_ATTACHED 0x01u   /* DEV_STATUS bit0 */
#define AM_PKT_DEV_SWITCH   0x02u   /* DEV_STATUS bit1: 0 pointing, 1 switch */
```

**No other line of the header changes.** `am_pkt_encode` and the framing are
type-agnostic; `am_packetizer.c` (28 lines, TYPE-agnostic) needs no edit.

**The contract document is amended in three places, not one**
(`docs/adr/packet_contract_rp2040_pi.md`): **§2**'s TYPE row (`:36`), which
still lists the set as `0x01..0x04`; **§3**'s semantics list (`:44-50`), which
maps every type to an `am_kbd_*` call; and **§6**'s reference codec. The three
frozen release `specs/` copies (R0419, R0422, R0424) are **listed as historical
and left byte-identical** — §10.1 and §36.2 forbid rewriting a frozen release,
and "align five copies" was rejected at the second Gate 2 for exactly that.

---

## 3. The bridge — a third sink, not a second bridge

`am_input_bridge_t` is keyboard-typed in every field and that stays true: its
`held[16]`, `present` and two `am_kbd_event_t` sinks are untouched. A1.2(7)
fixes that pointing traffic leaves through a **third sink** on the same bridge,
so there is one SEQ stream, one framing path and one resync.

```c
typedef enum {
    AM_PTR_EV_DX,      /* arg: int8 Amiga counts, two's complement */
    AM_PTR_EV_DY,
    AM_PTR_EV_BTN,     /* arg: bit0 left, bit1 right, bit2 middle; 1 = pressed */
    AM_PTR_EV_SW,      /* arg: bit0 fwd, 1 back, 2 left, 3 right, 4 btn1, 5 btn2 */
    AM_PTR_EV_DEV_STATUS  /* arg: bit0 attached, bit1 0=pointing 1=switch */
} am_pointing_ev_kind_t;

typedef struct { am_pointing_ev_kind_t kind; uint8_t arg; } am_pointing_event_t;

typedef void (*am_input_on_pointing_fn)(void *ctx, am_pointing_event_t ev);
```

The type lives in `am_pointing_model.h`, which `am_input_bridge.h` includes
beside `am_kbd_model.h` — the include it already makes, in the same shape. Both
host suites that compile the bridge (`test_input_bridge`, `test_rp2040_firmware`,
`CMakeLists.txt:2282-2285`, `:2298-2305`) put `include/` on the path, so the new
header is reachable from both without a build change.

`am_input_bridge_init` gains the sink as a fourth parameter. **Its callers were
counted, not estimated** — `grep` over `src/`, `tests/` and `firmware/`, with the
stale agent worktree under `.claude/worktrees/` excluded as not part of the
tree: **two cross call sites**, `kbd_input.c:57` and **`main.c:3013`, the R0422
smoke stage**, and **nine host call sites** across `test_input_bridge.c` (eight)
and `test_rp2040_firmware.c` (one). All eleven are edited here.

*(An earlier draft of this paragraph said "two host callers and one cross
caller". That was written from memory of the shape rather than from a count,
and it was wrong in both halves. The consequence is real and not cosmetic: the
R0422 smoke stage is a caller, so it too must pass a third-sink argument —
**`NULL`**, since that stage has no pointing model and must keep behaving
exactly as it does today.)*

The signature change is not a public surface in §6.3's sense (no ADR names it),
and the alternative — a separate `am_input_bridge_bind_pointing` — was rejected
under §7.2 because it would let an image exist with the sink silently unbound,
which is the R0470 failure mode (`kbd_input_init` was dead code in every shipped
image).

**`process()` gains five cases**, and two rules that come from findings already
paid for:

- **The five new cases do not touch `held[]`, `present`, or `release_all()`.**
  The keyboard's recovery state is the keyboard's.
- **On a SEQ gap the bridge clears both families** (A1.2(12)): `release_all()`
  for the keyboard as today, **plus** a `AM_PTR_EV_BTN` with arg `0` and a
  `AM_PTR_EV_SW` with arg `0` emitted to the pointing sink. No motion is ever
  synthesised. A button can be wrong for at most **one field plus one report
  interval ≈ 28 ms**.
- **`resync()` must reach `process()`'s SEQ bookkeeping.** Attempt 3's B-5:
  today a rejected frame leaves `last_seq` **stale**, so the next valid packet
  raises a false gap and a spurious `release_all()`. This release does **not**
  repair that — it is a defect of R0422's shipped bridge, not of this path, and
  repairing it here would be a §6.5 violation inside a feature release. It is
  registered as **R-PT4** with its own trigger.

---

## 4. The model — it holds no phase, and that is the whole design

`am_pointing_model_t` lives outside `am_machine_t`, as `g_kbd_model` does
(`main.c:1073`). One instance owns **all four pot pins and both ports**, because
`am_chipset_pot_pins` writes the whole four-bit register in one store
(`am_chipset.c:3627-3637`) and two per-port instances would clobber each other
on every call.

```c
void am_pointing_model_init (am_pointing_model_t *m);
void am_pointing_bind       (am_pointing_model_t *m, struct am_chipset *chipset,
                             uint8_t ptr_port, uint8_t sw_port);
bool am_pointing_post       (am_pointing_model_t *m, am_pointing_event_t ev);
void am_pointing_model_field(am_pointing_model_t *m);
```

`init` then `bind` is normative for the same reason it is for the keyboard:
init zeroes the binding by design. `bind` takes the two ports because A1.2(17)
makes them a **declared convention**, and the ratification declared them:
**`AM_PTR_PORT 0`** (mouse, left, J12, `JOY0DAT`) and **`AM_SW_PORT 1`**
(joystick, right, J11).

### 4.1 The phase is read from its owner, never mirrored

A1.2(10) withdraws the phase walk and applies D9.4's *ask the owner*. The
owner's read is `am_chipset_custom_read`, and the layout is settled on the code
(`am_chipset.c:1184-1195`): **Y in the high byte, X in the low**, and *"the low
two bits of each are the live pin phase"*. So for port `p`:

```
reg     = (p == 0u) ? AM_CHIPSET_CUSTOM_JOY0DAT : AM_CHIPSET_CUSTOM_JOY1DAT
word    = am_chipset_custom_read(chipset, reg, &word)
phase_x = word        & 0x03
phase_y = (word >> 8) & 0x03
```

**The select is chosen by a ternary, never by `JOY0DAT + p`.** The two
enumerators happen to be adjacent (124 and 125, `am_chipset.h:514-515`), so the
arithmetic would work today and would be **magic** under §7.2 — a correctness
that depends on an enum's ordering, silently. `am_chipset.c:1191` picks the port
with a ternary for the same reason, and this follows it.

**The inverse decode, derived from the model's own forward decode** rather than
restated from the manual. `joy_phase` (`am_chipset.c:1061-1068`) computes
`D1 = NOT quad`, `D0 = direct XOR quad`; inverting gives, for a wanted phase
`p`:

```
quad   = ((p >> 1) & 1) ? 0 : 1
direct = (p & 1) ^ quad
```

which is exactly `decode_expected`'s inverse in `test_ports.c:430-433`, and is
the pair of levels handed to `am_chipset_joy_pins`.

**The model therefore needs no reset notification, no trigger and no stored
previous phase.** After any machine reset the next field tick reads whatever
phase it finds and steps from there.

### 4.2 Presenting a field

`am_pointing_model_field` runs once per field and does four things, in order:

1. **Expand motion.** For the pointing port, step the pins one phase at a time
   in the direction of each axis's pending count, calling
   `am_chipset_joy_pins(chipset, ptr_port, x, xq, y, yq)` once per step —
   **both axes advance in one call**, so a diagonal costs one call, not two
   (`am_chipset.c:3639-3700`). Steps are capped at **128 per axis per field**,
   which is the PAL design point derived in A1.3 (128/200/0.019967 = 32.05 in/s
   = 6 411 transitions/s per axis) and also the largest number the guest's own
   8-bit counter can present unambiguously between two reads.
2. **Carry the remainder, bounded.** Counts above the cap stay pending, and the
   pending magnitude is itself clamped to **one further field's worth (128 per
   axis)**. Beyond that, counts are **discarded, not queued**: a carry larger
   than one field represents motion the guest could never interpret (node010A),
   and an unbounded carry is windup — the defect attempt 5 found on the
   firmware side, in its model-side form. **Registered as R-PT1.**
3. **Present the switch port**, whose state is absolute: the four direction
   pins are driven from the last `AM_PTR_EV_SW` received, through the same
   inverse decode. CC-35 governs a diagonal, and the amendment accepts it.
4. **Re-present every pin of both ports**, changed or not — four writes per
   field (**≈200/s** at 50.08 fields/s). For an unpopulated port that posture is
   the reset posture: `pot_pin` bits **1**, `joy_pins` nibble `0xF`, PA bit **1**,
   all reading *open / not pressed* (A1.2(11)).

**The expansion is atomic within the field hook**: `ks_field` runs between
fields, so no guest instruction interleaves with it, which is what makes the
intermediate phases unobservable rather than merely unlikely to be seen.

### 4.3 The buttons, on three surfaces with three polarities

| wire bit | pin | seam | polarity |
|---|---|---|---|
| `PTR_BTN` bit0 / `SW_STATE` bit4 | 6 | `am_chipset_fire_pins` → CIA-A PA6 (port 0) / PA7 (port 1) | **active low** (node0183: *"A 0 here indicates the switch is closed"*) |
| `PTR_BTN` bit1 / `SW_STATE` bit5 | 9 | `pot_pin` index 1 / 3 (POT Y) | active low |
| `PTR_BTN` bit2 | 5 | `pot_pin` index 0 / 2 (POT X) | active low |

Indices follow ADR-0033 D1's `i = port*2 + axis`, axis 1 = Y. `pot_pin`'s
documented sense is already *"0 = pulling low / pressed"* (`am_chipset.h:2300`),
so a pressed button is a cleared bit with no inversion anywhere.

### 4.4 D9's coherence obligation — ENFORCED, as ratified

The model calls `am_chipset_pot_target` for each of the four channels:
`AM_CHIPSET_POT_OPEN` when that button is released, and **crossing count `0`**
when it is pressed. Cost: exactly 4 calls per field ≈ 200/s, which is the bound
A1.2(18) states (≤ 4/field), and nowhere near any limit (ADR-0033 D6: no bus
cycle, no slot).

**Presented unconditionally, not only on a change — a Gate 3 decision, recorded
here rather than left in the code.** The amendment words the obligation as *"on
each pot-pin change"* and bounds it at ≤ 4 per field; presenting all four every
field costs exactly that bound and buys two things the change-triggered form
cannot. It is **self-healing after a machine reset**, which restores `pot_open`
to `0x0F` while a cached *"still pressed"* would silently drift — the precise
failure D9.4 exists for; and it requires **no mirror of chipset state inside the
model**, which is the discipline the whole model is built on. A model that holds
no phase should not hold a button cache either.

**Count `0` is a convention and is rowed as one** (C-PT1 below): what crossing
count a closed switch presents is stated nowhere in the corpus. It is coherent
with the rest of the model — `pot_open` clear plus target `0` reads as *crosses
immediately*, which is what a pin held low by a switch does.

---

## 5. `am_chipset_fire_pins` — a second named caller at a fenced seam

ADR-0055 D5 fences `am_cia_port_a_input_bits` to one caller with the **literal**
`0x3Cu`; the guard is strict enough that `(uint8_t)0x3Cu` fails it
(`check_disk_sense_structure.sh`, clause 2). D5's own stated reason for the
fence is *"a future fire-button driver would write PA6/PA7"* — this release is
that driver, so the fence is **amended deliberately, not routed around**.

```c
am_status_t am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value)
{
    if (chipset == NULL)       return AM_ERROR_INVALID_ARGUMENT;
    if (!chipset->initialized) return AM_ERROR_NOT_INITIALIZED;
    value = (uint8_t)(value & 0xC0u);
    return am_cia_port_a_input_bits(&chipset->cia_a, 0xC0u, value);
}
```

The mask is a **literal at the call**, not an argument: the guard fails closed
on a forwarded mask, and attempt 4's B-1 was precisely the two amendments
spelling this function two incompatible ways. The guard's clause (2) is amended
to admit **exactly two named callers, each pinned to its own literal mask** —
`am_chipset_disk_sense` with `0x3Cu`, `am_chipset_fire_pins` with `0xC0u` —
**paired**, so that `am_chipset_disk_sense(…, 0xC0u, …)` still fails. Attempt
3's B-2 found the unpaired wording admitted exactly that.

---

## 6. The driver and the field hook

`kbd_input.c` owns the single bridge (`:33`). It gains the pointing model's
install and the third sink:

```c
void kbd_input_bind_pointing(am_pointing_model_t *model);   /* kbd_input.h */
```

**The file keeps its keyboard name.** Renaming it is a §6.5 refactor inside a
feature release, and the amendment already rows the same shape for
`am_kbd_out_t`. **Registered as R-PT2.**

`ks_on_start` (`main.c:1397`) gains two lines **after** `kbd_input_init`, which
leaves the guarded triple `init → bind → kbd_input_init` adjacent and intact
(`check_input_integration.sh` clause 1 requires the first two be adjacent):

```c
am_pointing_model_init(&g_pointing_model);
am_pointing_bind(&g_pointing_model, &g_machine.chipset, AM_PTR_PORT, AM_SW_PORT);
kbd_input_bind_pointing(&g_pointing_model);
```

`ks_field` (`main.c:1583`) gains one line, **last**, after the governor, the
poll and the keyboard tick:

```c
static void ks_field(void *ctx)
{
    gov_field_paced(ctx);                              /* unchanged, first, in full */
    kbd_input_poll();
    am_kbd_model_tick(&g_kbd_model, AM_KS_FIELD_US);
    am_pointing_model_field(&g_pointing_model);        /* new, last */
}
```

`check_input_integration.sh` clause 2 pins `ks_field`'s body by reading three
line numbers for three named calls and asserting their **order**; an appended
fourth call passes it unchanged. **Verified by reading the clause's code**
(`:89-101`), not the comment that describes it — a distinction that matters
here, because this exact claim has already been asserted, withdrawn and
re-asserted once on this release. Clause 3 counts `gov_field_paced` call sites
by subtraction and is untouched, since this release adds no run call. **No
existing guard is relaxed.**

---

## 7. What the ratification declared, restated here because it is a convention

**The mouse is on port 0, the joystick on port 1.** The ground is the corpus's
own 1-based naming (node0180 calls `JOY0DAT`/`JOY1DAT` *"ports 1 and 2"*), which
makes the mouse's customary "port 1" our port 0. **This is a naming
correspondence, not a sourced statement about where a mouse belongs** — the AHRM
does not make one and no RKRM is in the local corpus. Owner: Francesco; trigger:
a ROM Kernel source, or his instruction. It costs one constant, not a design.

**ADR-0033 D3's seam contract, restated verbatim as the fired trigger
requires** (`am_chipset.h:3716-3718`):

> *"THE CONTRACT THAT CREATES, stated here because a host-input bridge will read
> this and not the ADR: the caller must present each DISTINCT pin state once, or
> transitions are lost."*

§4.2's one-call-per-phase-step expansion is that contract's discharge, and
Gate 4 measures against it (§8, **B9**).

---

## 8. Acceptance criteria — and most of them run on the host

**This is the structural difference from R0470.** `am_pointing_model.c` lives in
`src/machine/` and links into `aminds_machine`, so a host oracle can execute the
model end to end — the counters, the buttons, the coherence calls, the reset
behaviour, the caps. Only the **wiring** (`main.c`, `kbd_input.c`) is cross-only
(`src/hal/rpi4/CMakeLists.txt:344-372`), and only the wiring needs a structural
guard. R0469 and R0470 both paid for the opposite arrangement.

| # | criterion | instrument |
|---|---|---|
| **B1** | the header carries five new enumerators, the raised bound and the two ARG constants; §2, §3 and §6 of the contract document amended; the three frozen copies byte-identical | `test_input_bridge` + a diff check in the new guard |
| **B2** | round-trip over all five new types, ARG `0x80` and `0x7F` **unmasked**, reserved bits ignored on receipt | `test_input_bridge` |
| **B3** | `TYPE = 0x0A` rejected and counted in `bad_frame` | `test_input_bridge` |
| **B4** | a SEQ gap clears **both** families; no motion synthesised; the keyboard's `release_all` unchanged | `test_input_bridge` |
| **B5** | `DEV_STATUS` detach releases the held buttons **per device class** (ARG `0x00` and `0x02` tested separately); a **lost attach costs no input** | `test_pointing_model` |
| **B6** | motion: N counts in produce exactly N phase steps out, both directions, both axes, diagonal in one call per step; the cap at 128/axis/field; the carry bounded and the excess discarded | `test_pointing_model` |
| **B7** | **the model holds no phase**: after `am_chipset_reset` the next field reads the owner's phase and steps from there — a still pointing device produces `d == 0`; a held switch direction may inject **one** count at `p = 3`, invisible to Table 8-3 | `test_pointing_model` |
| **B8** | D9 coherence: every pot-pin change is accompanied by the `am_chipset_pot_target` call, and POTGOR and POTxDAT never disagree about a held button | `test_pointing_model` |
| **B9** | the empty port reads *open* on all three surfaces on every field | `test_pointing_model` |
| **B10** | `am_chipset_fire_pins` passes the literal `0xC0u`; the amended disk-sense guard **pairs** name and mask, so `am_chipset_disk_sense(…, 0xC0u, …)` still fails | `check_disk_sense_structure.sh` + a mutation |
| **B11** | the wiring: init→bind→`kbd_input_init` still adjacent, the three pointing calls in `ks_on_start` after it, `am_pointing_model_field` **last** in `ks_field`, one call site | `check_pointing_integration.sh` |
| **B12** | **every clause of both guards shown to bite**, each mutation verified to have changed the file first | a mutation run in the Gate 3 evidence |
| **B13** | host `verify` green, and its `[PASS]` count risen by exactly the number of new `[PASS]` lines | `cmake --build build --target verify` |
| **B14** | the cross image builds and prints its own name | the Pi 4 configure + build |

**A criterion CANNOT be written for the end-to-end path, and the reason is
recorded here rather than discovered at the bench.** The RP2040 emits no
pointing packet: `firmware/rp2040/src/main.c:81` rejects every HID instance
that is not a keyboard, and `am_hid_report.c` is a boot-keyboard converter.
**Read for this specification, not recalled.** The transmitter is **R0473**,
registered; until it exists, a mouse plugged into the Pico produces legitimate
silence, and an acceptance criterion naming it would be a criterion that cannot
be met for a reason having nothing to do with this release. What replaces it is
`host/validation_plan.md` §2 — the same five-byte frames, injected from a
PC — which reaches every line R0471 added.

**B12 is the criterion that keeps this honest.** A guard that cannot fail is a
false criterion, not a weak one — R0468 existed to remove one, R0469 struck one
of its own, and R0470's Gate 4 was costed by a diagnostic nobody had made fail.

**Acceptance of the release is Francesco's alone**: a guest tracking a real
mouse, on the board. Everything above stops short of that.

**What Gate 4 measures** (the fired D3 trigger, and R0471's own disclosed
limit): the field hook's sustained cadence under load **on the shipping image**,
not on R0446's, and the input-to-guest latency.

---

## 9. Residuals, each with an owner and a trigger

| id | statement | class | owner / trigger |
|---|---|---|---|
| **C-PT1** | a closed switch presents crossing count **`0`**; the corpus states no value | convention, adopted at ratification | Francesco; trigger: a source or hardware giving the value |
| **R-PT1** | the pending-count carry is bounded at one field's worth per axis; beyond that counts are **discarded** | convention | Platform Input; trigger: a measured complaint that fast motion under-travels |
| **R-PT2** | `kbd_input.c` and `am_kbd_out_t` carry pointing traffic under keyboard names | naming debt | Platform Input; trigger: a third device family, which would make the names actively misleading |
| **R-PT3** | mixed firmware/Pi versions are **undetectable by construction** (marker and version nibble are one byte); detection is `kbd_seq_gaps` rising with `kbd_bad_frame` | disclosed limit | Platform Input; trigger: both counters climbing together on a previously clean link |
| **R-PT4** | `resync()` does not reach `process()`'s SEQ bookkeeping, so a rejected frame leaves `last_seq` stale and the next valid packet raises a false gap — **a defect of R0422's bridge, not repaired here** (§6.5) | inherited defect, registered | Platform Input; trigger: a release touching the bridge's framing, or a capture showing `seq_gaps` rising with `bad_frame` |
| **R-PT5** | the keyboard shares the link with pointing traffic at **≈21.7 %** duty; the per-family SEQ is **deferred**, accepted at ratification | accepted exposure | Francesco; trigger: any phantom key release on hardware, which reopens the per-family SEQ immediately |
| **R-PT6** | the ports are a **declared convention**, not a research result | convention | Francesco; trigger: an RKRM entering the corpus, or his instruction |
| **R-PT7** | a claim of mine, corrected here: the register said *"eight `const` accessors"* read the port state. **There are none for `pot_pin`, `joy_cnt` or `joy_pins`** — the host tests read those fields directly off the transparent struct. What is true, and is what this specification relies on, is narrower: **POTGOR already reads the pins** through `pot_pin_level`, and `am_chipset_custom_read` is the `const` guest read the model takes the phase from | withdrawn claim | this session; trigger: none — recorded so the next reader does not inherit it |

---

## 10. What Gate 3 will need

- the four new files and the four edits, in the order above;
- **the Gate 3 addendum ADR-0056 A1 requires**, carrying the annotations to
  ADR-0034 **D2** (the invariant now has a second model behind it), **D4** (the
  type set is nine, not four) and **D8** (scope opens to pointing and switch
  devices, narrowly: light pen, paddles and proportional joysticks stay out);
- both guards and their mutation runs, each mutation verified to have changed
  the file before its failure is credited;
- `verify` with its count reconciled, and a cross build;
- the validation plan written **against the code**, with no outcome row whose
  signature is also the signature of a working system — R0470's Gate 4 was
  costed by exactly that, and three board sittings were spent on it.
