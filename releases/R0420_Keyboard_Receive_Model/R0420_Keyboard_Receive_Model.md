# R0420 — Keyboard Receive Model (R-b)

**Status:** **FROZEN — Gate 5, 2026-09-02, on Francesco's approval**,
with **D9.7 (the handshake pulse latch) RATIFIED** the same day. Per
§11.2 this release's artifacts are never edited again. — **Date opened:** 2026-08-29; rev 4: 2026-09-02 — **ADR:** ADR-0034 (RATIFIED
2026-08-29, **including D9**, which this release's own Gate 2 forced
into existence) — R-b of `release_plan_input.md` §2.

## Scope

**IN:** the guest-observable keyboard behaviour of ADR-0034 D3 —
**the power-up synchronization phase** (D9.4: the keyboard transmits
nothing until the guest has acknowledged once), serialization one code
per handshake, the power-up `$FD`/`$FE` stream, lost sync with `$F9` before the retransmit, buffer overflow
with `$FA`, and the `/KBRST` reset event — plus the binding that
makes it real: when bound to a CIA the model clocks each byte
through R0419's serial receiver and detects the handshake from the
SP pin the guest actually drives.

**OUT:** the physical link and packet decode (R-c); Caps Lock locking
and the Ctrl-Amiga-Amiga combo (R-d — and node0175 CONFIRMS that
placement); anything about `$78` or the A1000/A2000 reset sequence
(F-KB10).

## Gate history

- **Gate 0 (2026-08-29):** `docs/research_delta.md` — a DELTA, not a
  re-sweep: R0419's record already swept the corpus for the milestone
  and its findings F-KB1…F-KB11 carry the keyboard half. The delta
  records what R-b consumes, and closes the two questions R0419 left
  it (CC-39, CC-40), with the silence behind each verified and pasted.
- **Gate 1 (2026-08-29):** `specs/spec_am_kbd_model.md`, supplied by
  Francesco and **annotated in place** — it was written pre-Gate-0 and
  three of its statements are now settled or superseded (the knob is
  confirmed, not provisional; `AM_KBD_EV_SPECIAL` contradicts ratified
  D2 and is gone; the A500 `/KBRST` `[G0]` does not close). §11.1
  ranks specs above tests, so a stale spec is a hazard, not a
  curiosity.
- **Gate 3 (2026-08-29):** `src/machine/am_kbd_model.c` — the real
  model, in the production tree. The reference stays in `tests/`,
  which is what the spec's §5 requires ("not shipped into the
  emulator — it is the golden model").
- **Gate 4 (2026-08-29):** full `verify` green — **27,336 checks**.
- **Gate 2, attempt 1 (2026-08-29): FAIL.** Three blocking findings.
  The worst: the model transmitted before synchronizing, and the
  ordinary boot path **deadlocked the keyboard permanently** — a guest
  that clears ICR during CIA setup and then boots for 200 ms received
  zero codes, ever. node0177 permits a computer to take *minutes*.
  Also: a key posted inside the guest's 85 µs handshake pulse was
  silently lost; and CC-40 asserted a silence node0178 does not have.
  **ADR-0034 D9 was drafted from these findings and RATIFIED.**
- **Gate 2, attempt 2 (2026-08-29): FAIL.** And right about the worst
  of it: **the deadlock was not actually fixed.** It had been repaired
  only on the path the test helper walked. Two blocking findings:
  the documented `init`+`bind` sequence never entered the sync phase
  (D9.1 makes `cia` NULL at init, so a binding-conditional entry could
  never fire) and therefore emitted `$F9`, which node0177 forbids on
  that path; and `RESYNC` was still terminal **unbound**, the
  configuration ADR-0034 D6 designates as the Gate 4 signal. Plus:
  both new depth assertions were tautologies written in terms of the
  constant they existed to pin, and a commit message had claimed a
  mutation failed when it had passed.
- **Gate 2, attempt 3 (2026-09-01): FAIL.** Its central finding was
  the deepest of the series: **the sync phase clocked bits but never
  established BYTE ALIGNMENT.** Any boot silence longer than one sync
  character (1.144 s) left the CIA mid-byte when the guest answered
  the stale SP latch, and every keystroke afterwards was permanently
  torn — at 2.1 s an ordinary keypress arrived as `$FA`. The suite
  could not see it: its slow-guest regression stopped at 200 ms,
  inside the single safe window, and `bind_fresh` still walked the
  machine-reset path. Third consecutive attempt in which a repair had
  been verified only on the path the harness walks. Also: the
  "as-supplied" reference copy was not as supplied; the spec's
  annotation claimed body corrections it had not made; an orphaned
  `verify` banner; four undisclosed mutation survivors.
- **The alignment question — Francesco's, decided 2026-09-02: option
  (a).** The phase's completion obligation IS alignment (D9.4 as
  amended), guaranteed by the model as the pin's only driver.
  Implemented, mutation-tested, and asserted across eleven silences
  spanning every phase of the sync character plus three virtual
  minutes.
- **Gate 2, attempt 4 (2026-09-02): FAIL** — and the finding was the
  sharpest of the series: `sync_bits` was a **mirror** of the phase
  whose authoritative owner is `am_cia_t.sdr_bits` (§15.6), and it
  drifted in the two ways mirrors do — counting bits clocked while no
  receiver was bound, and being zeroed by a model reset while the
  receiver kept its phase. Either drift tore every byte permanently.
  Repaired by ASKING THE OWNER: `am_cia_serial_phase`, a narrow
  read-only accessor, and padding against the receiver's actual
  phase — a guarantee with no preconditions, for any bind time and
  any reset ordering. Also from attempt 4: `post_reset` now enters
  SYNC (a key posted between `/KBRST` and the machine reset queues
  but does not transmit — node0179 makes the window an internal cold
  power-on); phase 7 added to the silence sweep; the 37-node sync
  sweep enumerated per A-ii with the two mis-bucketed nodes
  corrected; the retired CC-40 justification removed from the ADR's
  own outcome table, verifiably this time.
- **Gate 2, attempt 5 (2026-09-02): FAIL** — on the OTHER half of the
  seam. The alignment repair held everything the reviewer threw at it
  (~40,000 independent scenarios, zero failures — an exhaustive
  0-4000 ms silence sweep at 1 ms steps, binds at arbitrary delays,
  `/KBRST` in every state with and without a CIA reset, third-party
  receiver skew, all 128 codes) and was kept unchanged. The blocker:
  **the handshake was sampled, not latched** — two pin samples one
  tick apart lose any pulse that does not span a tick, and a guest
  whose two CRA writes are adjacent deadlocked the keyboard in SYNC
  forever, while three artifacts claimed node0173's hardware latch.
  Repaired in the OWNER, the same ask-the-owner shape: `sp_pulse` is
  latched at the CRA write that drives SP low, and the model takes it
  (`am_cia_sp_pulse_take`) — **D9.7, proposed, Francesco's to
  ratify**. The model no longer keeps any record of the SP level.
  Also from attempt 5: CC-40 asserted against a genuinely non-empty
  queue with its observable footprint measured and stated; the
  restart-window claim restated truthfully and proven from WAIT_HS;
  the six unpinned mechanisms pinned or disclosed as equivalent; the
  CC-40 departure's ground reconciled with the record's own rebuttal
  across all four artifacts; R0419's spec given the two accessors
  R0420 added to its module; ADR-0034's revision history brought to
  rev 4.
- **Gate 2, attempt 6 (2026-09-02): FAIL** — and it caught a serious
  process error of mine: **the attempt-5 latch repair did not exist in
  the committed tree.** `am_cia_sp_pulse_take` was declared but never
  defined, `sp_pulse` never written, `hs_prev` never removed, and the
  sampled-edge deadlock was live — while six artifacts asserted the
  latch. Cause: during attempt 5's mutation testing I reverted
  mutations with `git checkout` on `am_cia.c`/`am_kbd_model.c` while
  the real latch was uncommitted in the working tree; the checkout
  restored HEAD, and `git add -A` committed the reverted files plus a
  dangling header declaration. `verify` stayed green because the model
  was back on the sampled detector and the integration helper ticks
  between its two CRA writes — the path that hides the defect. Now
  actually implemented (the deadlock probe reaches IDLE; R0419's own
  `test_cia_serial`/`test_cia_core` pass). Also from attempt 6: D9's
  clauses were re-ordered 1-7 (clause 7 had been spliced into clause 4,
  orphaning a ratified obligation under an unratified proposal); D9.3
  retired; the CC-40 ground reconciled to conservatism across all four
  artifacts; a synthetic `[PASS]` demoted to a note; a regression added
  that walks the previously-avoided path (adjacent CRA writes, 1 µs
  pulse, coalescing, reset) and fails 39 assertions when the latch is
  removed.
- **Gate 2, attempt 7 (2026-09-02): PASS WITH CONDITIONS.** The
  reviewer verified against the compiled binaries, not the prose:
  re-ran the deadlock probe (leaves SYNC, key byte-aligned), mutated
  the latch itself (39 assertions fall), confirmed R0419's CIA suites
  pass on the changed CRA handler, and found the seam-ownership
  pattern clean under §15.6/§16.3. Two conditions, both artifact
  completeness and neither on the code: a rev-4 revision-history entry
  for ADR-0034 (the Status header claimed rev 4 while the history
  stopped at rev 3), and disclosure of the trailing-edge equivalent
  mutant for parity with the M22 discipline. **Both discharged.**
- **Gate 5:** not reached.

## Acceptance

1. **`test_am_kbd_real`** — the oracle against the real model.
   *The golden reference was RETIRED from `verify` at attempt 2*: it
   predates three ratified D9 clauses and has no synchronization
   phase, and keeping it green had required editing it twice to track
   the real model — which made it a mirror, not an independent check.
   Preserved unmodified under this release's `tests/host/`.
2. **`test_kbd_cia_integration`** — the bound path, which the oracle
   cannot reach: a guest that polls ICR bit 3, reads SDR,
   recovers the code with `~ror(SDR,1)` exactly as DiagROM does, and
   handshakes by toggling SPMODE. It carries the manual's own worked
   example end to end — press and release of the "B" key arriving as
   `{$35,$B5}`.

## What the integration suite found, which the oracle could not

Three real defects, all in the wiring the oracle does not exercise:

1. **`am_kbd_model_init` preserved the CIA binding across its memset.**
   Safe-looking, and wrong for the one case that matters: init runs on
   a *fresh* struct whose `cia` is whatever the stack held, so
   `present()` clocked bits through a garbage pointer. The contract is
   now the plain one — init, then bind — and `am_kbd_model_reset`,
   which by construction runs on a live model, is the one that
   preserves it.
2. **The keyboard never released the SP line after transmitting.** It
   left the pin at the last data bit's level, so the guest's handshake
   was invisible as a falling edge whenever that bit was 0 — and `$FD`
   encodes to `$04`, which ends in 0, so the machine wedged on the
   very first byte of the power-up stream before the guest had done
   anything. node0173's own last sentence is the fix: "After the end
   of the last KCLK pulse, the keyboard pulls KDAT high again."
3. **The keyboard transmitted the next byte while the guest still held
   the handshake low**, and the CIA correctly ignored all eight bits,
   because SPMODE still selected output. Acknowledging and presenting
   are now separated: the falling edge latches the acknowledgement
   (node0173: "the handshake detection on the keyboard end will
   typically use a hardware latch"), and the next byte leaves only
   once the guest releases the line — because KDAT is the same wire in
   both directions.

## A divergence found by the bound path, rowed rather than modelled away

On the wire, a handshake timeout happens because the computer is stuck
**mid-byte**, and node0176's resync clocks 1 bits until it completes,
so the guest receives a *garbage character* ("will appear as a key
release"). Under solution B the byte was delivered atomically, so the
guest receives the **original code whole** where hardware would have
given it garbage. A bound guest therefore collects three codes, not
two: the byte its own unread ICR still held, then `$F9`, then the
retransmit. The `$F9` and the retransmit are identical either way, and
they are what node0176 says the code is *for* — "to alert the software
that something may be screwed up". Owner: the milestone release flow.
Trigger: a guest observed to depend on the garbage character.

## Conventions rowed

- **CC-39 — the overflow drop policy.** node0198 gives the depth (ten)
  and node017B the code; neither states which entry is lost or where
  `$FA` sits. Modelled: the arriving event is dropped, and `$FA` goes
  **ahead** of the queue, because it reports a loss that has already
  happened. Owner: the milestone release flow.
- **CC-40 — what `/KBRST` does to work in flight.** The corpus is
  **not silent**, and rev 1 of this row said it was. node0178: the
  keyboard *"responds to this input by **syncing up any pending
  transmit operations**"* — the opposite of what this model does.
  Modelled anyway: the queue, the in-flight byte and the pending
  interrupt are cleared, as a **stated departure from a sentence that
  DOES apply** — node0178's A500 carve-out covers the Reset Warning
  feature, not its queue-handling sentence. The ground is
  conservatism: a code surviving a user-requested reset would be a
  stale keystroke delivered into the reborn machine. Owner:
  **Francesco**, because a departure from the only
adjacent Family-A evidence (node0178's "syncing up any pending transmit
operations") is an Architectural-Authority call under §6.3, not a
convention the release flow may set for itself.

## Two things this release does NOT close, stated so they are not missed

**§15.6 — `am_kbd_model_t` has no owner yet.** It is instantiated in no
production translation unit: only its own header, its own model and the
test files reference it. That is legitimately **R-c's** to close, per
ADR-0034 D7 — the HAL platform driver is what will own an instance and
feed it Ordered Input Events — but a machine state element with no
authoritative owner is a §15.6 gap while it lasts, and saying only
"OUT: the physical link (R-c)" did not say it.

**`tests/check_bus_discipline.sh`'s participant list.** Its own comment
says a new participant file "must be ADDED here deliberately, which is
the moment..." — and R0420 added `src/machine/am_kbd_model.c` to
`aminds_machine` without recording a decision either way. The decision,
made now and on the record: **it is not added**, because the model
references no `am_cpu`, `am_bus_*` or `am_memory_*` symbol — verified by
sweep — and reaches the machine only through `am_cia_*`. It becomes a
participant the moment it touches the bus, which it must not.

## What this release cost, recorded at the freeze

**Seven Gate 2 attempts, six failures.** No release in the milestone
has been near this. Every failure was a real guest-observable defect
the review caught and the harness did not — permanent keyboard
deadlocks on the ordinary boot path (three distinct ones, from three
distinct causes), a lost keystroke inside the handshake pulse, byte
misalignment after a slow boot, and — the one that is mine to own —
a repair that was **silently reverted by a `git checkout` before
commit** and shipped as a dangling declaration over a live deadlock,
which attempt 6 caught by reading the compiled code rather than the
prose. What finally broke the pattern was not more review: it was
writing tests that walk the path a real guest walks (adjacent CRA
writes, slow boots across every sync phase, binds and resets in every
order) instead of the path the helper had been taught, and verifying
the code against the binaries at every step. The architecture that
survived — ask-the-owner for both the receiver phase and the
handshake latch, no model-side mirror of chip-owned state — is the
review's product as much as mine.

## What the freeze record must carry

Gate 2 attempt 7 (PASS WITH CONDITIONS) named the items a freeze must
carry forward explicitly:

- **D9.7 (the handshake pulse latch) is RATIFIED** (2026-09-02, with
  this freeze), as is D9.4 option (a). The whole of ADR-0034 D9 is now
  ratified architecture.
- **`am_cia_serial_phase` and `am_cia_sp_pulse_take` extend R0419's
  still-unfrozen serial surface**; R0419's spec §4 already lists both,
  and R0419 must freeze with them present. **R0420 freezing first is
  deliberate and safe** — its dependency on `am_cia` is on the two
  accessors, which are in R0419's spec and its implementation; R0419
  freezes next with nothing further to add.
- **The CC-40 `/KBRST` departure remains Francesco's Architectural-
  Authority call** (§6.3), on the conservatism ground.
- **Two disclosed EQUIVALENT mutants**, named so a future reader does
  not mistake either for missing coverage: **M22** (the sync-path line
  guard — no observable once the phase is read from its owner) and
  **the latch's arming edge** (leading vs trailing: acknowledgement
  has no consequence until `try_present`, which is gated on
  `line_is_free` regardless of which edge armed the latch, so the two
  are observationally indistinguishable for any low-then-high
  handshake; the code implements node0173's faithful leading edge).
- **The accuracy-classified divergences**: no physical wire under
  solution B; the whole original code delivered on recovery where
  hardware sends garbage; the CNT-edge-counting corner.

## Bare-metal validation

**None, and none is owed.** R-b is host-verifiable by construction;
the plan's brief says so. The Input milestone's hardware steps are
R-c, R-d and R-e, and each is Francesco's alone.
