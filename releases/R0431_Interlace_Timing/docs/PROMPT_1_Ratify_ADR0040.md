# Prompt 1 — Ratify ADR-0040 with two added conditions, then implement R0431

**To:** the AI Engineering Partner following the Aminds implementation.
**From:** Francesco.
**Act:** ratification of ADR-0040 (Interlace timing) **with conditions**, followed by Gate 3
implementation of R0431 within the amended bounds.

---

## 1. Decision

**I ratify ADR-0040.** The mechanism is accepted: the three flops (`lace`, `lof`, `long_line`),
the field-length rule, the free-running NTSC line flop, and the VPOSR composition from the flop.

The independent verification I obtained confirms the mechanism arithmetically, and I record it
here so you do not have to re-derive it:

- From reset, with pre-enable NTSC fields at 262 lines, the four fields after enabling LACE end
  on **short, long, long, short** lines respectively — matching node004D verbatim.
- Field lengths 262 / 263 / 262 / 263, totalling **238,875 CCK** = 2 × 525 × 227½. ✓
- Under alternative (A) — `vpos` parity instead of the flop — the pattern degenerates to
  *long, short, long, short*, which never produces two consecutive long-line terminations, and
  the four-field total is **238,874 CCK**. This confirms F-IL3 is a derivation, not an
  assertion, and that alternative (A) is genuinely refuted by the corpus.
- The comparison/write order in D2 yields 313 lines (0..312) with no off-by-one.
- The Copper aliasing at vpos 312 is correct: 0x138 masked to eight bits is 0x38 = 56.

Ratification is **subject to the two conditions in §2**, which must be reflected in the ADR text
and in the Gate 3 bounds before implementation begins.

---

## 2. Two conditions to apply before Gate 3

### C-R1 — Add obligation 11: measure the release

Add a Gate 4 obligation:

> **11. Per-component performance measurement.** At the end of Gate 4, execute the frozen
> R0375 method (same binary, same capture, diff against the committed golden) and record the
> resulting wall clock and Amiga-speed multiple in the release's validation report.

Rationale, which you should carry into the ADR text: this release adds **two function calls per
colour clock** — 3,546,895 per second of Amiga time — on the hottest path in the machine. The
current D3 defence rests on §7.3 placing Performance fifth and on deferring measurement to "a
later, measured change". That defence was sound at 7.45×. It is no longer sound (see §3), and
the Roadmap's own per-component cadence prescribes measuring **after each component**. This is
the last component of the chipset work; the measurement is owed here.

Nothing needs inventing: the method is frozen, the binary is the same.

### C-R2 — Step (0) becomes publish-on-change

Amend D3 so that the bus holds a copy of the last published LACE value and calls
`am_timing_set_interlace` **only when the value differs**, instead of unconditionally every
colour clock.

Before implementing, **verify and state in the ADR** that this preserves every property D3
currently claims. My analysis says it does, but the verification is yours to make and to record:

- **"No invented latency"** — preserved: `lace` equals BPLCON0 bit 2 at every colour clock,
  because the only instant at which they could diverge is the instant the bit changes, which is
  exactly when the setter is called.
- **The defence against ADR-0025 Alternative C** — preserved: D3 argues the mirror "cannot
  drift because it is refreshed unconditionally on every colour clock". Restate the argument on
  the correct invariant: what matters is that the mirror equals the source **at every colour
  clock**, not that the write happens at every colour clock. The refresh frequency was the
  mechanism, not the property.
- **Direction** (participant → clock input) — unchanged.
- **C-IL1** (consulted only at the wrap) — unchanged.

Also add publish-on-change to the D3 alternatives list as a **sixth** alternative, evaluated
rather than absent. If your verification finds a property it breaks, say so and keep the
unconditional call with the reason recorded — but the alternative must appear in the record
either way.

Add to the mutation list: **the change-detection copy not updated after publication** (LACE
would then be published once and never again).

---

## 3. Why these two conditions, and what comes next

Yesterday I re-ran the frozen R0375 method on a build **without Denise**. The result was
approximately **0.80× real Amiga speed**.

Placed against the measurements already in the record:

| | Wall clock | ns/CCK | Speed |
|---|---|---|---|
| R0375 — CPU + memory | 5.095 s | 37.8 | 7.45× |
| R0426 — + Agnus, CIA | 20.788 s | 154.2 | 1.82× |
| **Yesterday — without Denise** | **~47.5 s** | **~352** | **~0.80×** |
| 1.0× threshold | 38.000 s | 282 | 1.00× |

Everything that landed after R0426 costs roughly **198 ns/CCK — more than Agnus and the CIAs
combined** — and that is measured with Denise absent.

**This is not a performance problem in the Manifest's own terms.** Manifest §4.5.1 and §17.7
classify frame pacing, DMA slot timing, Copper timing and input responsiveness as requirements
of **Historical Fidelity**, explicitly not as optional optimisation. A machine that cannot hold
real time is not slow; it is historically unfaithful. §7.3 places Historical Fidelity **first**.

So the argument that currently protects step (0) — Performance is fifth — now points the other
way, and that is why C-R1 and C-R2 are conditions rather than suggestions.

**What happens after this release:** once R0431 is frozen, I will give you a separate prompt
dedicated to the performance problem — attribution of the ~198 ns/CCK across the engines that
landed after R0426, the held reserve (`-O3`, `-mcpu=cortex-a72`, LTO), and a proposal for one or
more performance-increment milestones. **Do not start that work now.** Do not widen R0431's
scope to include optimisations. Manifest §5.3 and §33.3 govern: out-of-scope changes are not
introduced silently.

Two things I do ask you to do now, because they are cheap and they feed that later work:

- Record the R0426 measurement (1.82×) and yesterday's (~0.80×) as the first entries of the
  Roadmap's per-component cadence, noting that they **supersede** the interim 7.45× figure that
  `Aminds_Bare-Metal_Multi-Core_Exec_v1.4` §4.3 cites as its dated reference.
- If, while implementing, you notice anything in the touched files that looks like the same
  pattern — an engine ticked unconditionally with no entry gate — **note it in the release
  notes and change nothing**. It is evidence for the next prompt, not work for this one.

---

## 4. Remaining observations — Gate 3 and Gate 5, not blocking

Apply these within the release, but they do not gate the start of implementation:

- **Obligation 6 depends on an open hypothesis.** It asserts CIA-B's HSYNC-derived TOD ticks 313
  times in a 313-line field. The TOD wiring of both CIAs is registered as **hypothesis H-9** in
  the live register, with the CIA release as its discharge trigger. Name H-9 as a dependency in
  obligation 6 and mark the obligation conditional on its discharge. This is the same class of
  defect attempt 3 found in C-IL6: building on something whose status was not stated.
- **Two sweep gaps.** Add to the Gate 3 sweep: (a) `frame` used as a temporal proxy — C-IL5
  changes what it counts, and under LACE = 1 fields and frames diverge; (b) the literals
  **70,824** and **59,605**, since `AM_TIMING_CCK_PER_FRAME_*` are being re-documented as the
  short field's and both numbers appear in suites and messages.
- **NTSC long fields are not a fixed CCK total.** A 263-line NTSC field is **59,832 or 59,833
  CCK** depending on the line flop's entry phase; only the four-field total is invariant.
  Obligation 3 is correct to assert the cycle total rather than a per-field figure — say so
  explicitly, so no implementer adds a per-field assertion that passes half the time. It is also
  a good mutation catcher.
- **Separate assertion rewrites from comment corrections.** "Claim corrections" currently covers
  both. `test_denise_playfield.c` has genuine **assertion** changes (the `LOF = 0 PERMANENTLY`
  assertion, and the BPL1PT / 640-pixel oracles becoming field-dependent). That is a change to
  validated behaviour under §7.7 and §34.8, mitigated by the assertion's own "until the
  interlace release" wording but not erased by it. Give it its own line in the release document.
- **Status-propagation precedent.** D3 propagates the setter's status citing "the file's own
  style". `am_memory.c` repeatedly **discards** statuses with a written-out structural
  unreachability argument, and the situation here is identical — the setter fails only on NULL
  or uninitialized, both already rejected at `am_bus_init`. Two opposing precedents exist in the
  repository; pick one and record why. (Under C-R2 the call becomes rare, which weakens the cost
  argument on both sides — decide on correctness grounds, not cost.)
- **At Gate 5, produce a clean ratified text.** The current document interleaves three review
  cycles with the decisions: following D5 requires decoding *attempt 2: B-3 → attempt 3: struck*,
  and D6 is a single ~2,000-word paragraph with fourteen inline annotations. Manifest §7.4 and
  §8.3 require a decision to remain understandable independently of its author, and Roadmap §3
  requires every release to stay understandable to this project's own human owner **today**.
  Move the full attempt history to `releases/R0431_Interlace_Timing/docs/adr_history.md` — it is
  already preserved in the three `gate2_review_attemptN.md` files — and leave the ratified ADR
  as decisions, alternatives, consequences.

---

## 5. What I want back before you start

State back, in no more than fifteen lines:

1. your verification verdict on C-R2 — does publish-on-change preserve every property D3 claims,
   and if not, which one it breaks;
2. the exact amended text of D3's step (0) and of the D3 alternatives list;
3. the text of obligation 11;
4. confirmation that R0431's scope is unchanged apart from these two conditions — no
   optimisation work enters this release;
5. anything in this prompt you believe is wrong.

Then proceed to Gate 3 implementation within the amended bounds.
