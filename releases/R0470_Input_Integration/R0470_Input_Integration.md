# R0470 — Input integration: the keystroke reaches the guest

**OPENED 2026-09-18** under Manifest §28.3, by the session's own decision after
R0469's freeze. Owner: the **Platform Input** track.

**This is R-e**, the last brief of `docs/adr/release_plan_input.md`, and it is
opened because the record names it, not because the session chose it.
`src/hal/rpi4/main.c:2846-2856` says so in as many words: the R0422 stage on the
board is *"a VALIDATION HARNESS, not the machine wiring: binding the keyboard
into a RUNNING Amiga (the poll site, the event boundary) is **R-e** and is
deliberately NOT done here."*

## The finding, verified rather than inherited

**No shipped image contains a path by which a keystroke can reach the guest.**
Two independent gaps, each read from the source tonight:

1. **The model is never bound.** `am_kbd_bind(m, cia)` — which is the whole of
   the delivery, since it sets `m->cia` — appears nowhere in `src/` outside its
   own definition (`src/machine/am_kbd_model.c:343`). `main.c` declares
   `g_kbd_model` (`:1462`), initialises it (`:2872`), posts events and resets
   into it (`:1495`, `:1503`) — and **never binds it**. A keystroke is decoded,
   framed, validated, posted into the model, and stops there.
2. **The other ingest path is dead code.** `kbd_input_init(model)`
   (`src/hal/rpi4/kbd_input.c:54`) is the only thing that sets that file's
   `g_model`, and it is **called from nowhere in `src/`**. So `sink_event`'s
   `g_model` stays NULL and its `am_kbd_post_event` never runs in a shipped
   image.

And the only live ingest — the R0422 stage — sits at the end of `kernel_main`
and is followed by `"[BOOT] done. Halting."`, so it never coexists with a guest
run at all.

**The machine side is ready and waiting**, which is what makes this wiring and
not new behaviour: CIA-A is a real member of the shipped machine
(`include/aminds/am_chipset.h:2334`), and it is initialised (`am_chipset.c:334`),
reset (`:1000`) and **ticked** (`:9711`, `:9722`). The keyboard model's own
`am_kbd_model_tick` drives it directly when bound —
`am_cia_serial_input(m->cia, …)`, then `sp_pending`/`current_sdr` — so *bind +
tick* is a delivery, not a gesture.

## What this release owes

Straight from R-e's brief, which binds this release's scope:

- **Scope IN:** integration glue + the end-to-end validation plan.
  **OUT:** new behaviour — everything is specified and unit-verified upstream
  (ADR-0034, R0419–R0424).
- **Gate 0** answers one real question and must not skip it: **where the poll
  site and the event boundary go.** The guest loop (`src/hal/rpi4/guest.c`)
  offers at least three candidates — the per-field `on_field` hook, the
  `steps % DRAIN_EVERY` cadence, and a site of its own — and they are not
  equivalent. `DRAIN_EVERY` is **32 steps and is declared for the audio drain
  under ADR-0056 D7's polled fallback**, so borrowing it would attach the
  keyboard to a cadence chosen for another purpose; that must be argued, not
  inherited.
- **A second question Gate 0 owes:** `am_kbd_model_tick(m, us)` takes
  microseconds, and the guest loop's natural quantities are colour clocks and
  `timer_now()`. Which clock feeds the model, and what happens when the machine
  runs faster or slower than real time, is a fidelity question and not a
  plumbing one.
- **The bar:** a guest that reads keystrokes on real hardware — *USB keyboard →
  RP2040 → UART → RPi4 → Aminds → guest*. **Acceptance is Francesco's alone**,
  and the brief is explicit about what the agent does: *"the agent produces the
  validation plan and captures template, and **stops**."*
- **No ADR is expected.** CIA-A is reachable from the HAL by the idiom `main.c`
  already uses for `g_machine.memory`, `.cpu` and `.timing`, so no public
  surface is added. If Gate 0 finds otherwise it goes to Francesco before any
  code is written.

## Status

**FROZEN 2026-09-19 (Gate 5 — see the freeze block at the end). Gate 0 COMPLETE 2026-09-18** (`docs/research_gate0.md`). **Gate 1 CLOSED 2026-09-18** (`specs/input_integration.md`). **Next: Gate 3.**

**One file changes: `main.c`.** The binding joins `ks_on_start` in ADR-0034 D9's
normative order — init, **then** bind with `&g_machine.chipset.cia_a`, then
`kbd_input_init`, with **nothing between the init and the bind**, because init
zeroes `m->cia` by design and the test helper records two Gate 2 repairs that
were verified on a path no caller had when that order was broken. And a new local
`ks_field` calls `gov_field_paced` **first and complete** — the governor arms an
instrument and measures a deadline under ADR-0056 A3.5, so nothing may sit inside
it — then polls and ticks. **Exactly one call site moves**, `main.c:2309`; the
other four `gov_field_paced` sites are untouched.

**The tick value is derived, not rounded:** `AM_TIMING_CCK_PER_FRAME_PAL /
AM_TIMING_CCK_HZ_PAL` = 70824 / 3546895 = **19 967 µs**. *(Gate 0's prose said
"20 ms" and "7× finer"; the derived figures are 19.967 ms and **7.16×**, and the
specification uses the derived ones.)* It is **Amiga** time, not host time —
I-KB1 — because a machine at 3.3× real speed would otherwise hand the guest
keystrokes faster than a real keyboard can send them.

**Eight acceptance criteria, all on instruments that exist.** `main.c`,
`guest.c` and `kbd_input.c` are compiled in the **cross target only**
(`src/hal/rpi4/CMakeLists.txt:372`, `:397`), so no host test can execute this
path — R0469 learned that the expensive way, its Gate 1 naming a host run that
could not exist and its Gate 3 halting. C1–C4 are therefore a comment-blind
structural guard, C5 requires **every clause of it shown to bite**, C6–C7 are
`verify` and the cross build, and C8 is the validation plan and captures
template. **C5 is the one that keeps this honest:** a guard that cannot fail is a
false criterion, not a weak one.

**Acceptance of the release is Francesco's alone** — *USB keyboard → RP2040 →
UART → RPi4 → Aminds → a guest that reads keystrokes* — and **the agent stops at
C8**, as R-e's brief instructs.

> **STATUS AS OF 2026-09-18, after four sittings: ACCEPTED.** Francesco typed a
> full sentence at the Kickstart `1>` prompt and AmigaDOS answered it
> (photograph; `## Gate 4, fourth sitting` below). C1–C8 were discharged at
> Gate 3; **the end-to-end acceptance is not one of them** — it is the thing
> only the board can produce, and it is now produced. The three sittings before
> it were costed by a false row in this release's own validation plan, corrected
> in place there and explained in the fourth sitting's section. **One item is
> registered and is not this release's to fix: R-KB3**, the `/KBRST` line that
> the model asserts and nobody reads.

## Gate 3 — DONE 2026-09-18, and the agent has stopped

`docs/gate3.md`. One source file, one new header, one guard, one `verify` entry;
`guest.c` untouched.

**All eight criteria measured.** C1–C4: the guard passes its seven clauses.
**C5: six mutations, six bites**, one per clause, each verified to have actually
changed the file before its result counted. **C6:** host `verify` **rc=0,
29,384 `[PASS]`, 0 `[FAIL]`** — eight more than before, exactly the guard's own
`[PASS]` count, so the arithmetic shows it is *running* and not merely wired.
**C7:** the cross image builds, `kernel8.img` produced. **C8:**
`host/validation_report.md`.

**Two deviations the specification did not foresee, recorded rather than slipped
in.** `kbd_input.h` **did not exist** — the driver has shipped headerless since
R0422, alone among this directory's units, because nothing called it; this
release creates it. And `g_kbd_model`'s declaration **had to move** above both
conditionals: the binding and the tick live inside `#ifdef AMINDS_KICKSTART`,
which closes before the old declaration, so the file would not have compiled —
and only the model moves, since the smoke stage is still the only user of
`g_kbd_bridge` and `g_events`.

**And two defects in the guard itself**, which failed twice on a healthy tree
where the code was right and the clause was wrong: a line-range count that
counted what the comment-stripper left behind, and a pattern that required
`gov_field_paced` alone on its line where one call site carries its next
argument beside it. Both repaired in the guard and recorded, because **a guard
that fails on a healthy tree is a guard that gets relaxed** — R0467's Gate 2
condition C4 made exactly that point.

**R-KB1 stands, and it is the honest limit:** this wires the path, it does not
prove the wire. Nothing host-side can execute it, so every piece of evidence
here is structural. **Next: Gate 4 — Francesco's alone.**

## Gate 4, first sitting — NO CHARACTERS, AND NO WAY TO KNOW WHY

`docs/gate4_sitting1.md`, capture `docs/gate4/uart_sitting1_r0470-kbd.txt`.
Francesco typed and nothing appeared. He asked whether he had miswired it.
**The honest answer is that the sitting cannot tell — and that is a defect in
the plan I wrote, not in his cabling.**

**Most of the chain was proved.** The prepared diskette reached a live `1>`
prompt on the board, settling the question he had raised beforehand. R0469's
`dsk_overflows=0 dsk_underruns=0` appear on every status line — **their first
board sighting**, eleven hours after that release froze. The machine ran 130 s
at `ratio=100` with no throttling.

**What could not be proved is which side of the wire the silence is on.** The
bridge's counters existed and were printed by **nothing**: the only code that
prints them is the R0422 stage at the end of `kernel_main`, which a Kickstart
run never reaches. The plan's outcome table then told him to read `events=`, a
counter this image never emits — and I had written, two sections earlier, that
the stage is unreachable here, and built the diagnosis on it anyway.

**Repaired the same morning.** `ks_on_status` now prints `kbd_present`,
`kbd_bad_sync`, `kbd_bad_frame` and `kbd_seq_gaps` through **`kbd_input_bridge()`**
— the bridge the poll actually feeds, not the R0422 stage's, which would have
given four fields that are zero by construction. `bad_version` is left out
because ADR-0034 records that it can never move in v1.

**A third claim of mine withdrawn:** the header I created at Gate 3 declared two
functions because those were the two `main.c` needed; `kbd_input.c` had exposed
`kbd_input_bridge()` all along. Same family as the rest — a claim about a file
made without reading it.

**Evidence:** cross build rc=0; host `verify` **29,386 / 0**, two more than
before and exactly the two clauses added; the guard at ten clauses, all passing,
with the two new ones **shown to bite 2/2**; the second image **`r0470-kbd2`**,
verified in the ELF and renamed so it cannot be confused with the first
sitting's capture.

**Next: Gate 4, second sitting — Francesco's alone**, and it now answers in its
first five seconds: all four counters still at zero means the wire; `kbd_bad_sync`
climbing means a live wire wrongly configured; `kbd_present=true` with a blank
screen means the defect is mine.

## Gate 4, second sitting — THE DIAGNOSTIC WORKED: the Pi is hearing itself

`docs/gate4_sitting2.md`, capture `docs/gate4/uart_sitting2_r0470-kbd2.txt`.
Still no characters — **and the counters named the cause in five seconds**,
which is what they were added for.

`kbd_present=false`, `kbd_seq_gaps=0`, `kbd_bad_frame=1` frozen — and
**`kbd_bad_sync` climbing from 298 to 5,257, at the same rate whether or not he
typed.** A keyboard is silent when nobody types; this stream was not. Measured
against the Pi's own output rather than guessed: **one status line is 281 bytes**
and `bad_sync` rises by a mean of **275.5 per five-second window**, with several
intervals reading exactly 280 and the 269–280 spread matching that line's own
field widths.

**GPIO14 (TXD) is reaching GPIO15 (RXD).** The console log is being fed back
into the packet bridge, which rejects it correctly as unframed — almost certainly
the USB-serial adapter capturing that very log. The console and the keyboard
cannot share the receive pin.

**What this proves:** the UART receive path, the per-frame poll this release
installs, and the bridge's framing and rejection accounting all work on hardware.
**What it leaves untested, honestly:** everything after a *valid* packet — the
model, the binding, the CIA serial clocking — because not one valid packet has
ever arrived. The release is neither accepted nor refuted by this sitting.

**The fix is the wire, not the software**, and it is now in the validation plan's
§1.2 so a third sitting cannot repeat it. **Next: a third sitting — Francesco's
alone.**

*(Read forward, 2026-09-18: the wire diagnosis above was right and the fix
worked — the echo stopped. What this section could not know is that the
counters it relies on cannot distinguish a dead link from a live one; see the
fourth sitting. The release was **accepted** at the fourth.)*

**The poll site: a local `ks_field` composed in `main.c`, passed only to the
Kickstart run.** Every seam `guest_run_kickstart` offers is already occupied —
`on_field` by `gov_field_paced`, `drain` by `audio_drain_cb` at 32 steps,
`on_status` at 5 s (three orders too coarse), `on_start` one-time. Three
candidates were weighed and two rejected with reasons: taking `on_field`
outright would displace the governor and its A3.5 field-lead instrument;
chaining *inside* `gov_field_paced` would put HAL input work inside another
release's ratified instrument; adding a parameter to `guest_run_kickstart` would
be a §6.3 surface change **for something a local composition does just as well**.
`gov_field_paced` is a `static` function of `main.c` passed by pointer to five
run calls, so a local `ks_field` that calls it and then polls, passed **only** at
`main.c:2309`, leaves `guest.c` untouched and the other four call sites intact.

**The binding goes in `ks_on_start`**, the hook that already does the run's
one-time work, in ADR-0034 D9's normative order: `am_kbd_model_init` →
`am_kbd_bind(&g_kbd_model, &g_machine.chipset.cia_a)` → `kbd_input_init(...)`,
with nothing between — the test helper records that earlier revisions slipped
`am_kbd_model_reset` in there and verified two Gate 2 repairs on a path no caller
has.

**The clock: the guest's own field boundary, 20 ms.** Coarse next to the host
oracle's 10 µs, and it cannot cost a byte or a pulse — ADR-0034 **D9.7** moved
the handshake to a **latch owned by the CIA** (`am_cia_t.sp_pulse`, set at the
SPMODE write, taken through `am_cia_sp_pulse_take`) precisely because sampling
across ticks lost pulses and deadlocked SYNC. What granularity bounds is the
model's only time constant, the **143 ms** resync, and 20 ms is **7× finer**.
Feeding Amiga time rather than `timer_now()` is deliberate: a machine at 3.3×
real speed would otherwise hand the guest keystrokes faster than a real keyboard
can send them. Registered at Gate 1 as **I-KB1**.

**A hazard raised and then disproved rather than left hanging:** `uart0_getc_nb`
inside a live guest run does **not** re-enter the audio drain — the wait hook is
on the **transmit** path only (`uart0.c:100-110`), and the read is pure receive.

**No ADR is needed**: no public surface, no ratified text, no machine behaviour —
the release follows ADR-0034's decisions rather than revisiting them.

## Gate 4, third sitting — THE ECHO IS GONE, AND THE RECEIVE PIN IS NOW SILENT

**2026-09-18**, image `r0470-kbd2`, prepared diskette (`docs/gate4_sitting3.md`,
capture `docs/gate4/uart_sitting3_r0470-kbd2.txt`). **No characters — and for
the first time all four counters are flat at zero** across 28 status lines,
t=5s to t=140s: `kbd_present=false kbd_bad_sync=0 kbd_bad_frame=0
kbd_seq_gaps=0`.

**That is a different failure from sitting 2, and the difference is the
result.** Sitting 2 climbed ~280 per five-second window because the Pi was
hearing its own 281-byte status lines; taking the console adapter's TX off
GPIO15 stopped that stream dead. **Zero is a stronger reading than it looks:**
a floating input normally collects noise that frames as garbage and counts as
`bad_sync`, so exactly zero over 140 seconds means the line sat **idle-high and
quiet** — connected to nothing, or to a transmitter that is not transmitting.

**Two causes excluded by evidence rather than assertion.** The loaded
diskette's hash `556d722ccd41a2dd…` matches the prepared `/tmp/wb13_kbd.adf`
and differs from the original (`921ccb7e…`), so the `1>` prompt was there and
*"nowhere to type"* is not the explanation. And the Pi's receive path is known
good: it framed and rejected 5,257 bytes in sitting 2, with no code change
since. The machine was healthy throughout — R0374 and R0375 PASS at 3.32×,
`ratio=100` for 140 s, no throttling, audio `underruns=0`.

**Three candidates remain, and none needs the board to separate them:** the
RP2040 not transmitting (unpowered, firmware not running, or the keyboard never
enumerated — it is a USB *host* and must supply the keyboard's 5 V); the wire
not reaching GPIO15; or grounds not common. **The next test is a desk test:**
RP2040 TX → the console adapter's RX, grounds common, 115200 8N1, watching the
PC while typing. Bytes appear → the fault is the wire or the ground. Nothing
appears → the fault is upstream of the wire entirely.

**One figure checked and dismissed rather than left hanging:** this run's
`lead_min5_us=-17778` looked extreme against the single value a partial sweep
returned (`-8535`). A full-repository sweep shows the record already holds
`-57770`, `-54151`, `-19694`, `-12206` and `-10242`, so **-17778 is mid-range
and not a finding** — it belongs to the over-full paced start row that already
owns it, with its own owner and trigger.

**R-KB1 stands, and the release is neither accepted nor refuted.** Not one
valid packet has ever reached the bridge, so the model, the binding to CIA-A
and the serial clocking into the guest remain unexercised.

> *(Read forward, 2026-09-18 — and this paragraph's premise was wrong.* **"Not
> one valid packet has ever reached the bridge" did not follow from the
> evidence.** *The four counters at `false/0/0/0` are also the signature of a
> keyboard that works, plugged in before power-on: `present` is set only by a
> STATUS attached emitted at USB mount time, and keystrokes never consult it.
> This sitting may well have been working. The fourth sitting settled it —
> **accepted** — and R-KB1 is discharged there.)* What three sittings
have proved cumulatively: the prepared diskette boots to a live CLI
(photographed); the UART receive path, this release's per-frame poll and the
bridge's framing and rejection accounting all work; and the diagnostic added
after sitting 1 has now earned its cost twice — it said the wire was live and
wrong, then that it is quiet.

## Gate 4, fourth sitting — ACCEPTED: the keystroke reaches the guest

**2026-09-18**, image `r0470-kbd2`, prepared diskette. **Francesco's
photograph shows a full sentence typed at the Kickstart `1>` prompt, with
AmigaDOS answering `Unknown command Ciao`.** That is the whole chain — USB →
RP2040 → UART → bridge → model → CIA-A → Kickstart — and it is the acceptance
this release's validation plan names as his alone to produce. **R0470 is
ACCEPTED.**

**The link is clean.** Over a 525-second run every status line reads
`kbd_bad_sync=0 kbd_bad_frame=0 kbd_seq_gaps=0`, with `ratio=100`, no
throttling, and R0469's `dsk_overflows=0 dsk_underruns=0` throughout.

### The diagnostic defect that cost three sittings, and it was mine

The validation plan's outcome table said that all four counters at
`false/0/0/0` mean *"no byte ever reached the Pi — check the cabling"*.
**That is false, and it is the most expensive error of this milestone.**

`present` is set **only** by a STATUS attached packet, and the RP2040 emits
that at **USB mount time** — when the Pico enumerates the keyboard, typically
long before the Pi has booted and begun polling. A keyboard already plugged in
at power-on therefore never produces one the Pi can see. Meanwhile
`bad_sync`/`bad_frame`/`seq_gaps` sit at zero **because the link is clean**.
And keystrokes work regardless: `am_input_bridge.c`'s MAKE and BREAK branches
call `held_set` and `emit_event` **without consulting `present`**, which is
written at `:95`/`:100` and **never read as a gate** in the bridge, the driver
or the model.

**Proved on the board the same day:** unplugging and replugging with the Pi
running flipped `kbd_present` from false at t=490s to **true at t=495s**, every
other counter still zero. **So sitting 3 was very possibly already working**,
and this release's own plan told Francesco it was a dead wire. The row is
corrected in place in `host/validation_report.md`.

### Ctrl-Amiga-Amiga: the packet arrives, and nothing is listening

Francesco pressed the combo — **Ctrl + left Windows + Menu**, the only form
this keyboard can produce, since it has no right GUI key and R0424 gave the
Menu key the Right Amiga position. **The keyboard kept working and the machine
did not reset.** That is the benign branch, and it is **not** a defect of this
release:

- the RP2040 emits one RESET packet (R0422's report, verified 2026-09-03);
- the bridge routes it through `on_reset` into the model, never as an SDR byte;
- `am_kbd_post_reset` raises `reset_asserted`, the `/KBRST` line;
- **and nobody reads it.** A sweep of `src/` and `include/` finds
  `reset_asserted` written at `am_kbd_model.c:423`, read by its own accessor at
  `:600`, declared in the header — and consumed **only by two host tests**.
- **The other end is open too:** `am_kbd_model_reset`, the *machine finished
  /KBRST* entry, has **no caller in `src/`** either.

The keyboard continuing to work afterwards is the model behaving correctly:
`post_reset` clears the queue and the in-flight byte (CC-40) and recovers.

**Why this is not R0470's defect.** R0422's own report states the boundary:
*"Binding the keyboard into a running Amiga — the poll site and the event
boundary — remains R-e."* R0470 is R-e, and it wired **bind + tick for
keystrokes**. `/KBRST` is a separate line, and ADR-0034 D3.6 decides only that
*"R-b implements the event and the line"* — it assigns nobody to consume it.
The gap falls between the two and had **no name in the record** until now; it
is registered as **R-KB3** in the milestone state file, owner Francesco.

## FROZEN — Gate 5, 2026-09-19

**Definition of Done (§32), item by item.**

*Functional (§32.1):* the keystroke reaches the guest. Francesco typed a full
sentence at the Kickstart `1>` prompt and AmigaDOS answered it — USB → RP2040 →
UART → bridge → model → CIA-A → Kickstart, photographed. That is the capability
this release defined and the one only the board could demonstrate.

*Technical (§32.2):* host `verify` **rc=0, 29,386 `[PASS]`, 0 `[FAIL]`** on a
clean configure — **the same count Gate 3 recorded**, which is itself the check
that nothing has drifted into the suite since. The cross image **still builds,
rc=0**; `kernel8.img` keeps its 07:22 timestamp because nothing needed
rebuilding, the tree being unchanged since it was produced. One file changed in
this release, `main.c`, plus one header the driver had shipped without since
R0422; `guest.c` was never touched, as Gate 0 required.

*Validation (§32.3):* host-side automated validation green, and **bare-metal
target validation performed by Francesco** across four sittings, accepted at
the fourth. The structural guard carries clauses C1–C5 and was **shown to bite
on six mutations, one per clause**, with two further clauses and two further
bites added after the first sitting. R0469's `dsk_overflows`/`dsk_underruns`
had their first board sighting in the same runs.

*Documentation (§32.4):* this document, `docs/research_gate0.md`,
`specs/input_integration.md`, the four sitting records, the captures in
`docs/gate4/`, and every residual carrying an owner and a trigger. **No ADR was
needed** — no public surface, no ratified text, no machine behaviour — so there
is no Gate 2 history to move out and no `adr_history.md` exists.

**The residuals, dispositioned.**

| id | disposition |
|---|---|
| **R-KB1** | **DISCHARGED.** It disclaimed that the release wires the path without proving the wire. The fourth sitting proved it. |
| **R-KB2** | **STANDS, unchanged.** The R0422 bring-up stage still runs at the end of `kernel_main` with its own unbound model; this release did not touch it and never claimed to. |
| **I-KB1** | **STANDS.** The model is ticked with Amiga time, not host time, so keystroke pacing does not scale with the 3.32× speed. |
| **I-KB2** | **STANDS.** The poll runs once per field, so a keystroke is seen at most 19.967 ms after its byte lands. |
| **R-KB3** | **REGISTERED AT GATE 4, and not this release's to fix.** The reset combo raises the `/KBRST` line and nothing in `src/` reads it; `am_kbd_model_reset` has no caller either. Owner: Francesco. |

**What it cost:** two edits in `main.c`, one header created, one guard, one
`verify` entry.

**What it bought:** the first keystroke ever to reach a running Amiga guest on
this platform. Before it, every shipped image decoded a key, framed it,
validated it, posted it into the model — and stopped one call short of the
machine.

**And what it cost Francesco, which the record keeps.** Three board sittings,
spent on a wire that was very possibly never broken. The validation plan I
wrote said that all four keyboard counters at `false/0/0/0` meant *"no byte
ever reached the Pi — check the cabling"*. **That is also the exact signature
of a keyboard that works**, plugged in before power-on: `present` is set only
by a STATUS attached emitted at USB mount time, and the MAKE/BREAK path never
consults it. The row is corrected in place in `host/validation_report.md`, the
third sitting's section carries a forward note saying its premise did not
follow from its evidence, and the lesson is left visible rather than tidied
away: **a diagnostic that cannot distinguish "dead" from "working" is worse
than no diagnostic, because it is trusted.**
