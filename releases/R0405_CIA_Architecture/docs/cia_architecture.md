# CIA Architecture — Design Document (R0405, Gate 1, revision 2)

**Status:** design for ADR-0022 revision 2. Revision 1 went to Gate 2
review (the R0398 rule: review precedes freeze) and the review
returned FAIL; this revision applies all fourteen conditions. Ground
truth: R0404's findings F-CC1…F-CC12 **plus the five Appendix F
leaves the review fetched** (nodes 014F/0150/0151/0152/0153) and the
example listing node02E1 — see the erratum in the release document:
R0404's "Appendix F fetched complete" claim was false, and the
appendix has now been swept to its leaves.

## 1. The shape: one chip, two wirings

The A500 carries two **identical 8520 parts** whose differences are
entirely in what the board wires them to. The model mirrors that:

- **`am_cia_t`** — one 8520 model: 16 registers, two timers, TOD with
  alarm, SDR, ICR (mask + data), CRA/CRB, two 8-bit ports with DDRs,
  and one observable `/IRQ` line level — presented as a **level with
  a defined idle** (node0152: open drain, wired-OR, "normally off"),
  never a boolean event.
- **Two instances, `cia_a` and `cia_b`, owned by the chipset**
  (`am_chipset_t`) — a placement *choice*, argued in ADR-0022 D2
  (§15.6 classes the CIAs as device state; the chipset placement wins
  on the tick, the interrupt backbone, and free `memcmp` determinism
  — with the stated constraint that **no pointer ever enters
  `am_chipset_t`**).
- **Wiring is per-instance data, not per-instance code**: which data
  lane (D7-0 / D15-8), which TOD source (frame tick / HSYNC), what the
  port bits mean (OVL and /LED on CIAA PRA; the disk control block on
  CIAB PRB), and which interrupt path the `/IRQ` line will eventually
  drive (PORTS/level 2 vs EXTER/level 6 — a later release, see §6).

## 2. Memory routing: an explicit attach, then the documented decode

**The path (ADR-0022 D3).** `am_memory_t` today reaches nothing but
its bus; a CIA access has no route. The route is created explicitly:
`am_memory_attach_chipset(am_memory_t *, struct am_chipset *)` — the
forward-declared attach pattern `am_memory_attach_bus` already uses —
wired **only** in `am_machine_init`. One-way arrow: memory calls the
CIA; the CIA never calls anything. **Bench posture, stated:** with no
chipset attached the CIA windows fall back to the DEVICE placeholder
exactly as today (`am_memory_init` leaves the pointer NULL).

The two map windows exist since R0355 as DEVICE placeholders
(`$BFD000–$BFDFFF`, `$BFE000–$BFEFFF`). This design claims them:

- register select = **A11–A8** (node0150 delegates to the register
  map; F-CC7's `r`);
- CIAA responds at **odd** byte addresses in its window (DB7-DB0
  wired to the 68000's D7-0, `BFEr01`); CIAB at **even** byte
  addresses (DB7-DB0 wired to D15-8, `BFDr00`);
- a byte access at the **wrong parity** for its window selects no
  CIA and resolves to the placeholder `$00` — stated here, not left
  for Gate 3 to invent;
- **all other address bits are don't-cares within the window** — the
  documented partial decode, modelled as documented. The windows' own
  bounds (a R0354 convention) stay as they are. **H-M2's disposition
  is recorded in ADR-0022's Consequences**: the don't-cares inside
  the windows and the mirrors across the wider space come from the
  same sentence of node014B; modelling the first and not the second
  is a stated choice (the wider bounds belong to the map ADR), not a
  difference in evidence.

**node014B's inconsistency — a paired label transposition, rescued
(not discarded):** the two printed binary strings are transposed *as
a pair*: CIAA's string encodes A13=0, A12=1, A0=0 — exactly CIAB's
documented characteristics — and CIAB's string encodes CIAA's.
Swapping the labels back makes every statement in node014B internally
consistent, corroborated independently by node014A ("CIA-A Address
BFEr01 data bits 7-0 (A12\*)"; "CIA-B Address BFDr00 data bits 15-8
(A13\*)") and node012E's register maps. Stated plainly: **A0's
participation in the chip select rests on the rescued strings** — no
other node mentions A0. The 68000 byte-lane argument stands on its
own: odd byte = /LDS = D7-0, even = /UDS = D15-8.

**Byte accesses only** is the documented contract ("Software must use
byte accesses to these address, and no other"). **CC-1, restated on
node0151's footing:** the 8520's own data pins are *documented* high
impedance unless selected for a read — so the undriven lane is not
the 8520's mystery but the **A500 bus's** (what Gary/the bus buffers
return on a floating lane is the genuinely unsourced half).
Convention: the selected chip's lane behaves as the byte access; the
undriven lane reads `$00` — deterministic, identical to the window's
existing placeholder, and **zero new code**: `path_word_read` already
composes a word from two independently resolved byte accesses. A long
access is two word cycles touching the register twice — faithful, not
conventional. Writes: the selected chip latches its lane; the other
byte lands in the placeholder (ignored). Discharge trigger:
documented A500 bus-buffer behaviour.

## 3. Clocking: everything derives from Master Machine Time

No new clock exists (ADR-0013's authority). Three derived event
streams, all computed in `am_chipset_tick` — which gains its first
real job since R0352 deliberately left it a no-op:

| stream | derivation | source |
|---|---|---|
| **E period** | one timer decrement per **5 CCK** (E = CPU clock/10 = 2·CCK/10 = CCK/5) | node014D; F-CC1, exact (3,546,895×2/10 = 709,379 Hz — the AHRM's own PAL figure to the digit, independently corroborated by node02E1's comment block) |
| **CIA-B TOD** | one increment per **horizontal line wrap** (`hpos` wrap) | F-CC3 limb 1, verified |
| **CIA-A TOD** | one increment per **vertical frame wrap** | convention **CC-2** under H-9 limb 2: the AHRM's gloss is "VSync or line tick"; VSync is chosen. **Stated consequence:** this makes CIA-A TOD *beam-locked* (50.08 Hz PAL = 3,546,895/70,824), where a mains-derived tick would be 50.00 Hz and independent of video — the two candidates drift apart over long runs; the choice is observable, not merely a phase |

**E phase — convention CC-3:** the UM's "impossible to guarantee
phase relationship" (F-CC2) is the licence. The model fixes phase 0
at machine reset, **derived statelessly from the master clock**
(`cck` arithmetic — no counter inside the CIA, nothing to reset,
CC-3 free by construction). CC-3 is a **permanent reproducibility
convention**: no discharge trigger exists or is expected, and saying
so plainly is its §24.3 resolution path.

**Fast-path shape (named for Gate 4):** the E derivation advances
unconditionally; all timer work sits behind `if ((cra | crb) & 1)`.
Gate 4 measures the cost as a **per-CCK delta bench** (the
`bench_dispatch_cost` shape), never a suite wall-clock. The Gate 2
review's own probe put the delta at +3.5-5.5 ns/CCK (~+0.3 ms per
20 ms PAL frame) — material, not alarming.

**Tick-path infallibility (stated rule):** `enter_one_cck` advances
the clock before the chipset sees the CCK; a chipset failure would
lose that CCK irrecoverably. No new failure mode may be added to
`am_chipset_tick`'s real-work path.

Timer input modes beyond E (CNT pin, Timer-A-underflow chaining —
node0148/0149's INMODE) are decoded. CNT's idle level is an
**inference, stated as such**: node0141 documents CNT and SP as open
drain "to allow such a common bus", and an open-drain bus functions
only pulled up — so CNT idles **high** (no node states a CNT pull-up
directly). Mode by mode: INMODE=01 (CNT edges) cannot fire — no
driver, no edges. **INMODE=11 CAN fire**: node0148's "Timer B counts
Timer A underflow pulses **while CNT pin is held high**" is a level
gate and the idle level is high, so mode 11 behaves exactly as mode
10 until a CNT driver exists. The internal SDR-output→CNT loop
(node0140) is documented-but-deferred (ADR-0022 D5's list); see §6.

## 4. The 8520 semantics carried into the model — complete against the full appendix

- **Timers:** 16-bit down-counter + 16-bit latch; decrement per E;
  underflow sets the ICR bit, reloads from the latch, and stops
  (one-shot) or continues (continuous); **force load** via CR bit 4 —
  which is a **strobe**: "there is no data storage; bit 4 will always
  read back a zero and writing a 0 has no effect" (node0146/0148);
  **the high-byte write rule** (node0139): while stopped it loads the
  counter, while running only the latch; **one-shot auto-start**
  (node0137): "In one-shot mode, a write to timer-high … will
  transfer the timer latch to the counter and initiate counting
  regardless of the start bit" — the idiom Commodore's own
  node02E1 example uses. **Precedence for the overlap, stated**: a
  *running one-shot* timer is covered by both rules contradictorily;
  node0137, the more specific, governs — the write reloads the
  counter and (re)starts; node0139's "not the counter" applies to
  running *continuous* timers only; **START auto-clears on one-shot underflow as
  a register-visible observable** (node0146/0148); **toggle output
  set high whenever the timer is started, set low by RES**
  (node0136); pulse output = one E period. PB6/PB7 carry the timer
  output when PBON is set (node0131's "timer output functions",
  node0146/0148's PBON); the sources do not state the DDR
  interaction, so under CC-5 the timer output simply replaces the
  bit's read value while PBON is set.
- **Ports:** "When you READ a PR register, you read the actual
  current state of the I/O pins … regardless of whether you have set
  them to be inputs or outputs" (node0131). Output pins read their
  driven latch; input pins read the wired input level, idle-high by
  the documented passive pull-ups (node0131, node0153).
- **TOD:** 24-bit counter; **write stops the clock, the LSB write
  restarts it; a read of the MSB latches all three, the LSB read
  releases the latch** — the counter runs behind the latch
  (node013C). Alarm shares the addresses under **CRB7**; write-only;
  equality raises the ICR alarm bit. Interpretation, stated: the
  stop-on-write rule is TOD's own *time-setting* protocol ("assures
  that TOD will always start at the desired time") and does not apply
  to alarm writes (CRB7=1); reversible in three lines.
- **ICR:** five sources (TA, TB, ALARM, SP, FLAG); read-only DATA
  **cleared by the read**, releasing `/IRQ`; write-only MASK with the
  bit-7 set/clear protocol; IR = any enabled source, IR ⇒ `/IRQ` low
  (node0142). Interpretation, stated: IR is a *level* condition, so
  enabling the mask for an already-pending source asserts `/IRQ` at
  once. Bits 5-6 exist in no source list: write-ignored, read-zero.
- **Unused register bits:** "unaffected by a write and forced to 0 on
  a read" (nodes 0147/0149, verbatim). Register $B is "not used" in
  both maps: reads 0, writes ignored.
- **Reset state — transcribed from node0153 (CC-4 is deleted; the
  appendix DOES state reset values, and revision 1 was wrong):**
  "A low on the RES pin resets all internal registers. The port pins
  are set as inputs and port registers to zero (although a read of
  the ports will return all highs because of passive pull-ups). The
  timer control registers are set to zero and **the timer latches to
  all ones**. All other registers are reset to zero." Plus node0136:
  the toggle output is set low by RES. The one residue is an
  **inference, not a convention**: TOD runs at reset (node013C makes
  stopping a consequence of a time write; none has occurred).
- **Partiality rule — convention CC-5, restricted to genuine
  silences:** behaviour Appendix F genuinely does not state is
  modelled as absent, and each such silence is enumerated in ADR-0022
  D5 when met (current enumeration: **empty** — every absence so far
  proved documented, and sits on the ADR's deferral list, or is a
  named interpretation). Discharge: the MOS 8520 datasheet, if
  admitted as a source. **Documented-but-deferred behaviour is NOT
  CC-5's business** — it lives on ADR-0022 D5's deferral list with
  §24.3's three fields each (SDR shifting, SP, FLAG, CNT edges, the
  node0140 CNT-output loop, node0132's PC handshake pin).

## 5. The OVL wire: derived from the chip, one authority

CIAA PRA bit 0 is **OVL** (F-CC8). The receiving half exists:
`am_memory_set_overlay` (R0357 / ADR-0016 D4), whose header
anticipated this caller since R0355.

**Effective OVL level = the pin state of port A bit 0** (node0131's
read-the-pins rule): the latch where DDRA bit 0 is output, the
pulled-up high where it is input. At reset DDRA = 0 ⇒ OVL reads 1 ⇒
overlay asserted — **by sourced construction now** (node0153), not by
convention. Kickstart's first act (DDRA := $03, PRA bit 0 := 0) is
the historically faithful unmapping mechanism.

**Direction (resolving the review's F-3/F-4):** the CIA never calls
memory. `am_cia_write` returns its observable side effects to its
caller; `am_memory.c` — the caller and the owner of `overlay`
(ADR-0016 D4) — re-derives the effective OVL after any CIAA PRA/DDRA
write and applies it **to itself**. No `Memory → Chipset → Memory`
cycle, no back-pointer, no `memcmp` breakage.

**RESET instruction — ADR-0016 D5's obligation, discharged:**
`handle_reset` loses its direct `am_memory_set_overlay(memory, 1)`
and instead latches `am_cpu_t.reset_line` (the `stopped`-flag
pattern). `am_machine_step` consumes it: resets both CIAs (node0171:
"The 68000 RESET instruction works much like external reset or power
on"; node0153 for what RES does) and re-applies the derived OVL,
asserting the overlay with the CIA state *agreeing*. The failure mode
this kills: revision 1 left post-RESET state real hardware cannot
occupy (overlay on, CIAA saying "off"), where the next PRA/DDRA write
would silently drop the ROM mid-boot — the exact Kickstart
`coldreboot` path node0171 documents.

**Power-on ordering, written down:** `am_machine_reset` resets the
chipset before memory; `am_memory_reset` asserts `overlay = 1` on its
own authority (ADR-0016 D4). The two agree by sourced construction.
The CPU-only bench posture has no peripherals: RESET's peripheral
half does not exist there — the same disclosed-bypass note that
covers the harnesses' direct `am_memory_set_overlay(mem, 0)` calls.

`/LED` (PRA bit 1) is carried as port state, observable, driving
nothing yet. The audio-filter side of /LED is Paula's business.

## 6. What this release deliberately does NOT do

- **No INTENA/INTREQ, no IPL contribution.** `/IRQ` is computed and
  observable; nothing consumes it yet. The successor scope is **two
  releases** (each one source, one subsystem): **interrupt
  integration** (INTREQ/INTENA per F-CC12, PORTS/EXTER, IPL
  derivation replacing R0353's interface state — AHRM ch. 7 +
  node0164/node0036), then **E-synchronized bus access** (H-M4 +
  H-6's residual per-phase VPA table — Figure 10-6).
- **CIA pages stay UNCONDITIONED** until the E-sync release — see §8:
  from this release forward that is a live, disclosed fidelity debt,
  no longer free.
- **No keyboard, no disk, no serial.** SDR stores and reads back; no
  shifting is modelled. **Reachability, stated:** of ICR's five
  sources TA/TB/ALARM are reachable; **SP and FLAG ship structurally
  present and unreachable** (no shift clock, no FLAG driver),
  validated by state injection only; their trigger is SDR shifting
  (keyboard/serial work) and the disk/parallel wiring. CNT-clocked
  timer modes: edge mode cannot fire, mode 11 fires as mode 10 (§3).
  This is a coherent, named deferral (ADR-0022 D5's list), not
  machinery pretending to work — and not CC-5, which is reserved for
  genuine silences.

## 7. Validation strategy (Gate 3/4 shape)

Register-level acceptance suites per functional block (ports+OVL;
timers — the latch-reload rule's three cases, one-shot auto-start,
START auto-clear, toggle/pulse rules; TOD latch/stop/start discipline
and alarm; ICR set/clear and read-clears; reset state per node0153),
each asserting against the verbatim rules; a decode suite asserting
the documented don't-cares, wrong-parity bytes, and CC-1; determinism
(two identical runs, byte-identical CIA state); the RESET-instruction
re-route (post-RESET: CIAs at node0153's state, overlay asserted,
states agreeing); and the whole-machine suites unchanged except the
one named casualty: `test_memory_map.c:715`'s RESET-overlay test,
which moves to machine level (the four placeholder assertions at
lines 116/121/326-329/561 run on bench memories with no chipset
attached and keep the placeholder by Decision 3's stated posture).
**Two-behaviour coverage obligation:** the CIA map rows behave
differently attached vs unattached; the existing one-probe-per-row
suite covers only the unattached half, so the implementing release
adds the attached-machine probes. Structural guard:
`check_bus_discipline.sh` extended to every participant translation
unit (`am_cia.c` today escapes its file-scoped grep).

**No oracle covers the 8520** (the corpus is CPU-only; MCL68 never
touches the CIA windows): stated per R0402 S-6's precedent — the
acceptance evidence is purpose-built tests against the quoted sources.

## 8. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Timer decrement | cycle-accurate in machine time | exact on F-CC1 |
| TOD increment | event-accurate | line wrap verified; frame wrap = CC-2 |
| Register access timing | **functional accuracy** (the register responds correctly; its bus timing is a §24.3 debt, disclosed — "not modelled" is not a §17.6 class) | UNCONDITIONED access = 2 CCK vs the real E-synchronized VPA cycle (up to an E period of wait + the cycle). **Impact:** CIA-polling code runs measurably fast in machine time; and the interrupt-integration release, landing first, will carry acceptance timings the E-sync release then invalidates — accepted consciously for the one-source-per-release cut. **Repaid by:** the E-sync release (H-M4). |

## 9. Const-contract note for the wiring release

`am_memory.h`'s stated contract ("`const am_memory_t *` promises THE
STORAGE IS NOT MODIFIED") stops fully describing CIA-window reads:
reading ICR clears it; reading TOD MSB latches (node0142/013C). The
wiring release restates the contract: device windows may carry
documented read side effects; the storage promise stands.
