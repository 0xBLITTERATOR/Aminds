# R0467 — Gate 1 specification: event-sampled pins and a scheduled word boundary

**Gate 1 (Manifest §31.3): specifications exist, requirements are clear,
validation criteria are defined.**

- **Design source.** **ADR-0061, revision 8, RATIFIED 2026-09-16**
  (`docs/adr/0061-drive-and-medium.md`), **as amended by Amendment A1**,
  which this release must draft, blind-review at Gate 2 and carry to
  Francesco. **D4.6 pre-declared exactly this fallback and its price:**
  *"Event-sampled pins … Engaging it amends this ADR, with its own Gate 2."*
  This file specifies what that amendment decides and settles what it
  assigns to Gate 1.
- **A1 IS NOT YET RATIFIED, and that is the one hard stop.** Gate 1 closes on
  this document; **Gate 3 may not open until Francesco ratifies A1.** §11
  states what A1 must say.
- **Authority.** Where this file and ADR-0061 (with A1) disagree, the ADR wins
  (§11.1), and the disagreement is a defect here.
- **Gate 0.** `releases/R0467_Drive_Tick_Cost/docs/research_gate0.md`. It is the
  authority for the rule specified below; this file specifies it rather than
  re-deriving it, and records in §12 the three places where it was found
  incomplete.
- **The perishable reading is taken.**
  `docs/evidence/uart_rtf3_before.txt`: **`busy+output = 104` against
  `≥ 115`** — the criterion D4.6 made the single go/no-go for this very cost,
  never read at R0462's Gate 4, now read and committed before any change.
- **Supersedes, BY REFERENCE ONLY**, the named sections of
  `releases/R0462_Drive_And_Medium/specs/drive_and_medium.md` listed in §10.
  **That file is FROZEN and is not edited** (§11.2): it stands as history, and
  this document is where its superseded sections are read from instead.
- **Line anchors** in this file are at commit `b5bcd539`.
- **Model (rule 14(a)).** Written in the main session on the model its own
  environment reports (Opus 5, `claude-opus-5`); effort not configured,
  recorded as unknown. No milestone model pin is in force
  (`.claude/settings.json` carries a `permissions` block and nothing else).

---

## 1. The change, in one sentence

`enter_one_cck` stops calling the drive on every colour clock. Instead the
drive is called **at two kinds of moment it can name in advance**: at a
**word boundary it has scheduled itself**, and at each **discrete event that
can move a CIA-B port B pin**. Nothing about what the drive *does* changes —
only when it is asked.

**Why this is exact and not an approximation** (Gate 0 §1): five of the six
things `am_drive_tick` does are functions of pin **levels and edges**, and
every edge is caused by a discrete, identifiable event whose set is closed
(§5). Only rotation advances with time, and it advances on a **fixed 112-CCK
grid from a fixed anchor**, so the colour clock of every future boundary is
computable the moment the motor starts.

**What it buys** (Gate 0 §4): the always-paid per-CCK cost falls from ≈165
executed instructions (LTO) to **≈4** — one load and one compare — plus one
boundary call per 112 CCK while the motor turns.

### 1.1 The three units touched

| file | what changes |
|---|---|
| `src/machine/am_drive.c` | `am_drive_tick` (`:675-809`) splits into `am_drive_pins_event` and `am_drive_word_boundary`; `am_drive_dresb` (`:638-664`), `am_drive_init` (`:571-597`) and `am_drive_reset` (`:599-636`) maintain the schedule |
| `src/machine/am_bus.c` | the per-CCK call (`:109-132`) becomes the scheduled compare inside `enter_one_cck` (`:79`); the bus gains `am_bus_drive_pins_event` |
| `src/machine/am_memory.c`, `src/machine/am_machine.c` | the two hook sites (§4) |

`src/machine/am_chipset.c` is **unchanged**: `am_chipset_disk_drive_pins`
(`:3450-3473`) is the same query, called at events instead of every colour
clock.

---

## 2. The state (supersedes R0462 §1.3's field list)

### 2.1 The three field changes

| field | disposition |
|---|---|
| `rot_cck` (`uint8_t`, `am_drive.h:165`) | **renamed and re-meant** → `rot_hold`, `uint8_t`, 0..111: **the colour clocks from the tick at which the motor next turns on to that tick's first word boundary.** 0 means the first boundary falls on the motor-on tick itself |
| `cck` (`uint64_t`, `am_drive.h:218-225`) | **REMOVED.** The drive has no clock of its own: it is no longer ticked once per colour clock, so a field that counted those ticks would be a second, wrong clock. Every entry that needs the time is handed it |
| — | **ADDED:** `next_boundary_cck` (`uint64_t`): the master-clock colour clock at which the next word boundary falls, or **`UINT64_MAX` while the motor is off** |

**`word`'s meaning sharpens** — it is not renamed and its type does not change
— from *"the word position under the head"* to **"the word the next boundary
delivers"**. §7.3 states the one observable consequence and bounds it.

**`trk_len`, `medium`, `cyl`, `side`, `motor`, `chng`, `prev_pins`, `trk[]`,
`trk_cyl`, `trk_side`, `trk_valid`, `trk_dirty`, `wspan_*`, `recording`,
`last_write_cck`, `bad_sectors` are unchanged** in type, meaning and reset
mapping.

### 2.2 The invariants the implementation must hold

These are stated so Gate 3 can assert them and Gate 2 can check them, and
because two of them are what make the arithmetic below safe.

- **I-1 (armed ⟺ spinning).** At every entry and exit of every drive entry:
  `next_boundary_cck == UINT64_MAX` **if and only if** `motor == 0`.
- **I-2 (the phase is in range).** At every event or DRESB taken at colour
  clock `now` with the motor on, `next_boundary_cck − (now + 1)` lies in
  **0..111**, so the `uint8_t` capture in §3.3 cannot truncate. It holds
  because a boundary that fires at `b` advances `next_boundary_cck` to
  `b + 112` inside the same `enter_one_cck`, so at any later `now` the
  schedule is strictly ahead of `now`, and at most 112 ahead.
- **I-3 (`rot_hold` is read only while disarmed).** Arming **leaves
  `rot_hold` unchanged** rather than zeroing it; it is re-derived at every
  disarm. This is a determinism statement, not a tidiness one: two machines
  driven identically must remain byte-identical (D7.1(e)), so the field's
  value while armed must be defined, and "unchanged" defines it.
- **I-4 (every colour clock is visited).** The scheduled compare in §3.1 is an
  **equality**, and equality is safe only because `enter_one_cck` is entered
  exactly once for every colour clock, from its three call sites
  (`am_bus.c:240`, `:578`, `:696`). A `>=` would hide a missed clock instead
  of failing on it, and is forbidden.

---

## 3. Rotation: the scheduled word boundary (supersedes R0462 §4's first bullet)

### 3.1 The call site

`enter_one_cck` (`am_bus.c:79`), **at exactly the point the tick is called
today** (`:127-132`) — immediately after `am_chipset_tick`, only on a
successful tick, inside the `CHIP` bucket's shadow and for the reasons
D4.1 already gives:

```c
if (bus->drive != NULL
        && bus->timing->cck == am_drive_next_boundary_cck(bus->drive)) {
    status = am_drive_word_boundary(bus->drive, bus->chipset, bus->timing->cck);
    if (status != AM_OK) {
        return status;
    }
}
```

- `am_drive_next_boundary_cck` is a **`static inline` accessor in
  `am_drive.h`** (§8). It exists so the hot path stays one load and one
  compare with no call, while `am_bus.c` still reads the drive through a named
  entry rather than reaching into `am_drive_t`.
- The cost when there is no drive is **unchanged** (one NULL test). The cost
  with a drive and the motor off is **one load and one compare**, against
  ≈165 executed instructions today.
- The `AM_ENGINE_PROF` buckets are untouched: the drive call sits outside
  `TIM` and `CHIP` exactly as it does today.

### 3.2 What the boundary does

```c
am_status_t am_drive_word_boundary(am_drive_t *drive,
                                   struct am_chipset *chipset,
                                   uint64_t now);
```

In order:

1. **Guards.** NULL `drive` or `chipset` → `AM_ERROR_INVALID_ARGUMENT`. The
   never-initialised guard (`trk_len` neither PAL's 6,334 nor NTSC's 6,392,
   `am_drive.c:686-695`) → `AM_ERROR_NOT_INITIALIZED`, **kept verbatim and
   for its stated reason**. `now != drive->next_boundary_cck` →
   `AM_ERROR_INVALID_ARGUMENT`: the contract is checkable, so it is checked
   rather than assumed (§7.2).
2. **The work, only with SEL0\* low and a medium present** — today's
   `word_boundary` (`am_drive.c:475-565`) **unchanged in every respect**:
   synthesise if the buffer is invalid or its identity differs (D2.2); ask
   `am_chipset_disk_write_state`; store or deliver, never both; the index at
   `word == 0` (I-DM4). Its one edit is that `last_write_cck` is stamped from
   **`now`** instead of the removed `drive->cck`.
3. **`word = (word + 1) % trk_len`** — after the work, never before: the
   store, the read and the index all refer to the word this boundary
   delivers.
4. **`next_boundary_cck += AM_DRIVE_WORD_CCK`** (112).

**Steps 3 and 4 happen whenever the motor is on — selected or not, loaded or
not.** The disk keeps turning while the drive is deselected: Table 8-5's
*"The drive will 'remember' the state of its motor when it is not
selected"*. **I-DM5 keeps gating only the work**, exactly as the `if` in
`am_drive.c:795` does today.

**Where SEL0\* comes from, and why it is not re-read.** The boundary takes
SEL0\* from **`prev_pins`** (`(prev_pins & AM_DRIVE_PIN_SEL0) == 0`), not from
a fresh `am_chipset_disk_drive_pins` call. That is exact, not a shortcut:
by the closure argument of §5, **no path can move PB0–PB3 without raising an
event**, so between two events `prev_pins` *is* the live level of those four
pins. **The licence is PB0–PB3 only.** PB7 can move without an event (§5, P5
and P6), so PB7 must always be read **live**, at the SEL0\*-falling latch in
§4.2 and nowhere else. The boundary reads no PB7.

### 3.3 Arming and disarming

Let **`t = now + 1`** throughout: the colour clock at which the per-CCK model's
drive would first have seen the event. §7.1 proves that `t` is the right
anchor at both hook sites.

| transition | rule |
|---|---|
| the motor latches **ON** at `now` (SEL0\* falling, PB7 low, motor was off) | `next_boundary_cck = t + rot_hold` |
| the motor latches **OFF** at `now` (SEL0\* falling, PB7 high, motor was on) | `rot_hold = (uint8_t)(next_boundary_cck − t)`; `next_boundary_cck = UINT64_MAX` |
| SEL0\* falls with the motor already on and PB7 still low | **no schedule change** — the latch re-takes the same value and rotation never stopped |
| `am_drive_dresb(drive, now)` with the motor on | `end_run`, then `rot_hold = (uint8_t)(next_boundary_cck − t)`, then disarm, then `motor = 0` |
| `am_drive_dresb(drive, now)` with the motor already off | `end_run`, `motor = 0`; **no schedule change** (already disarmed) |
| `am_drive_init`, `am_drive_reset` | `word = 0`, `rot_hold = 0`, `next_boundary_cck = UINT64_MAX`, motor off |
| `am_drive_insert`, `am_drive_eject`, `am_drive_flush` | **nothing** — they touch neither the motor nor the rotation, exactly as today |

**`am_machine_reset` needs no event and no `now`.** `am_drive_reset`
(`am_machine.c:187`) restores the whole power-up posture — `prev_pins` to
`$8F` included — in the same call that rewinds the master clock, so the
armed-at-an-old-CCK hazard I-4 would otherwise raise cannot arise.

### 3.4 What each consumer of the drive's time now uses

| consumer | under the rule |
|---|---|
| `last_write_cck` | the `now` the boundary was called with — identical at every store, because a store happens only inside a boundary, and the boundary's `now` **is** the master clock by I-4 and the §3.1 compare |
| the index → CIA-B FLAG | the same colour clock, the same slot; the disclosed one-CCK EXTER latency (D4.5) is unchanged |
| `writes_quiet` | reads `trk_dirty` and the controller's `pending`; needs no time, unchanged |
| `am_machine_reset` | rewinds `last_write_cck`, `rot_hold` and `next_boundary_cck` together |
| the RESET instruction | keeps `word` and `last_write_cck`; **captures** `rot_hold` and disarms — D3.2's *"the rotation is kept"* becomes **"the phase is kept"**, which is the same physical statement about a stopped disk |

**Rejected alternative** (Gate 0 §3.2): computing `word` lazily from an origin
at each read. It removes a negligible 31.7 k calls/s at the price of making
`word` derived and turning every white-box reader into arithmetic.

---

## 4. The pins event and its two hook sites

### 4.1 The entry

```c
am_status_t am_drive_pins_event(am_drive_t *drive,
                                struct am_chipset *chipset,
                                uint64_t now);
```

It applies **D3.4's rules exactly as `am_drive_tick:710-785` applies them
today**, in the same order, on the levels resulting from the event:

1. Guards: NULL `drive`/`chipset` → `AM_ERROR_INVALID_ARGUMENT`; the
   never-initialised `trk_len` guard → `AM_ERROR_NOT_INITIALIZED`.
2. `pins = am_chipset_disk_drive_pins(chipset)`; `prev = drive->prev_pins`.
3. **Motor latch** at SEL0\*'s falling edge, taking **PB7 live** — Table 8-5's
   *"Each drive will latch the motor signal at the time its select signal
   turns on"*, node01AA's D flip-flop clocked by the high-to-low SELxB\*
   transition. **C-DM11** falls out unchanged: SEL0\* and PB7 in one write
   latch the value *after* the write, because the event is judged on the
   levels after it.
4. **Step** on PB0's falling edge while SEL0\* is low (C-DM3), direction from
   PB1, refused outward at cylinder 0, clamped at 79 (C-DM2), CHNG\* reset
   with a medium present (I-DM1). **C-DM13** falls out unchanged, for the
   same reason as C-DM11.
5. **Side** = 1 − PB2.
6. `prev_pins = pins & AM_DRIVE_PIN_MASK`.
7. **D5.2's two pin-driven run ends**: SEL0\* rising, and the motor going
   off.
8. **The schedule**, per §3.3.

It calls no fallible chipset entry, so it can return only `AM_OK`,
`AM_ERROR_INVALID_ARGUMENT` or `AM_ERROR_NOT_INITIALIZED`.

### 4.2 The bus entry

```c
am_status_t am_bus_drive_pins_event(am_bus_t *bus);
```

```c
if (bus == NULL || !bus->initialized || bus->drive == NULL) {
    return AM_OK;               /* the bench posture, not an error */
}
return am_drive_pins_event(bus->drive, bus->chipset, bus->timing->cck);
```

**`AM_OK` for a bus with no drive, deliberately**, in
`am_bus_drive_sense_bits`'s own idiom (`am_bus.c:843-851`): a bus composed
without a machine has no drive, and every suite that predates R0462 writes
CIA-B PRB through such a bus. An error there would change behaviour in
eighteen suites that have nothing to do with this release.

### 4.3 Site A — the CIA-B register write

`src/machine/am_memory.c`, in `timed_byte_write`'s CIA clause
(`:676-688`), **after a successful `am_cia_write`** and beside the existing
CIA-A overlay re-derivation:

```c
if (cia == &memory->chipset->cia_b
        && (reg == AM_CIA_REG_PRB || reg == AM_CIA_REG_DDRB)) {
    (void)am_bus_drive_pins_event(memory->bus);
}
```

- **After the write, never before**: the drive must see the levels the write
  produced (C-DM11, C-DM13).
- **Only on a successful write**: the early return at `:680` already means
  *"no write happened: nothing to re-derive"*, and that is as true of the
  pins as it is of the overlay.
- **Memory → Bus is an existing direction**, already used one function away
  (`am_bus_drive_sense_bits(memory->bus)`, `am_memory.c:600`). `am_memory.c`
  gains no `bus->drive` dereference and no `am_drive_t` field read, so
  D3.6's and D4.4's one-way arrows are untouched.
- The status is discarded in the shape this clause already uses for
  `am_memory_set_overlay` (`:684`) and `am_chipset_disk_sense` (`:600`), and
  for the same structural reason: on a composed machine the entry is total.

### 4.4 Site B — the CIA reset at the RESET instruction, and why it is not optional

`src/machine/am_machine.c`, in the RESET clause (`:498-535`), **after
`am_drive_dresb`**:

```c
if (machine->cpu.reset_line) {
    status = am_chipset_reset(&machine->chipset);
    if (status == AM_OK) {
        status = am_drive_dresb(&machine->drive, machine->timing.cck);
    }
    if (status == AM_OK) {
        status = am_bus_drive_pins_event(&machine->bus);
    }
    ...
```

**The CIA reset moves all five pins to their pull-ups with no PRB or DDRB
write** (node0153: *"The port pins are set as inputs and port registers to
zero (although a read of the ports will return all highs because of passive
pull-ups)"*). A memory-side hook alone would therefore **miss it**: a RESET
taken while DF0 is selected would leave `prev_pins` saying *"selected"* until
the guest's next PRB write, and **D5.2's run end on SEL0\* rising would fire
late**. Omitting site B introduces the exact defect this release was opened
to avoid. §9.3 specifies the test that bites when it is missing.

**The clause's fallible-operation count rises from three to FOUR**, and the
comment at `:517-521` — which states three — must be corrected in the same
change. The new operation cannot fail on a composed machine:
`am_bus_drive_pins_event` rejects nothing there.

**`am_machine_reset` (P4) raises no event**, because the drive is reset in the
same call (§3.3).

---

## 5. The event set is closed for PB0–PB3 — the argument

A pin here is `am_cia_port_b_pin` → `prb_read`:
`(prb & ddrb) | (port_b_input & ~ddrb)`, with PB6/PB7 overridden by the
timers when PBON is set. **A pin level is a function of exactly five CIA-B
fields**: `prb`, `ddrb`, `port_b_input`, `crb` and the timer-B output state.

By repository sweep at `b5bcd539`, not by recall (Gate 0 §2.2, verified):
`prb` and `ddrb` are written only inside `am_cia.c`; `port_b_input` is written
once, to `$FF`, in `am_cia_init`, and **has no setter anywhere**;
`am_cia_write` has exactly one caller in `src/` (`am_memory.c:679`);
`am_cia_reset` is reached only through `am_chipset_reset`, whose callers are
`am_machine_reset` and the RESET clause.

| # | path | moves | disposition |
|---|---|---|---|
| **P1** | CIA-B **PRB** write via `timed_byte_write` | PB0–PB3, PB7 | **event — site A** |
| **P2** | CIA-B **DDRB** write, same site | PB0–PB3, PB7 | **event — site A** |
| **P3** | CIA-B reset at the **RESET instruction** | all five, to their pull-ups | **event — site B** |
| P4 | `am_machine_reset` | all five | covered: the drive is reset in the same call |
| P5 | CRB write with PBON/START, or a TBHI one-shot | **PB7 only** (node0135: *"PB6 for timer A and PB7 for timer B. This function overrides the DDRB control bit"*) | no hook, **and none needed**: PB7 is consumed only at a SEL0\* falling edge, which is always P1, P2 or P3, where it is read live |
| P6 | timer-B underflow and the pulse's fall | PB7 only | as P5 — the one sub-CCK difference, **H-DT1** |
| P7 | CRA with PBON, timer-A underflow | **PB6 only** (SEL3\*, never read) | irrelevant |
| P8 | `port_b_input` | none — constant `$FF`, no setter | closed |

**Closure.** For **PB0–PB3** the set {P1, P2, P3} is closed. **ADR-0055 E1's
objection** — *"the event set is not closed (DDRB writes; PBON underflows)"* —
is answered on its own terms: DDRB writes **are** in the set, and PBON reaches
only PB6/PB7, of which PB7 is latched solely at a SEL0\* edge.

**The ESYNC argument is retired, not contradicted.** D3.3's *"No step pulse is
missed"* paragraph rests on a CIA write being an ESYNC cycle of at least 5 CCK
(ADR-0024 D2), so two edges cannot fall inside one colour clock. Under this
rule **the argument is no longer load-bearing**: each event is seen on its own,
in order, however close together the events fall. It is replaced by the
closure above, and A1 must replace it rather than delete it silently.

### 5.1 H-DT1 — the one difference between the two models

Per-CCK, the motor latch takes PB7 at the tick **after** the write;
event-driven, it takes PB7 **at** the write. If timer B underflows with PBON
set on CRB at exactly that next tick's E tick, the two latch different values.

**No source describes this race**; no Commodore software drives DSKMOTOR\*
from CIA-B timer B with PBON; Table 8-5 requires MTRXD\* *"set up … before
selecting"*, and node01AA gives **1.4 µs** of setup and hold around the
SELxB\* edge — longer than one colour clock (282 ns). **The event model is, if
anything, closer to the hardware's stated contract.** Recorded as a hypothesis
with a trigger (§13); **no behaviour is chosen on it**.

---

## 6. Constraints (supersedes R0462 §2 constraint 3)

1. **A4-C3 is binding** (ADR-0061 D4.6, from Gate 2 attempt 4), and each of its
   clauses is met by construction:
   - **each event's resulting PB0–PB3 and PB7 levels, seen in order, not a
     flag** — one synchronous call per event, at the event, so a
     select-then-deselect pair between two boundaries still latches the motor
     and steps (§4.1);
   - **a named chipset query, never a chipset field** —
     `am_chipset_disk_drive_pins`, unchanged;
   - **no chipset → drive call** — the direction is Memory → Bus → Drive and
     Machine → Bus → Drive;
   - **the index still falls at the same CCK** (§3.2, §7);
   - **reads still arrive every 112 CCK while selected, spinning and loaded**
     (§3.2);
   - **D4.2's equal-period storing invariant holds** — the drive's word period
     is still `AM_DRIVE_WORD_CCK` = 112, unchanged, and still must equal
     `AM_CHIPSET_DSK_WSER_PERIOD` (a Register invariant).
2. **The one-way arrows are unchanged.** `src/machine/am_drive.c` calls **no
   `am_bus_*` function and no `am_cia_*` function**, and dereferences no
   `am_chipset_t` field. `tests/check_bus_discipline.sh` checks **(2)** and
   **(3)** therefore **hold as written**, with their participant lists
   unchanged: `am_drive.c` is still called from `enter_one_cck`, just not on
   every colour clock. Only the script's prose (`:37-38`, *"which
   enter_one_cck ticks once per colour clock after the chipset"*) is corrected.
3. **`tests/check_disk_sense_structure.sh` is unaffected**, verified rather
   than assumed: its four clauses count `port_a_input` writers,
   `am_cia_port_a_input_bits` references, `am_chipset_disk_sense` references
   and `am_cia_port_a_pin` call shapes. This release touches none of them.
4. **Determinism (§4.4).** Integer arithmetic on the master clock only. No new
   source of time.
5. **Smallest Correct Change (§6.5).** The boundary's body, the encoder, the
   decoder, the run rules and every sense line are moved, not rewritten.

---

## 7. Exactness — the obligation, and what discharges it

**The obligation.** *Every boundary must fall at the same colour clock and
deliver the same word as the per-CCK model, and every pin-derived effect must
leave the same state, for every sequence of motor events, inserts, ejects,
resets and DRESBs.* This release is a cost change; a behavioural difference is
a defect, not a trade-off.

### 7.1 Why `t = now + 1` is the right anchor at both sites

At **site A**, the write lands **after** `am_bus_cpu_cycle` has elapsed the
whole ESYNC duration (`am_bus.c:596-647`: *"THE WHOLE DURATION IS ELAPSED
BEFORE THIS RETURNS"*, with `cycle_cck_debt` settled before the caller's
transfer). So at the instant `timed_byte_write` runs, `enter_one_cck` has
**already completed** for colour clock `now`, and the first tick that the
per-CCK model's drive would have sampled the new pins on is `now + 1`.

At **site B**, the RESET clause runs at an instruction boundary, and the next
`enter_one_cck` is likewise at `now + 1`.

Two consequences, both required:

- **Order is preserved.** The old model applied pins *before* rotation inside
  one tick. The new model applies pins at `now`, strictly between
  `enter_one_cck(now)` and `enter_one_cck(now + 1)`, so a boundary at
  `now + 1` still sees the post-event state and a boundary at `now` still saw
  the pre-event state.
- **A boundary due at `now + 1` is correctly suppressed** when the event stops
  the motor, because the disarm happens before that `enter_one_cck` runs.

### 7.2 The four equivalences, and what proves each

| # | claim | proof obligation |
|---|---|---|
| **E1** | the boundary grid is identical for a motor that never stops | D7.1(c): two indices exactly **709,408 CCK** apart on PAL; the NTSC pulse at word 0 after 6,392 words |
| **E2** | the grid resumes **in phase** across any motor stop, including a DRESB | §9.3's new phase tests, whose expected colour clock is **computed in the test from `(motor-on CCK + held phase)`**, never read back from the model |
| **E3** | every pin-derived effect is unchanged | the whole of `test_disk_drive.c` group (b) and all of `test_disk_sense.c`, unweakened |
| **E4** | the machine as a whole is unchanged on a real workload | a **frame-by-frame diff of `ks_disk_run`'s `[frame N]` lines** against `ks_host_medium_9000.log`, with §7.3's one disclosed difference and no other |

**The oracle rule.** No test may take its expectation from the new
implementation. Where an expected colour clock is needed it is **transcribed
arithmetic** (`anchor + k × 112`), for the reason `test_bitplane_dma.c:51`
states: *"A test that took its expectation from `am_chipset.c` would prove
nothing."*

> **DEFECT IN THIS SPECIFICATION, FOUND AND REPAIRED AT GATE 3 (2026-09-17).**
> **E4's named oracle is STALE, and diffing against it would have produced a
> false positive.** This file (and Gate 0 §7, and A1.5) names
> `releases/R0462_Drive_And_Medium/docs/gate4/ks_host_medium_9000.log` as the
> reference for the frame-by-frame diff. That log was committed at `869d2819`
> (R0462's Gate 4 host half). **Exactly one commit touching `src/` has landed
> since: `52895636`, which carries R0465's Gate 3 — a display-path change.**
>
> Gate 3 therefore ran the instrument **on the unmodified tree at HEAD
> (`cda1dce5`), before making any change**, and the result is that
> **87 of its 180 `[frame N]` lines already differ from the committed log** —
> in `nonblack_lines` (by one), `seeks`, `dsk_lencnt` and `cck`. The drift is
> R0465's and is nothing to do with this release.
>
> **What is IDENTICAL between that pre-change run and the committed log, at
> every one of the 93 sampled points:** `dskblk`, **`index_word0`**,
> `cyl_max`, `bad_sectors` and `motor_on`, and every endpoint at frame 9,000
> (131 DSKBLK, 300 rotations, cylinder 71, `bad_sectors = 0`). So the disk
> side has not drifted at all, and **`index_word0` — the one counter §7.3
> bounds at ±1 — carries ZERO pre-existing noise**, which is what makes the
> bound meaningful.
>
> **The repair:** E4 is discharged by diffing the post-change run against a
> **pre-change run of the same tree in the same environment**, which is the
> comparison that isolates this release; the committed R0462 log is retained
> as the endpoint reference it still correctly is. Reporting the R0465 drift
> as an R0467 defect — which diffing against the stale log alone would have
> done — is precisely the error this note exists to prevent.

### 7.3 The one observable difference, disclosed and bounded

`word` changes **111 colour clocks earlier** than it used to. Old: the
boundary at `b` delivers W and `word` becomes W+1 at tick `b + 111`. New: the
boundary at `b` delivers W and `word` becomes W+1 at `b` itself. **The value
delivered at every boundary is identical**; only the instant at which a
white-box observer *between* boundaries reads the change moves.

Two known observers, both accounted for:

- `tests/machine/test_disk_drive.c:785-787` — §9.2.
- `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c:202-243` — its
  `index_word0` counter (`w == 0 && prev_word != 0`) still counts **exactly
  one per revolution**, but the transition is observed 111 CCK earlier.
  **Bound:** at most **±1 in the running count at one frame boundary per
  revolution**, and no difference in the total. **Gate 4 must read the E4 diff
  against that bound**; anything else is a defect. This is registered (§13) so
  a benign shift cannot be read as a regression, or a regression as a shift.

> **DEFECT IN THIS BOUND, FOUND AND REPAIRED AT GATE 3 (2026-09-17). The
> clause "and no difference in the total" is WRONG, and the measured run
> violates it while behaving correctly.**
>
> **Measured** (9,000 frames, after against a pre-change run of the same tree
> in the same environment): **every column is byte-identical** — `cck`,
> `nonblack_lines`, `dskblk`, `dsksyn`, `index_flag`, `cyl_max`,
> `bad_sectors`, `seeks`, `motor_on`, `dsk_lencnt` and `pc` — **except
> `index_word0`, whose total reads 299 against 300.**
>
> **Why the bound was wrong.** `index_word0` samples `drive.word` **once per
> machine step**, and `word == 0` lasts exactly one word period (112 CCK).
> Moving the transition 111 CCK earlier shifts that 112-CCK window against
> the step grid, so a window that a long step straddled before can fall
> entirely inside one step after — and an observation is lost. That is an
> **aliasing property of the instrument's sampling**, not of the drive, and
> it can therefore change the total by one. The specification asserted a
> property of the observer that the observer does not have.
>
> **Why this measurement is nevertheless NOT a lost index pulse, which is the
> thing the bound was really protecting.** The delta appears **once**, at
> sample 26, and is **exactly −1 for the rest of the run** (min −1, max 0
> across all 93 samples), while the counter itself climbs 233 → 299 over the
> following **66 revolutions counted identically in both models**. A model
> that were dropping index pulses would diverge by **one per revolution** and
> end near −300. A constant −1 is one lost *observation*; a lost *revolution*
> is arithmetically excluded by the run's own shape.
>
> **The repaired bound**, which is what Gate 4 reads against: *every column of
> the `[frame N]` lines is identical except `index_word0`; `index_word0` may
> differ by **at most 1 in total and at most ±1 at any sample**, and the delta
> **must not grow with the revolution count** — a divergence that grows is a
> lost pulse and a defect.* The unit-level guarantee is unchanged and is
> asserted directly in `test_disk_drive.c` group (c): two indices exactly
> **709,408 CCK** apart, and the NTSC pulse on the 112-CCK grid.

---

## 8. Entries and public surfaces (supersedes R0462 §1.4's drive block)

```c
/* the drive */
am_status_t am_drive_init(am_drive_t *drive);                    /* unchanged */
am_status_t am_drive_reset(am_drive_t *drive);                   /* unchanged */
am_status_t am_drive_dresb(am_drive_t *drive, uint64_t now);     /* SIGNATURE CHANGED */
am_status_t am_drive_flush(am_drive_t *drive);                   /* unchanged */

am_status_t am_drive_word_boundary(am_drive_t *drive,            /* REPLACES am_drive_tick */
                                   struct am_chipset *chipset,
                                   uint64_t now);
am_status_t am_drive_pins_event(am_drive_t *drive,               /* NEW */
                                struct am_chipset *chipset,
                                uint64_t now);
static inline uint64_t am_drive_next_boundary_cck(const am_drive_t *drive); /* NEW */

/* the bus */
am_status_t am_bus_drive_pins_event(am_bus_t *bus);              /* NEW */
```

**`am_drive_tick` is removed.** Everything else in R0462 §1.4 —
`am_drive_sense_bits`, `am_drive_set_video_standard`, `am_drive_insert`,
`am_drive_eject`, `am_drive_writes_quiet`, `am_bus_drive_attach`,
`am_bus_drive_sense_bits`, the three machine entries, the chipset's four disk
entries and `am_cia_flag_input` — is **unchanged**.

**`am_drive_next_boundary_cck`** is `static inline` and returns
`drive == NULL ? UINT64_MAX : drive->next_boundary_cck`, so a NULL drive can
never match a real colour clock.

### 8.1 Five changed public surfaces — §6.3, Francesco's

| surface | change | why it cannot be avoided |
|---|---|---|
| `am_drive_pins_event` | **new** | the event model's whole point: the drive must be told, in order, at each event |
| `am_bus_drive_pins_event` | **new** | the drive is reached through the component that owns the wire; a direct `am_memory.c` → `am_drive.c` call would put a device dereference in the memory unit and break D3.6's arrow |
| `am_drive_next_boundary_cck` | **new** (inline) | the hot compare must not read an `am_drive_t` field from `am_bus.c`, and must not cost a call |
| `am_drive_word_boundary` | **replaces `am_drive_tick`** | the entry's contract changes from *"one colour clock"* to *"the colour clock you scheduled"*, and it needs the clock, which `am_drive_tick` was never given |
| **`am_drive_dresb`** | **gains `uint64_t now`** | §8.2 |

**All five are new or changed public surfaces and are therefore Francesco's
(§6.3, §14.2).** A1 item 6 must carry all five (§11); **Gate 0's §9 item 6
names only three** (§12).

### 8.2 Why `am_drive_dresb` must be given the clock

D3.2 keeps the rotation across the RESET instruction, and §3.4 turns that into
*"the phase is kept"*. Capturing the phase means evaluating
`next_boundary_cck − (now + 1)`, which needs `now`. `am_drive_dresb` has no
clock and cannot get one: the drive no longer has a `cck` field, and the entry
is handed neither the chipset nor the bus.

Three alternatives were examined and each is wrong:

1. **Let site B's pins event do the capture.** It has `now`, and in the RESET
   clause it always follows. But `am_drive_dresb` is a **public entry called
   directly** (`test_disk_drive.c:647`, `:1196`), and it would then leave the
   drive **armed with the motor off** — I-1 broken, and a later boundary
   firing on a stopped disk. A public entry may not depend on a caller
   remembering to make a second call.
2. **Disarm and set `rot_hold = 0`.** Cheap, and **wrong**: it shifts the word
   grid by up to 111 CCK whenever the motor restarts after a RESET — which is
   precisely what Kickstart does. It fails the exactness obligation, which
   names DRESBs explicitly.
3. **Leave the schedule armed and reconcile at the next boundary.** The
   reconciliation cannot recover the phase, because by then the only time the
   drive knows is the boundary's own; and if the motor restarts before that
   boundary the reconciliation never happens at all.

**So the parameter is added, and the change is recorded as Francesco's.** Its
only `src/` call site is `am_machine.c:522`.

---

## 9. What must not change, and what legitimately changes

### 9.1 Behaviour that must pass unweakened

**All of `tests/machine/test_disk_sense.c`** — every case reaches the machine
through `am_memory_write8`/`am_memory_read8` on CIA-B PRB/DDRB and CIA-A PRA
(`:139`, `:200-343`), so every one of them now raises site A's event; and it
reads no `am_drive_t` field, so nothing in it is coupled to the mechanism.
**Re-run unchanged, as the behavioural floor.**

**In `tests/machine/test_disk_drive.c`, every behavioural assertion**: every
vector and round-trip; motor latching including **C-DM11**; the step, its
refusal at cylinder 0 and its clamp at 79; CHNG\* with and without a medium;
the swap test; side polarity; RDY\*; **C-DM13**; the sense value `$28`; the
diskette surviving `am_machine_reset`; DRESB turning only the motor off; two
indices exactly **709,408 CCK** apart; no index when deselected, stopped or
empty; EXTER one CCK late; the full-track read with no lost word; the
contiguous write; completion without a drive; no read call while writing;
**every run-end case**; the seam; writes-quiet; two machines byte-identical;
the one-way arrows. **`:484`'s `prev_pins == 0x8F` at power-up is unchanged.**

**And the host Kickstart run re-run**: 131 DSKBLK, 300 rotations, cylinder 71,
`bad_sectors = 0` at frame 9,000, with the E4 diff of §7.2.

### 9.2 Assertions about the mechanism, which legitimately change — each with its reason

| site | assertion today | change, and why |
|---|---|---|
| `:659-663` | DRESB keeps `rot_cck`, `word`, `cck` | `cck` is removed; `rot_cck` → **`rot_hold` captured** at DRESB; `word` still kept. Assert the capture's **value**, not merely that a field survived |
| `:679` | after `am_machine_reset`: `rot_cck == 0 && word == 0` | → `rot_hold == 0 && word == 0 && next_boundary_cck == UINT64_MAX` |
| `:685-690` | `last_write_cck == 0 && drive.cck == timing.cck` | the drive has no clock. The *"agrees with the master clock"* property **moves to a write test**: the stamp equals `timing.cck` at the boundary that stored the word. The property is kept, its carrier changes |
| `:275-279` `seed_rotation` | `word = W; rot_cck = 0` | → `word = W; next_boundary_cck = timing.cck + 1`. The helper must also **assert the motor is on**, or it would seed a state I-1 forbids |
| `:756-758` | `first = m->drive.cck` | → `m->timing.cck`. The 709,408 difference is unchanged |
| `:785-787` | `first == 0` from `drive.word` right after the NTSC index | `word` now names the **next** boundary's word, so it reads **1** (§7.3). Assert `== 1` **with that reason recorded**, **and additionally** assert the FLAG's colour clock is a multiple of 112 from the seed — the second assertion survives any future change of mechanism, which is why both are required |
| `:647`, `:1196` | `am_drive_dresb(&m->drive)` | the call gains `m->timing.cck` (§8.2). A call-shape change, not a behavioural one |

**Nothing else in the suite may be weakened, deleted or relaxed.** A changed
assertion not in this table is a defect at Gate 3.

### 9.3 New acceptance — the mechanism's own tests

Added to `tests/machine/test_disk_drive.c`, group (b) unless noted. These are
the verifications the new mechanism actually needs, and no others.

1. **The schedule invariant (I-1)**, checked at power-up, after a reset, after
   a motor-on, after a motor-off and after a DRESB.
2. **Phase across a motor stop (E2).** Stop the motor at a known offset inside
   a word, elapse an arbitrary interval, restart it, and assert the next index
   falls at the colour clock computed as *(motor-on CCK + 1 + held phase)* —
   the arithmetic transcribed in the test.
3. **Phase across a DRESB (E2).** The same, with the stop caused by
   `am_drive_dresb`, which is the case §8.2 exists for.
4. **Site B bites.** A RESET instruction taken **while DF0 is selected with a
   run open**: the run must end **at the instruction**, not at the guest's next
   PRB write. *This test fails if site B is omitted*, which is the whole reason
   it is specified here rather than left to Gate 3.
5. **P2 is in the set.** A **DDRB write alone**, with PRB untouched, that
   changes SEL0\*'s level, is seen — the path ADR-0055 E1 objected was missing.
6. **The clock property's new carrier**: `last_write_cck == timing.cck` at the
   boundary that stored a word.
7. **The bench posture**: `am_bus_drive_pins_event` on a bus with no drive
   returns `AM_OK` and changes nothing.
8. **Group (f), structure:** `sizeof(am_machine_t)` and `sizeof(am_drive_t)`
   **re-measured at Gate 3 and asserted, never predicted** (ADR-0054 D5), at
   all three sites: `tests/machine/test_disk_drive.c:1332-1340`,
   `src/hal/rpi4/main.c:160-171`, `src/hal/rpi4/mmu.h:22`.

### 9.4 The closure's own guard — a new structural check

**`tests/check_drive_event_closure.sh`**, registered in `verify`, in the
counted-set idiom of `tests/check_disk_sense_structure.sh` and
`check_bus_discipline.sh` check (4): comments stripped before every grep, a
missing stripper failing loudly, and named blind spots recorded.

It asserts what **no running-machine test can** — that **E-DT1's closure is
still true of the code**:

1. `prb` and `ddrb` are **assigned** only in `src/machine/am_cia.c`;
2. `port_b_input` is **assigned** only in `am_cia_init`, and has no setter;
3. `am_cia_write(` is **called** from `src/` inside **exactly one enclosing
   function**, `am_memory.c`'s `timed_byte_write`;
4. `am_cia_reset(` is **called** from `src/` inside **exactly one enclosing
   function**, `am_chipset_reset`;

   > **Corrected 2026-09-17 at Gate 2, condition C4.** Revision 1 wrote both
   > clauses as *"referenced … from exactly one site"*. `am_cia_reset(` appears
   > **seven** times in `src/` — two real calls (`am_chipset.c:1000` for CIA-A
   > and `:1004` for CIA-B) and five in comments — so the clause **would have
   > failed on the unmutated tree**, and a guard that fails green gets relaxed
   > under pressure, which is how a structure check dies. The invariant the
   > closure actually needs is *one enclosing function*, not one textual
   > reference: it is what makes P3 the only reset path. Comments are stripped
   > before matching, as `check_bus_discipline.sh` already does.
5. `am_bus_drive_pins_event(` is referenced in `src/` from **exactly two**
   sites, `am_memory.c` and `am_machine.c` — so neither hook can be deleted
   silently, and a third cannot appear unnoticed.

**It must be shown to bite**, by deliberate mutation, one mutation per clause,
with the unmutated copy passing first. **This is the release's one new file**,
so `CMakeLists.txt` gains its `verify` COMMAND line and nothing else.

*Why it earns its place, against the standing rule that a test must serve a
real objective:* the closure is the entire correctness basis of the change, it
is a property of **where code sits** rather than of what the machine does, and
a future second writer of `prb` would be silent, plausible and wrong.

---

## 10. The frozen R0462 specification — superseded sections, by reference

`releases/R0462_Drive_And_Medium/specs/drive_and_medium.md` is **frozen and is
not edited**. These of its sections are superseded by this file, and a reader
must read this file in their place:

| R0462 §  | superseded by | what changed |
|---|---|---|
| **§1.3**, the field list and its Gate 3 amendment's `cck` bullet | §2 | `rot_cck` → `rot_hold`; `cck` removed; `next_boundary_cck` added; `word` sharpened |
| **§1.4**, the drive's entry block | §8 | `am_drive_tick` removed; three entries added; `am_drive_dresb`'s signature |
| **§2 constraint 3**, the call site | §3.1, §6 | the scheduled compare replaces the per-CCK call |
| **§3.1**, its last bullet (*"No pulse is missed … ESYNC"*) | §5 | the ESYNC argument is **retired, not contradicted**; the closure argument replaces it |
| **§3.3**, the `rot_cck`, `word` row of the reset table | §3.3 | the three fields' rows across the three entries |
| **§4**, its first bullet (*"Every CCK: sample the pins…"*) | §3.2 | the scheduled boundary; the boundary's own work is unchanged |
| **§7.4**, cost | §11 (validation) | the criterion is unchanged at **≥ 1.15×**; it has now been read at 104 and is read again here |

Everything else in R0462's specification — §5 synthesis, §6 the write path and
the decoder, §7.1's groups (a)–(f) as behaviour, §7.2, §7.3 — **stands
unchanged and governs this release too**.

---

## 11. Validation

### 11.1 Host (in `verify`, before the board)

`verify` **0 FAIL**, with `test_disk_drive.c` and `test_disk_sense.c` as §9
specifies, the seven `check_bus_discipline.sh` checks and
`check_disk_sense_structure.sh` passing unchanged, and
`check_drive_event_closure.sh` passing and shown to bite.

Outside `verify`: the **E4 frame-by-frame diff** of `ks_disk_run` against
`ks_host_medium_9000.log`, clean but for §7.3's bounded `index_word0` shift.

### 11.2 The board sitting — TWO boots, in this order

**The "before" reading is already taken and committed**
(`docs/evidence/uart_rtf3_before.txt`); that box is ticked and cannot be
re-opened. Both images must **announce their own name on the UART at boot**,
so no capture can be attributed to the wrong image.

**Boot 1 — the R0467 standard image** (banner `r0467-rtf3-after`), R-PO
+pacing stage. The medium is inserted at the run's first drain callback, the
configuration R0462's own Gate 4 amendment fixed and this release does not
touch (`docs/gate4/cost_reading_configuration.md`); **no `main.c` change is
needed for the reading.**

- **THE PRIMARY CRITERION: `[R-PO+pacing] busy+output ≥ 115`**, against the
  recorded **104**.
- Read beside it, **not gated**: `none`, against 110 (and R0454's 138/137/133);
  `+pacing(capacity)`; `paced(throttle ON)`; `lead_min5_us`.
- **Validity (ADR-0052 D4), and the reading is void without it:** `none x4`
  flat within ±1 **and** `throttled = 0x0` throughout.
- **Comparability is satisfied by construction:** the R-PO busy guest is the
  same frozen R0375 program, the same 134,784,170 colour clocks, the same
  standard image. The only difference between 104 and this reading is the
  mechanism — which is exactly why this instrument, and not the D8 counters,
  is the criterion.

**Boot 2 — the R0467 Kickstart image** (banner `r0467-ks`), ADR-0059 D8's boot
2 method.

- The `[R0454 KS] D8` line at t = 60 s, read against the 2026-09-16 capture
  (`releases/R0463_SD_Storage_Path/docs/gate4_board/uart_boot2_attempt3_written.txt`):
  `dma_hold_episodes`, `dma_late_links`, `min_fresh_segments`,
  `max_producer_gap_us`.
- The 5-second status lines, for the time structure — the ones that showed the
  collapse coinciding with Workbench taking the screen, not with t = 0.
- **The behavioural floor: `bad_sectors = 0` and AmigaDOS booting off the
  diskette.** A faster machine that reads the disk wrongly fails this release.

### 11.3 How the counters are read — the fork, declared BEFORE the sitting

Reference posture after the prime is 0 / 0 / ≥ 1 (ADR-0056 `:514-518`);
R0454's board figures were **0 / 0 / 4**.

- **RTF-3 ≥ 115 and counters restored to 0 / 0 / ≥ 4 → the finding is
  discharged and R0467 freezes.**
- **RTF-3 ≥ 115 and counters NOT restored → the residual is the Workbench-era
  workload's own real-time cost.** That is **a new finding under §28.3, and a
  Platform Output question about the budget under a real desktop — NOT an
  extension of this release.** R0467 still freezes on its own criterion.
- **RTF-3 < 115 → the release has not met its objective**, and the gap is
  reported as a gap rather than rounded up. The cost model (Gate 0 §4) and the
  measured `none` figure say where the remainder went.

Both mechanisms are known to be real (Gate 0 §0.1): the tick removed the
headroom, the Workbench workload consumes what is left. The fork exists so
that a partial recovery is read correctly the first time.

**Bare-metal validation on the physical Raspberry Pi 4 is Francesco's alone.**
This release stops and hands off cleanly at that step.

---

## 12. ADR-0061 Amendment A1 — what it must say

Gate 0 §9's nine items, **with item 6 corrected and one item added**. A1 is
blind-reviewed at Gate 2 and then Francesco's to ratify; Gate 3 does not open
before that.

1. **D4.6:** the criterion was never read at R0462's Gate 4 and **has now been
   read: 104 against ≥ 115, a fail**; the fallback is engaged on that
   evidence. RTF-3 stays the go/no-go and is read again at R0467's Gate 4,
   with the D8 counters beside it and §11.3's fork declared in advance.
2. **D3.1's field table:** `rot_cck` → `rot_hold`; `cck` removed;
   `next_boundary_cck` added; `word`'s meaning sharpened.
3. **D3.2's reset table:** rows for the three fields across the three entries;
   the RESET note becomes *"the RESET clause raises the pin event after
   `am_chipset_reset` and `am_drive_dresb`"*.
4. **D3.3 Pins:** sampled at events, not per colour clock; the event set
   P1–P3 with the closure argument and the PBON clause; the *"No step pulse is
   missed"* paragraph **replaced** — the ESYNC argument retired, not
   contradicted.
5. **D4.1:** the scheduled boundary replaces *"Every CCK: sample the pins"*;
   **the boundary's work is unchanged**.
6. **D4.4:** *"per-CCK participant"* → *"a scheduled participant in the
   terminating chain"*; and **FIVE public-surface changes**, all §6.3,
   Francesco's — `am_drive_pins_event`, `am_bus_drive_pins_event`,
   `am_drive_next_boundary_cck`, `am_drive_word_boundary` replacing
   `am_drive_tick`, and **`am_drive_dresb`'s new `now` parameter** (§8.1,
   §8.2). *Gate 0 named three.*
7. **Alternative (L)** becomes the decision; the per-CCK tick moves to the
   alternatives **with its measured cost** (`none` 138/137/133 → 110,
   `busy+output` 118–130 → 104, at identical guest workload).
8. **Register:** the *"Drive tick cost"* row discharged by amendment; new rows
   E-DT3, H-DT1, H-DT2, H-DT3, and E-DT1 with its structure check (§9.4).
9. **Consequences:** the blast radius of §14; `sizeof` re-measured, never
   predicted; R0462's specification sections superseded **by reference**
   (§10), the frozen file unedited.
10. **ADDED — two Gate 1 decisions that are architectural, not editorial:**
    (a) **SEL0\* at the boundary is taken from `prev_pins`**, licensed for
    PB0–PB3 only by the closure, with PB7 always read live at the latch
    (§3.2); (b) **`am_drive_dresb` takes the clock**, with the three rejected
    alternatives recorded (§8.2).

---

## 13. Register (moves to `PLATFORM_INPUT_MILESTONE_STATE.md` at Gate 5)

| item | class | owner | trigger |
|---|---|---|---|
| **E-DT1** — PB0–PB3 move only through P1–P3; PB7 additionally through PBON paths, consumed only at a SEL0\* edge | established by repository sweep + node0135/node0153 | Platform Input | any new writer of `prb`/`ddrb`/`port_b_input`/`crb`, or a new caller of `am_cia_write`/`am_cia_reset` in `src/` — **guarded by `check_drive_event_closure.sh`** (§9.4) |
| **E-DT2** — the scheduled boundary reproduces the per-CCK boundary and word exactly | established by derivation | R0467 | D7.1(c)/(d) failing; the E4 `[frame N]` diff differing beyond §7.3's bound |
| **E-DT3** — the per-CCK tick costs the bare machine about a fifth of its speed (`none` 138/137/133 → 110; `busy+output` 118–130 → 104, identical guest workload) | **established by board measurement 2026-09-16** | — | discharged as a finding; the repair's own reading is §11.2 |
| **H-DT1** — the PBON/SEL0\* sub-CCK race; the hardware's 1.4 µs setup/hold favours the event model | hypothesis | Platform Input | hardware evidence of the latch's sampling instant; software driving DSKMOTOR\* from CIA-B timer B with PBON |
| **H-DT2** — ≈80–120 A72 cycles per CCK today, ≈4 after | hypothesis, order confirmed by E-DT3 | R0467 Gate 4 | boot 1 of §11.2 |
| **H-DT3** — removing the per-CCK cost restores the D8 window to 0 / 0 / ≥ 4 | **hypothesis, weaker than RTF-3** | Platform Output | boot 2; if not restored, §11.3's new §28.3 finding on the Workbench-era budget |
| **CONV-DT1** — the boundary reads SEL0\* from `prev_pins`, not from a fresh query; licensed for PB0–PB3 only by E-DT1, PB7 always read live | convention resting on E-DT1 | Platform Input | any new path that can move PB0–PB3; E-DT1's own trigger firing |
| **Disclosure** — `word` changes 111 CCK earlier than under the per-CCK model; delivered values identical. `ks_disk_run`'s `index_word0` may differ by **±1 at one frame boundary per revolution**, never in total (§7.3) | disclosure | R0467 | a `[frame N]` difference outside that bound |
| **The five changed public surfaces** (§8.1) | **owed — §6.3, Francesco's** | R0467 | A1's ratification; Gate 3 may not open before it |
| **RTF-3 ≥ 1.15× is the primary criterion**, against the recorded 104; the D8 counters are read beside it, with §11.3's fork declared before the sitting | criterion + pre-declared fork | R0467 Gate 4 | a reading below 115; counters not restored with RTF-3 cleared → a new §28.3 finding |
| **`AM_DRIVE_WORD_CCK` (112) must still equal `AM_CHIPSET_DSK_WSER_PERIOD`** | invariant, carried from R0462/R0464 unchanged | R0462 / R0464 | any change to either figure |

---

## 14. Blast radius — every file, dispositioned

| file | disposition |
|---|---|
| `src/machine/am_drive.c` | the tick splits into `am_drive_pins_event` and `am_drive_word_boundary`; `am_drive_dresb`, `am_drive_init`, `am_drive_reset` maintain the schedule; the D3.3 comment's ESYNC argument replaced by the closure argument |
| `include/aminds/am_drive.h` | the three fields; the header prose (`:165-166`, `:218-225`, `:269-304`); the entry comments; the inline accessor |
| `src/machine/am_bus.c`, `include/aminds/am_bus.h` | the scheduled compare at `am_bus.c:109-132`; its cost comment, which today declares the per-CCK price; `am_bus_drive_pins_event` beside `am_bus_drive_sense_bits` (`am_bus.c:843`, `am_bus.h:869`) |
| `src/machine/am_memory.c` | **hook site A** at `:676-688` |
| `src/machine/am_machine.c` | **hook site B** at `:498-535`; the `am_drive_dresb` call at `:522`; the fallible-operation count comment at `:517-521` (three → four); the reset prose at `:181-183` |
| `src/machine/am_chipset.c` | **unchanged**; one line of prose at `:3450-3473` noting the query is now called at events only |
| `tests/machine/test_disk_drive.c` | §9.2's seven sites, §9.3's eight additions |
| `tests/machine/test_disk_sense.c` | **no change expected** — re-run as the behavioural floor (§9.1) |
| `tests/check_bus_discipline.sh` | participant lists **unchanged**; only the *"ticks once per colour clock"* prose at `:37-38` |
| `tests/check_disk_sense_structure.sh` | **unaffected**, verified against its four clauses (§6.3) |
| `tests/check_drive_event_closure.sh` | **new** (§9.4) |
| `CMakeLists.txt` | one `verify` COMMAND line for the new check, and nothing else |
| `src/hal/rpi4/main.c:160-171`, `src/hal/rpi4/mmu.h:22`, `tests/machine/test_disk_drive.c:1332-1340` | the two `sizeof` figures **re-measured at Gate 3**, never predicted. No other HAL change; no HAL header change |
| `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c` | still compiles unchanged; §7.3's `index_word0` note applies to its output, not its source |
| `docs/adr/0061-drive-and-medium.md` | **Amendment A1** (§12) |
| `releases/R0462_Drive_And_Medium/specs/drive_and_medium.md` | **frozen, not edited**; superseded by reference (§10) |
| `PLATFORM_INPUT_MILESTONE_STATE.md` | rows R0462 and R0467; §13's Register at Gate 5 |
