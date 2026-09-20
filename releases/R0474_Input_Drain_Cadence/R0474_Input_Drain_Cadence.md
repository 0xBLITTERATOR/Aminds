# R0474 — The Pi loses received bytes silently when the mouse moves

**OPENED 2026-09-20** under Manifest §28.3, by the session's own decision, out
of **R0471/R0473's Gate 4 board half** — the same route that opened R0465,
R0466 and R0467 out of earlier sittings. Owner: **Platform Input**.

## The finding

**229 bytes were lost during a 215-second sitting, and nothing in the machine
knows it.** The evidence is Francesco's own capture, read in
`releases/R0473_Pointing_Firmware/docs/gate4_result.md` §2:

- `seq_gaps / bad_frame` is **1.00 exactly** — one gap per rejected frame,
  which is a single byte lost inside a frame followed by an immediate resync,
  not line noise;
- the losses arrive in **two bursts** and the counter is then **flat for the
  last 95 seconds** — they track mouse *activity*, not time;
- idle traffic is ~12.5 bytes per field drain and moving traffic ~37, against a
  PL011 receive FIFO far shallower than that, drained **once per field**.

## Two defects, and the release is one because the second is the first's proof

**1. THE LOSS HAS NO INSTRUMENT.** `uart0_getc_nb` (`src/hal/rpi4/uart0.c:128`)
reads only the FR register's RXFE flag and **never the overrun bit**. A dropped
byte is invisible; `bad_frame` is its downstream shadow, and a shadow cannot
tell an overrun from a bad cable. This is the shape R0469 was opened to remove
elsewhere: a condition that is real, consequential, and unobservable.

**2. THE DRAIN CADENCE IS BELOW THE TRAFFIC.** `kbd_input_poll()` has exactly
one call site (`main.c:1620`, inside `ks_field`), so UART0 is drained **50.08
times a second** — chosen in R0470 for a keyboard, where it was ample, and never
revisited when the same wire gained a device that talks 125 times a second.

They ship together because **the counter is how the fix is proved**. Raising the
cadence without an overrun counter would leave us asserting that the loss
stopped; with it, the claim is measured.

## What this release must not break

**The drain costs CPU on the guest's critical path**, and this project has
already paid for that once: **R0467** exists because a per-CCK drive tick cost
the audio its margin. So a finer cadence is not free, and **RTF-3 ≥ 1.15× is a
gate, not a nicety** (Francesco's §4.5.1 decision). Gate 4 owes the measurement
on the shipping image.

## Status

**OPEN. GATE 1 CLOSED 2026-09-20** (`specs/input_drain_cadence.md`) — and it
needs **no new public seam**: the guest loop already calls a `drain` callback
every `DRAIN_EVERY` = 32 steps (~28,300/s, ~566 per field against one today),
`main.c` already owns what it binds there, so the change is a local
composition of two callbacks it already passes. §6.3 is not engaged.
**GATE 3 DONE 2026-09-20.**

**The evidence, predicted before it was measured.** Host `verify` **rc=0,
29 485 `[PASS]`, 0 `[FAIL]`** — up from 29 485's predecessor 29 476 by
**exactly the 9** the new guard prints, stated before the run and matched
after. The **cross image builds rc=0** (`kernel8.img` 884 468 bytes) and the
cross `verify` is **rc=0, 40 `[PASS]`, 0 `[FAIL]`** — that is **E9, run and
not assumed**, which is the criterion R0471 recorded and never executed.
`check_uart_overrun.sh` passes and is **shown to bite on five mutations**, one
per clause, each verified to have changed the file before its failure was
credited, with the tree restored byte-identical afterwards. The two existing
guards pass unchanged: **no guard was relaxed**.

**One defect of my own, caught by the instrument rather than by review.** The
first `verify` run stopped mid-chain with `/bin/sh: Syntax error: Unterminated
quoted string` — an **apostrophe** in the echo line I added to `CMakeLists.txt`
(*"the traffic's rate"*) broke the shell command CMake generates. It reported
**rc=2 with zero `[FAIL]` lines and a PASS count 1 152 short**, which is the
signature of a chain that *stopped* rather than one that failed — and reading
that difference is what found it in one step.

**GATE 4, FIRST SITTING 2026-09-20: E10 PASSES, E11 DOES NOT**
(`docs/gate4_sitting1.md`). **E10 with a 2.9× margin** — RTF-3 **3.33×**,
`ratio=100`, every audio counter zero — so the 566× finer drain cost no
measurable margin. *(The 3.33× against the previous sitting's 3.19× is R0460's
image variance, not a gain from this release: branch mispredicts 0.26 % against
0.71 %, boot at 32 °C against 48 °C.)*

**E11 did not pass — and the way it failed named its own second cause.** The
counter reached 28 over 340 s, and at **every sample**
`uart_rx_overruns == kbd_bad_frame == kbd_seq_gaps`, a 1:1:1 correspondence
across 68 lines: **the loss IS overrun**, which was a hypothesis and is now a
measured fact. The residue rose by **exactly +1 every 5 s** — one per status
line, 24 lines, +24. The line is **305 characters on a polled UART = 26.5 ms**
of spinning, in which **16.5 bytes** arrive against a **16-deep** FIFO, and the
transmit wait hook fed the audio while **nothing drained the input**.

**Repaired:** R0453's rule was *every core wait feeds the PWM FIFO*; its
symmetric half is now present — **every core wait drains the UART** — on all
three hooks the HAL owns. The status line is not the worst case: any wait above
**25.6 ms** overflows at this rate, and **R0466 exists for a 5.78-second
write-back**.

**What the sitting does NOT show:** whether the motion case is fixed. Case B
asked for 30 s of hard movement and the capture carries **no motion-correlated
bursts at all**, only the per-line ticks. The burst pattern is absent, which is
consistent with the cadence fix — but absence under motion is **not
demonstrated**, because motion is not evidenced. **The re-run needs case B
actually exercised.**

**What remains is Francesco's:** **E10**, RTF-3 ≥ 1.15× on the shipping image,
and **E11**, a hard mouse movement with `uart_rx_overruns` reading zero — or
saying by how much it does not.

**GATE 0 COMPLETE 2026-09-20** (`docs/research_gate0.md`), and it made
the release smaller: **the overrun flag is already being read and thrown away.**
`uart0_getc_nb` does `MMIO32(UART0_DR) & 0xFFu`, and the datasheet's Table 173
puts **OE at bit 11 of that very register** — *"set to 1 if data is received and
the receive FIFO is already full"*. No new register read, no interrupt, no poll:
the driver must stop discarding a value it already holds.

**No ADR is expected** — this changes neither a contract nor a guest-observable
behaviour; it makes the platform receive what is already being sent, and counts
what it drops. If Gate 0 finds otherwise it says so and stops.

## The questions Gate 0 owes

1. ~~The PL011 receive FIFO's true depth~~ — **the question is WITHDRAWN at
   Gate 0.** The datasheet was fetched (its sha256 matches the copy R0440
   recorded) and chapter 11 states a depth only for the *disabled* case. It is
   not sourceable — and it is not needed: with OE counted, the machine reports
   the condition directly instead of us inferring it from a computed margin.
   **A measured fact replaces an arithmetic estimate**, which is the better
   trade even when the estimate is right.
2. **Where the finer drain goes.** Candidates, none yet chosen: more than one
   call per field inside `ks_field`; the display's per-line hook (rejected on
   sight as layering — the framebuffer sink is not the input path); or the
   guest loop at a bounded CCK interval. Whatever is chosen must survive
   `check_input_integration.sh`, whose clause 2 pins `ks_field`'s order.
3. **What the overrun counter is called and where it prints**, so it reaches
   the Kickstart status line beside `kbd_bad_sync` — the line Francesco
   actually reads at the bench.
4. **Whether the firmware should also send less.** The 8 ms floor is ratified
   (A1.2(16)) and exists so the Pi's recovery has samples when nothing moves;
   it is not this release's to change without an amendment. But DX and DY as
   two packets per report is a contract shape worth naming as a cost.

## What is Francesco's

**Acceptance on the board:** a sitting in which the mouse is moved hard and the
new counter stays at zero — and, if it does not, says by how much.

---

## FROZEN — Gate 5, 2026-09-20

**Definition of Done (§32), item by item.**

*Functional (§32.1):* **the Pi receives every byte the RP2040 sends, and can
prove it.** Third sitting, `docs/gate4_sitting3.md`: **21,839 packets accepted
with `bad_sync`, `bad_frame`, `seq_gaps` and `uart_rx_overruns` all at zero**,
including 30 continuous seconds at ~370 packets/s — three times the idle floor,
which is the firmware's moving-mouse rate. The same condition lost **229 bytes**
before this release.

*Technical (§32.2):* host `verify` **rc=0, 29 492 `[PASS]`, 0 `[FAIL]`**; cross
build **rc=0**, `kernel8.img` 884 596 bytes; cross `verify` **rc=0, 40
`[PASS]`, 0 `[FAIL]`**; RP2040 image **rc=0**. Three edits to the driver and
one to the bridge; **no public seam moved** and **no guard was relaxed** — one
guard clause was made *stronger*, checking an intent where it had checked a
name.

*Validation (§32.3):* `check_uart_overrun.sh`, seven clauses, **shown to bite
on seven mutations**, each verified to have changed the file before its failure
was credited. `test_input_bridge` asserts the packet counter on the host — 50
frames give 50, a fresh bridge has accepted nothing, and a corrupt frame counts
as a bad frame and not as an accepted one. **Bare-metal validation performed by
Francesco across three sittings**, accepted at the third.

*Documentation (§32.4):* the Gate 0 record with its datasheet extract
(`docs/sources/`, sha256 matched against R0440's own copy), the Gate 1
specification, three sitting records, the bench plan, and R-DR1–R-DR3 each with
an owner and a trigger. **No ADR** — nothing here changed a contract or a
guest-observable behaviour.

**What this freeze records against itself.**

1. **My own acceptance criterion was ambiguous, and it took two sittings to
   notice.** E11 said *"the counter stays at zero"* — and every counter the
   bridge kept was an **error** counter, so a perfect link and a disconnected
   one printed identically. **That is the R0470 trap, rebuilt inside the
   release that existed to remove it.** `kbd_packets` is the repair, and it
   turned out to do more than disambiguate: the packet **rate** distinguishes a
   moving mouse from a still one, so the capture now says what the operator was
   doing.
2. **The first Gate 4 did not pass**, and the release went back to its
   specification rather than being argued into acceptance — R0454's precedent.
3. **Two defects were caught by tools rather than review**: `hal_wait_cb`
   defined inside `#ifdef AMINDS_KICKSTART` while its bindings sat outside, and
   a guard pinning a literal name as a proxy for its own stated intent.
