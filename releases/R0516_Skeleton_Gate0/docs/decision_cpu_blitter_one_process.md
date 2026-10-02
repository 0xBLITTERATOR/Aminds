# Decision for Francesco — after five blind Gate 2 failures of ADR-0063/0064/0065 (2026-10-02)

*Written for Francesco, to decide before any further revision of the three
ADRs. Short on purpose; the reports are in `gate2_blind_review_{1..5}.md`.*

## What five reviews found, read together

Every blocking finding since attempt 2 is about one mechanism: **how a
nasty-off line's open slots are split between the 68000 and the Blitter
when the Blitter may depend on nothing inside the line** (§17.3) and the
CPU's budget is fixed from line-start state (§18.3). On the hardware the
split is decided by the CPU's demand *in* the line (node012B: three
unsatisfied cycles, one released). Every line-start substitute tried —
three slots in four (rev. 1), the CPU's maximum rate (rev. 2–3), the
previous line's count (rev. 4: locks the CPU out), the previous line's gap
sequence (rev. 5: drifts in closed loop) — is wrong by a large bounded
amount in some lines: analytically the CPU may be a whole line slower or
0.65 line faster, the Blitter 36 % slower or 57 % faster, per such line.
The ε apparatus built to bound the consequence for the Oracle (per-context
error, resynchronisation points, decidability from the trace, a new
Reference trace, amendments to all three Oracle tools) grew at every
revision and was found unsound at every revision, each time for a reason
the reviewer was right about. A sixth revision of the same mechanism would
be polishing the wrong premise.

## The two ways out

**A — the 68000 and the Blitter become one process inside the line
(recommended).** The pair runs after the Copper, from published state,
the Copper's positioned writes, the walk's audio and disk slot takes, and
its own logs; inside the line it replays **the Reference's own grant
loop** over the open slots — nasty on and off exactly as node012B says,
because the monitor sees the real CPU's demand. A blit starts **at the
CPU's `BLTSIZE` position**, mid-line, with no cross-core wait (the two are
in one process), so §17.3's provisional item 4 is settled without the
blit-start measurement (the 2-per-scanline figure stays on record as
context). Consequences: the CPU's line position becomes exact in both its
dimensions except for the disclosed in-line blind spots (Copper-control
writes seen at the barrier, Paula's and the disk's one-line latency,
display-control writes moving fetch but not the budget); ε reduces to
those per-event terms, each at most one line, counted per stage from the
Reference's trace — no resync apparatus, no nasty figures in §17.6; the
Blitter's slot behaviour, line mode, fill, and the comb on the hands
(R0507) carry over from the Reference as they are. **Cost:** one fewer
independent process — the Blitter's work (11–16 % of the Reference's host
profile) stays on the CPU's core; the Roadmap's *Independent Components*
and *Components on Cores* count the pair as one component. This narrows
item 7 of the v2.0 ratification ("independent except the named schedule")
by one component; it does not touch scanline determinism, the barrier, the
merge, Denise's lag, the Copper's exactness or the Oracle's definition.
It needs a Manifest amendment (§17.3's Blitter sentences and the
provisional blit start; §18.3; §19.6's "independent process"; §17.6's
list) — proposed as **Erratum E2** in place of the one drafted in
ADR-0063 R-SK6, for your ratification, after you confirm this reading.

**B — keep the Blitter independent and charge the error honestly.** Keep
revision 5's mechanism, charge the analytic bounds on **every** nasty-off
blit line (CPU −1/+0.65, Blitter −0.36/+0.57), keep the resync apparatus
with attempt 5's repairs, build the Reference trace, amend R0513, R0514
and R0515. Consequence: on *Workbench 1.3*, which blits with nasty off
throughout, ε grows about a line per blit line and the Oracle's Progress
tolerance becomes loose enough that attempt 5's M6 (vacuous passes) is a
live risk; the demos, which mostly blit with nasty on, are less affected.
It keeps four independent components instead of three.

## What I ask

One word: **A** or **B**. If A, I first write you the five-line
restatement of the Manifest change for confirmation, then Erratum E2, then
revision 6 of the three ADRs on that basis and a sixth blind Gate 2. If B,
revision 6 applies attempt 5's findings as written and goes to a sixth
blind Gate 2.
