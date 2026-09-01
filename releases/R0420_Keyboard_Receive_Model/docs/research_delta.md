# R0420 (R-b) — Gate 0 Delta Record — Keyboard Receive Model

**Date:** 2026-08-29. This release does **not** re-run R0419's sweep.
R0419's Gate 0 record (revision 2) swept Appendix G's ten keyboard
nodes, chapter 8's keyboard section and the Appendix F serial leaves
for the milestone as a whole, and its findings F-KB1…F-KB11 already
carry the keyboard half. That record is this release's ground truth
by reference; what follows is the **delta**: what R-b consumes, what
R0419 left it, and the questions R-b must close itself.

## What R-b consumes from F-KB1…F-KB11

| Finding | What R-b takes from it |
|---|---|
| F-KB2 | `SDR = ~rol(code,1)` — the confirmed knob. R-b applies it ONCE, at the keyboard, exactly as hardware does; nothing downstream re-derives it. |
| F-KB4 | Eight CNT pulses then the transfer and the interrupt. R-b does not reimplement this: it drives R0419's receiver. |
| F-KB5 | The special-code values, and that they **share the rotation** — so `$FD`/`$FE`/`$F9`/`$FA` go through the same knob as a key code. |
| F-KB6 | The handshake is the guest pulsing SP low, realized as the SPMODE toggle. R-b **observes** it through `am_cia_sp_pin`. |
| F-KB7 | 143 ms; resync; `$F9` **then** the retransmit, in that order. |
| F-KB8 | `$FD` … `$FE`, and node0177's constraint: **no `$F9` after a power-up or restart resync**, only after a handshake time-out. |
| F-KB9 | Caps Lock is keyboard-side; this model needs no Caps Lock logic. |
| F-KB10 | The A500 `/KBRST` **source gap**. R-b implements the event and the line and nothing about `$78`. |
| F-KB11 | The type-ahead buffer is **ten** keycodes. |

## The three questions R0419 handed forward, closed here

### CC-39 — the overflow drop policy
node0198 gives the depth ("a 10 keycode type-ahead buffer") and the
special-code table gives `$FA`. **What the corpus never states** is
which entry is lost when the buffer fills, or whether `$FA` displaces
the queue or follows it. A flattened search confirms the silence:

**REVISION 3 (2026-08-29): the corpus-wide sweep, because revision 2's
was chapter-scoped and A-i forbids that** — "filtered by chapter,
section, or presumed relevance". The conclusion survives; the method
did not, and the evidence below is the whole 745-node corpus:

```
$ cd ahrm_full && LC_ALL=C /bin/grep -la -iE \
    "overflow|discard|type-ahead|typeahead|buffer full" *.html
node0036 node003D node0102 node016E node016F node017B node0186
node0198 node019D node01A0 node01A3
```

Eleven nodes, and the keyboard-relevant ones are exactly the two the
scoped search had already found: **node017B** and **node019D**, both
special-code tables naming `$FA`, plus **node0198**'s depth sentence.
The other eight are elsewhere entirely — INTREQ's bit table (node0036),
Paula's own UART overrun (node003D, node01A0, node01A3), the pot
counters (node0186), interrupt priorities (node016E/016F), the parallel
port (node0102).

Two special-code TABLE ROWS naming the condition, and one sentence
giving the depth. Nothing anywhere states which entry is discarded,
or where `$FA` sits relative to the queue. (node019D is the second,
independent statement of the special codes that R0419's record found
at revision 2 — it names the same `$FA` and adds nothing about the
policy.)

**Modelled:** the arriving event is dropped (the queue keeps what it
already accepted), and `$FA` is transmitted **ahead of** the queued
codes, because it is a status announcement about a loss that has
already happened and a guest learns nothing from being told after the
fact. Owner: the milestone release flow. Trigger: hardware evidence,
or a source stating the discard order.

### CC-40 — what a `/KBRST` event does to work in flight
**REVISION 2 (2026-08-29). Revision 1 of this row asserted a silence
the corpus does not have, which is an A-v violation and the third
completeness finding inside this ADR's own research.** node0178 states
the adjacent fact, and it points the OTHER way:

```
$ LC_ALL=C sed -e 's/<[^>]*>//g' node0178.html | tr '\n' ' ' | tr -s ' ' \
    | LC_ALL=C /bin/grep -oa "responds to this input by[^.]*\."
responds to this input by syncing up any pending transmit operations.
```

node0178 describes the keyboard at the instant it detects
Ctrl-Amiga-Amiga — structurally the same instant at which this model
receives its RESET event — and the documented keyboards **sync up**
pending transmit operations rather than discard them.

**What is still modelled, and now stated as a departure rather than as
a gap-filling:** the reset clears the queue, the in-flight byte and
the pending interrupt — chosen AGAINST node0178's sentence, **which
does apply** (revision 4: the ground below at first invoked the
carve-out, which this very record's ownership correction rebuts; the
two passages now agree). The ground is conservatism: a code that
survived a user-requested reset would be a stale keystroke delivered
into the reborn machine. An argument, not a citation, on the record
as one.

**The ownership justification is also corrected.** Revision 1 said the
owner is Francesco "because it sits inside the region D3.6 refuses to
decide for the A500". That reason does not hold: node0178's carve-out
is about the Reset Warning FEATURE, while its sentence about pending
transmits is ordinary queue handling and is not carved out. The owner
remains **Francesco** on a different and better ground — the decision
departs from the only adjacent Family-A evidence, and a departure from
ground truth is an Architectural-Authority call (§6.3), not a
convention the release flow may set for itself. Trigger: hardware
evidence, an A500 schematic, or a decision to adopt node0178's
sync-up behaviour.

### The synchronization mechanism — its own A-i sweep

R0420 rev 3 newly decides on a power-up synchronization phase, so that
mechanism owes a sweep of its own rather than riding CC-39's:

```
$ cd ahrm_full && LC_ALL=C /bin/grep -la -iE \
    "resync|out of sync|lost sync|synchroniz|handshake" *.html   |  37 nodes
```

Thirty-seven, **each enumerated with its disposition (A-ii — a count
plus a prose bucket is not a record, and revision 3's bucket was also
FALSE for two nodes, which attempt 4 caught after attempt 3 had
already reported it once)**:

| Node | Title | Disposition |
|---|---|---|
| node0173 | G / Keyboard Communications | USED (F-KB1/2/6) |
| node0176 | G / Out-of-Sync Condition | USED (F-KB7; the 143 ms cadence) |
| node0177 | G / Power-Up Sequence | USED (F-KB8; the sync phase; the alignment question) |
| node0178 | G / Reset Warning | USED (CC-40's adjacent evidence) |
| node017B | G / Special Codes | **USED (F-KB5)** — rev 3's bucket mis-filed it; it matches on "out of sync" in its $F9 row and is a KEYBOARD node |
| node0198 | 8 / How the Keyboard Data is Received | USED (F-KB4/6/11) |
| node0141 | F / SDR / Bidirectional Feature | **USED by this very ADR** (the open-drain wired AND) — rev 3's bucket mis-filed it too; it matches on "handshake lines" |
| node0012, node0034, node0193, node0194, node0195, node018C, node018E | ADKCON/DSKSYNC/disk subsystem | CONSULTED — the DISK sync word, a different mechanism with the same English name |
| node0004, node0008, node0061, node0068, node0069, node0092, node00A6, node0022 | intro/playfield/ECS | CONSULTED — display/genlock synchronization |
| node0102, node011D, node012B | parallel port, function generator, blitter | CONSULTED — handshake/sync in other subsystems |
| node015E, node015F | beam position detection | CONSULTED — light-pen adjacency, deferred with D3.6 |
| node01D8 | Glossary / copper | CONSULTED — glossary |
| node0243, node0261, node026D, node0288 | index pages | CONSULTED — indices |
| node0291, node0294, node02A5, node02AA, node02B5 | Zorro bus | CONSULTED — bus synchronization, out of scope |

**No unconsulted source exists for this mechanism** — the conclusion
survives its third statement, now with the enumeration that makes it
checkable.

**And one finding it produced.** node0177's own hypertext settles what
rev 2 called a convention:

```
$ LC_ALL=C /bin/grep -oa 'slowly[^<]*<a href="[^"]*"[^>]*>[^<]*</a>' node0177.html
slowly  <a href="../Hardware_Manual_guide/node0176.html#line8">clocking out 1 bits</a>
```

"Slowly" is a **link to node0176 line 8** — the paragraph that gives the
143 ms interval. The cadence is therefore the manual's own by
cross-reference, not a convention the release invented, and rev 2's
accuracy classification calling it conventional is corrected. The
quotation that elided the words "as described above" is exactly what
removed the evidence.

### node01AA — dispositioned, and adjacent to D3.6's gap

```
$ LC_ALL=C sed -e 's/<[^>]*>//g' node01AA.html | tr '\n' ' ' | tr -s ' ' \
    | LC_ALL=C /bin/grep -oa -iE ".{20}Hard reset from keyboard.{80}"
17 microseconds); * Hard reset from keyboard (lasts as long as keyboard
reset is held down). External disk drives should res
```

Family-A evidence that a keyboard hard reset is **level-held** — it
lasts as long as the keys are held — where this model treats RESET as an
EDGE (`am_kbd_post_reset` asserts, and only `am_kbd_model_reset`
releases). Not a defect of R-b: the release models the event and the
line and refuses to model the A500 mechanism at all (F-KB10), and
node01AA is the external-disk-connector appendix describing what a reset
does to drives, not the keyboard's own path. Recorded because it is the
closest thing to A500 reset evidence in the corpus, and the light-pen /
`/KBRST` owner will want it. Owner: Francesco, with D3.6's gap.

### node0177's "eight clocks" sentence — dispositioned in its own branch, and it opens the question only Francesco can close

node0177 has two branches, and revision 3's suite quoted the wrong one:

- **Cold boot** ("plugged in before power-up"): *"the keyboard may
  continue this process for several minutes as the computer struggles
  to boot up"* — clocking is UNBOUNDED.
- **Hot plug** ("plugged in after power-up"): *"no more than eight
  clocks will be needed to achieve sync"* — because a RUNNING computer
  handshakes promptly in response to SP, before the next 143 ms bit
  arrives, so the receiver is at a byte boundary when the keyboard
  stops.

The hot-plug sentence is the one that says what *achieving sync*
MEANS: the framing is established. And it exposes the open question
Gate 2 attempt 3 found reproducibly: on a **slow cold boot**, the
guest's first handshake answers a stale SP latch at an arbitrary
receiver phase — sync bits kept arriving after the latch was set — and
nothing in the corpus states what re-establishes byte alignment. The
candidates, neither derivable from the swept corpus:

1. **The sync phase's completion obligation IS alignment** — the model
   guarantees the receiver sits at a byte boundary when sync
   completes (it can: it is the pin's only driver, D9.1, so its own
   bit count IS the receiver's phase).
2. **The misalignment is genuine hardware behaviour** and recovery is
   the guest driver's job — in which case it must be rowed with an
   owner, a trigger, and an oracle scenario that ASSERTS it.

Either answer amends ratified D9.4/D9.5, which neither this record
nor any Gate may do.

**CLOSED by Francesco, in writing, 2026-09-02: option (a).** The sync
phase's completion obligation IS alignment, and the model guarantees
it — implemented as padding of the in-flight character in `present()`,
mutation-tested (removing the padding fails nine assertions of the
phase sweep), and asserted across eleven boot silences spanning every
phase of the sync character plus node0177's own "several minutes"
scale. Option (b) — the misalignment as genuine hardware behaviour —
remains reopenable on hardware evidence.

### A-iv-quater — the figure count, stated

Zero. The outbound links of every USED node in this delta (node0173,
0176, 0177, 0178, 017B, 0198, 0141) reach **no figure node** — verified
by link extraction at Gate 2 attempt 5, which found the record silent
on the count the rule requires it to state.

### A naming gap, recorded because every artifact has been silently assuming it
**`/KBRST` does not appear anywhere in the 745-node corpus:**

```
$ cd ahrm_full && LC_ALL=C /bin/grep -lai "kbrst" *.html
(no match)
```

Not merely the A500's reset MECHANISM (F-KB10) — the **signal name
itself** is outside the Authorized Technical Ground Truth (§4.3.1).
Every artifact in this milestone writes `/KBRST` as though it were a
documented A500 signal; it is taken from A500 schematics, which are
Family B. Stated once, here, so the name is not mistaken for a
transcription. This strengthens ADR-0034 D3.6's refusal rather than
weakening it: the model asserts a line whose very name is
unsourced, which is exactly why D3.6 commits to nothing about how the
reset reaches the machine.

### The handshake-to-next-byte instant — CLOSED, not a convention
node0173 and node0198 together fix it: the keyboard sends, waits for
the handshake, and only then sends the next code ("The keyboard waits
for a handshake signal from the system before transmitting any more
keystrokes"). No convention is needed.

## What R-b does NOT touch

The physical KCLK/KDAT wire and its 60 µs/bit timing (ADR-0034's
accuracy classification: intentionally unmodelled, because the guest
cannot observe it and the Deterministic Event Boundary would
re-quantize it away); the HAL and the packet decode (R-c); Caps Lock
locking and the Ctrl-Amiga-Amiga combo (R-d, and F-KB9 confirms the
placement); `$78` and the A1000/A2000 reset dance (F-KB10).

## Gate 3 model, decided here rather than inherited

R0419's Gate 2 recommended R-b escalate to **Opus** under rule 13 and
asked that R-b's Gate 0 make the call explicitly. It is made: **Opus**.
The grounds are R-b's own, not R0419's — R-b introduces a state
machine with a deadline, a resync path, a queue with a drop policy and
a reset interaction, which is genuinely new machine state, and two of
its four behaviours rest on conventions rather than transcriptions.
