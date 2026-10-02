# ADR-0063 — The scanline barrier and the merge: the line loop that replaces the colour-clock spine

- **Status:** **PROPOSED, revision 5 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 1 of 7. Revision 1 FAILED its blind
  Gate 2 (eight blocking, `docs/gate2_blind_review_1.md` of R0516);
  revision 2 FAILED attempt 2 (BL4, C-a, C-c, C-d, C-f); revision 3 FAILED
  attempt 3 (X2, X3, K2, K3, K7); revision 4 FAILED attempt 4 (Y2 (c), L1,
  L3, L4 touch this ADR — `gate2_blind_review_4.md`), all applied here with
  **Manifest Erratum E1** (§17.3, ratified 2026-10-02, reading (i)).
  Awaiting a fifth blind Gate 2 and Francesco's ratification (§6.3). Implements Manifest v2.0 §17.2–17.3.
- **Scope:** the new machine in `src/machine`. The Frozen Reference
  (`reference/`) and its per-slot ADRs are not touched.

## Context

The Reference advances one colour clock at a time: `am_bus_elapse` enters a
clock, ticks the timing, ticks the engines (in code order `aud, dsk, ser,
bpl, cop, spr, den, blt` — the AHRM's priority is expressed by their
*claims* on the slot, not by that order), then tests the CPU's pending bus
cycle against the slot's owner. Manifest §17.3 makes the **line** the
quantum and a **barrier** at its end the only synchronisation point, with
an in-line schedule and a merge whose tie-break it states. This ADR fixes
the data structures and the order so that two runs are identical at every
barrier (§4.4) and the Oracle (R0513–R0515) can read the result.

## Decisions

### D1 — The line loop: one position-ordered plan walk, then the CPU, then the barrier

`am_machine_line` advances the machine by one scanline (227 colour clocks
of position; ADR-0040's long/short-*frame* line counts kept — the PAL
reference machine has no 228-clock lines). In order:

**(1) Line start.** Every component receives the image published at the
previous barrier (D3).

**(2) The plan walk — Copper, fixed DMA and Blitter together, in position
order (finding B4).** One walk over positions 0..226 advances three things
that depend on published state and on each other but **never on the
CPU**: *the Copper* (ADR-0066), fetching its words in the open even slots
it reaches, emitting each MOVE as a positioned register write, resolving
each WAIT/SKIP at its exact clock, and starting a blit at its own position
when it writes `BLTSIZE` under `CDANG`; *the fixed DMA owners* (ADR-0064
D1), whose slots at each position follow from published state as modified
by the Copper's writes at or before that position (a Copper `MOVE` to
`BPLCON0` or `DDFSTRT` at position p changes the cells from p on, as on
the hardware) — **including Paula's DMA requests and the disk FIFO's
transfers, decided per slot in the walk from published channel and drive
state** (finding BL4), so that an audio or disk slot is taken only when a
word moves — and **this walk's audio function is the only one** (finding
K2): Paula's step (4) consumes the walk's per-channel sample and request
positions, and the CPU's interrupt view (ADR-0065 D4) takes `AUDxIR`'s
positions from the same function; the words a request fetches come from
the published image of the previous barrier (a CPU write into a sample
buffer in the same line is seen one line late — disclosed, E2), and under
attach modulation (`ADKCON` `USExPx`) the next period or volume is the
fetched word, from that same image — and **the disk's byte arrivals are
the same kind of function** (finding L1): the walk positions each byte the
serialiser delivers from published drive state, and the CPU's in-line
view of `DSKBYTR` (ADR-0065 D4) serves `DSKBYT` and the byte from those
positions, with a read at position p clearing the flag until the next
arrival after p; *the Blitter's plan* (ADR-0064 D3), which takes its share of
the open slots at each position, including a blit the Copper has just
started. A Copper `WAIT` on blitter-finished resolves **one clock after** the
completion position the same walk computes (the Reference's order: the
Copper's tick precedes the Blitter's in a clock), and a completion that
falls in a later line leaves the WAIT pending into that line's walk. The walk is a
pure function of published state: it is acyclic because every input of
every step is either published or produced earlier in the same walk. Its
outputs: the Copper's positioned events; the line's slot owner at every
position; the Blitter's placed words and its completion position (or
"continues"); and the CPU's **opportunity list** — the open positions
left.

**(3) The CPU's line** (ADR-0065), with the CIAs **inside its process** on
the E clock (one reading, finding C3: the CIAs' only in-line writer is the
CPU; their timer and TOD raises are events of the CPU's step, carrying
the CPU's position, ranked as §17.3's tie-break ranks the CIAs). The CPU
sees the Copper's positioned events of this line at or before its own
estimated position (the schedule), its own writes, closed-form durations,
and the Blitter's chip-RAM results at or after the blit's completion
position (D5).

**(4) Paula's samples, the disk's and the serial port's line**, from
published state, each emitting positioned events (audio raises at sample
positions; disk and serial raises at the line's last position).

**(5) Fetch addresses and enables, evaluated after the CPU (finding B5).**
The *budget* of the line was fixed by the plan walk, as §17.3 requires
("what is fixed from line-start state is only the CPU's and the Blitter's
budget"). *Which addresses* display and sprite fetch read, and *whether*
a channel is enabled at a position, are evaluated now from the Copper's
**and the CPU's** positioned register writes in position order, so that a
CPU write to `BPLxPT`, a modulo, `BPLCON0`, `DDFSTRT/STOP` or `DMACON` at
estimated position p is honoured from p on, as the Manifest says. Where
the CPU's write would also have changed the *slots* (a `BPLCON0` that
changes BPU), the slot budget stays the plan's: the mismatch is disclosed
under §17.6 as "the CPU's display-register writes move fetch addresses and
enables at their estimated position, not the line's slot budget", and the
Oracle measures it.

**(6) The barrier** (D4), which **includes the display fetch of this line**
(finding B6): as the merge applies the line's events in position order, it
performs line N's fetches at their slot positions between the events,
each fetch reading the array as it stands at that position — exactly "the
published image of barrier N−1 plus line N's positioned writes before the
fetch". No second image, no undo log: the fetch is interleaved with the
merge that produces the next image.

**(7) Denise composes line N during line N+1** from the words fetched at
barrier N and the positioned register writes of line N (colour, `BPLCON`,
sprites' positions and data at their fetch positions), publishes the line
to the display sink, and publishes its state-bearing results — collision
bits, sprite/playfield state Denise owns — **into barrier N+1's merge,
first** (Erratum E1: the barrier waits for no process; it consumes a result
that precedes it).

### D2 — Positioned events

Every effect that crosses components inside a line is an event
`{position, source rank, sequence within source, kind, payload}`. Kinds:
**register write** (address, value, width); **chip-RAM write** (address,
value, width); **interrupt raise** (a bit — including a CPU write to
`INTREQ` with `SET`, which *is* a raise, finding C7); **interrupt
acknowledge** (a CPU write to `INTREQ` with `CLR`); **enable change**
(`INTENA`, `DMACON`, `ADKCON` with their set/clear sense); **state-changing
read** (a read of a shared register that alters it: `CLXDAT`, `DSKBYTR`'s
`DSKBYT` bit; whether `SERDATR` is one is settled at R-SK1 (`RBF` clears
through `INTREQ`); not the CIAs' `ICR`, which is CPU-private; the complete list is fixed at Gate 1 from the AHRM's
register summary, node by node, and is this ADR's R-SK1); **DMA-state change** (a blit started, a disk run begun). Barrier-
time events carry the line's last position. Each source appends to its own
buffer in program order and reads no other source's buffer except as D5
allows.

### D3 — The published image, the writers and their views

Chip RAM is **one array plus per-writer write logs**. The writers are the
**CPU, the Blitter and disk DMA** (finding C1; the Copper writes registers
only — R-SK2 of revision 1 is withdrawn). Within a line a writer reads
through a view = the published array overlaid with **its own** log —
for the Blitter, its own log **since the blit began**, across lines, so
that line mode (`C = D`) and overlapping copies read their own earlier
output; **the Blitter's words publish at completion, except when the blit
races the display** (finding K3): if, at blit start, the destination range
intersects **the display's remaining fetch range** — per enabled plane,
from its line-start `BPLxPT` over the remaining display lines at one row's
bytes plus modulo each, and each active sprite's data from its pointer —
a closed-form test on published state (finding L3), its words are
published **to the display at their own positions** (§17.3: "per word
where a later release shows it matters"). The test is evaluated once, at
blit start; a pointer the Copper or the CPU moves afterwards (a
double-buffer swap) is not re-examined — disclosed in E2 (8). The CPU's
view is the same in both cases: it sees a blit's results at or after
completion (D5), never a racing blit's earlier words; for the CPU, also the
Copper's positioned register writes at or before the read's estimated
position, and the Blitter's results at or after completion (D5). The
register file is likewise a published image plus positioned register
writes. **Partition (finding C2):** *shared* registers and chip RAM change
**only** through events applied by the merge; *private* state — the
CPU's registers and flags, the Copper's PC and state, the Blitter's
internal pipeline, Paula's channel counters, the CIAs' timers — is
published as line-end state and merged as such. The CPU's local `INTREQ`
image is private; the merged `INTREQ` is shared.

### D4 — The barrier and the merge

**(a)** Every component publishes its event buffer and its line-end
state. **(b)** Denise's publications for the previous line enter the merge
**first** (E1). **(c)** The line's events are merged **by position; at
equal position by source rank — Copper, CPU, Blitter, Paula, disk, CIAs,
serial; within one source by sequence** (§17.3 verbatim). **(d)** The
merged sequence is applied to the array and the register file in that
order, with this line's display and sprite fetches interleaved at their
positions (D1 (6)), **a fetch preceding an event at the same position**: a CPU write and a Blitter result to the same word
resolve by position; a raise and an acknowledge of the same bit resolve by
position; **a state-changing read clears only the bits present in the
value it returned** (E1) — for `CLXDAT`, so collisions Denise published
after the read survive to the next read; for single-bit flags (`DSKBYT`)
the same rule means a byte that arrived after the read is kept, which
holds because disk byte events carry their exact positions in the walk,
and R-SK1 settles each register's semantics on its own hardware behaviour
(finding C-d). The CIAs' `ICR` is **not** a merge event: the CIAs are the
CPU's private state (D1 (3)) and their read-to-clear happens there, once. **(e)** The result is the image of this barrier;
the next line starts from it. The merge is a pure function of the
buffers; the barrier's state is hashed every line (D7).

### D5 — What a component may observe within the line, and the one wait

§17.3's four: published state; its own writes; closed-form durations; the
positioned events of sources scheduled before it. The code states each
component's view as the set of buffers it may read; a debug build asserts
no other read. The one cross-core wait — the CPU reading chip RAM a blit
writes, or `BLTZERO`, at or after the blit's completion position — needs
no sequencing on one core: the plan walk (D1 (2)) has already placed and
produced the Blitter's words of the line before the CPU runs, so the read
simply sees them through its view; on cores the Blitter's process may
still be producing them and the read waits — a wait that cannot cycle,
because the Blitter's plan depends on nothing in the line.

### D6 — The event traces for the Oracle (findings B2, C6)

The exporter emits per field: **`F field line bound`** for **(i)** a CPU
write to a display register (Denise's colour and control registers, the
fetch's pointers and modulos, `BPLCON0–2`, `DDFSTRT/STOP`, `DIWSTRT/STOP`,
sprite registers, `DMACON` bits that gate display), at the beam line of
its estimated position with ADR-0065 D5's per-event bound; **(ii)** a CPU
chip-RAM write into a word that a plane or sprite of the current display
fetches, **only when the row that word is displayed on lies within the
bound of the beam line** (the race case — a write far from the beam is
seen the same by both machines), at *that displayed row*; **(iii)** a
blit that races the display (D3's per-word case) emits each word as an
event like (ii) at its displayed row, with the per-word position's bound
— the `BLTSIZE` write's own estimate error, the barrier-start offset
(ADR-0065 D5's T_blitstart) and the Blitter's throughput term — so no
blit declares a span of hundreds of rows. **`A field line`** for every CPU
write to an audio register. Events outside the race window are not
emitted, so the Oracle's per-frame cap stays a cap.

### D7 — Determinism is checked, not assumed

Every release of this milestone runs the acceptance set twice and compares
the barrier hashes of every line; a difference is a blocking defect. The
board hashes the same state against the host run of the same build (§17.8).

## Alternatives

- **A barrier per frame** — rejected by the Manifest's own argument.
- **Immediate cross-component visibility within the line** — rejected: it
  reintroduces the interleaving and makes in-line order depend on host
  scheduling once components leave one core.
- **Three sequential steps (Copper, then fixed plan, then Blitter)**
  (revision 1) — rejected by finding B4: they depend on one another in a
  cycle; the joint walk is the acyclic form.
- **A second image or undo logs for Denise's fetch** — rejected: the fetch
  interleaved with the merge gives the Manifest's "image of barrier N−1
  plus line N's writes before the fetch" at no copy.
- **A single write log** — rejected: writers would see each other's
  unmerged writes.

## Consequences

- The eight engines' `*_tick` functions and the grant loop are retired
  from the new machine; their semantics move into the plan walk and the
  per-line steps (ADR-0064–0067). Chip reads by writers take one overlay
  lookup; measured at the first implementing release against
  `golden/*/profile_host.txt`.
- The CPU's display-register writes move fetch addresses and enables, not
  the slot budget — disclosed under §17.6 (D1 (5)).
- `tests/check_bus_discipline.sh` and the Denise structure checks are
  re-scoped to `reference/` or re-derived for the new spine at Gate 1 of
  the first implementing release; never weakened silently.

## Residuals and decisions for Francesco

- **R-SK1** The complete list of state-changing reads (D2), fixed at
  Gate 1 against the AHRM register summary node by node.
- **R-SK5** The §17.6 disclosure of D1 (5) (budget vs fetch under a CPU
  `BPLCON0` write within a line) is measured by the Oracle on the
  acceptance set; trigger to revisit: a frame failure the disclosure
  explains.
- **R-SK6 — Erratum E2 to §17.6, proposed (findings C-c, X2, K7, Y2 (c),
  L1, L3, L4).** §17.6 says the losses are "disclosed here in full"; these
  are not in its list and are proposed as one added paragraph, figures
  included: *(1) §18.3's "computed exactly" holds for the fixed owners'
  slots from line-start state: the slot budget does not follow a CPU
  `BPLCON0`/`DDF` write or a display or sprite enable within its line —
  the fetch does, and a slot so double-booked serves both the fetch and
  the planned opportunity, one word of chip bandwidth more than the
  hardware had per such slot; (2) the Blitter does not see the CPU's or
  the disk DMA's same-line chip-RAM writes, nor the CPU's same-line
  `DMACON` and Blitter-register writes; (3) the Copper does not see the
  Blitter's or the disk DMA's same-line chip-RAM writes; (4) collisions
  reach the CPU two lines after the line that produced them; (5)
  `DSKBYTR` is served in the line from the bytes' own positions, computed
  from the drive state published at the barrier, so a byte whose timing
  a same-line CPU write to `DSKLEN` or `ADKCON` would have changed is
  seen as positioned before that write; (6) Paula sees a CPU write to an
  audio register, to a sample buffer, or to `DMACON`'s audio bits one
  line late, and under attach modulation the next period or volume is the
  word fetched from the previous barrier's image; (7) under nasty off the
  Blitter's released slots are fixed from the previous line's CPU demand:
  in a line whose demand repeats it, both get the hardware's slots; in a
  line whose demand differs, the 68000 may run up to 65 % faster or 87 %
  slower than the hardware for that line and the Blitter up to 46 %
  faster or 33 % slower, the released share being one slot in five in an
  open stretch and one in three where the odd slots are taken; (8) a blit
  that races the display publishes its words per position only if the
  race is visible at its start — a pointer moved afterwards is not
  re-examined.* His to ratify as an erratum, as E1 was.
- **R-SK7** ADR-0066 (Copper) and ADR-0067 (Blitter) do not exist yet;
  their Gate 2 rechecks D1 (2)'s Copper ordering and ADR-0064 D3's
  completion position against their own decisions.
- **Decision for Francesco:** ratify D1–D7, and Erratum E2.
