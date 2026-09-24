# R0498 — blind Gate 2 of ADR-0045 Amendment A1

## Attempt 1 — A1 as drafted (2026-09-24, blind Opus 5) — FAIL

Verdict: FAIL, with two blocking findings the session **verified itself at
source and confirmed**, and one it had already found independently at
Gate 3. The reviewer recommends a new ADR rather than an amendment, and
sends the release back to Gate 0 (the sweep, the /LED evidence) and Gate 1
(placement, rate, arithmetic). Francesco ratified A1 while the review ran;
the findings are therefore carried to him rather than applied silently —
two of them change what he ratified.

| # | finding | the session's own verification | disposition |
|---|---|---|---|
| **B-1** | under C-AU1 the filter is bypassed for this demo, so A1 changes nothing audible here, and the Gate 0 record omitted the /LED evidence its own register row carried | **CONFIRMED before the review returned**: a host probe traces the guest driving PA1 → 1 at frame 556 (t ≈ 11.1 s) and leaving it there, while the music starts at t ≈ 19 s; measured, A1 as ratified leaves the demo's 11,272/2,965 steps exactly as they were, and forcing the filter engaged gives 0/0 | recorded in **A1.6** (written at Gate 3, before the review) and now in the record; **it is one of the two things put to Francesco** |
| **B-2** | "Figure 5-5: −30 dB by ≈ 10 kHz ⇒ 30 dB/octave ⇒ five poles" is not carried by the figure | **CONFIRMED**: calibrated the axis from the figure's own tick columns (17, 27, 37 = 5, 10, 15 kHz ⇒ 2 columns/kHz, origin at the y-axis), cross-checked against Figure 5-6's "4kHz" marker; the 0 dB top ends at ≈ 4 kHz and the diagonal meets the −30 dB **floor** at ≈ 7 kHz, and its run is six columns because there are six text rows. The figure states no order | §3b of the record rewritten; **A1.D2's derivation is withdrawn and the order goes to Francesco's ear as a convention** |
| **B-3** | the Gate 0 sweep searched "low-pass" and missed `node0117` (*"audio filter control (A500 & A2000)"* — C-AU1's real primary node), `node00F0` (*"the Amiga's 7 KHz cut-off filter"*), `node00F2` (bypass leaves the path open) and node00EE's closing sentence (*"an external filter … may be required"*) | **CONFIRMED**: a plain `filter` sweep returns nine nodes, not five | §3a added with a per-node disposition; the citation corrected from node014A to node0117 |
| B-4 | A1 did not state the placement, the rate, or the arithmetic | the implementation answers it: post-mix, at ADR-0046 D2's cadence, run **unconditionally** so attached and unattached runs stay bit-identical, the accessor left `const` and pure, the state last in the struct so no asserted offset moves | to be written into the decision text; the reviewer's §14.3 objection — a machine filter parameterised by a Platform Output tap constant — stands and is answered in the redraft |
| C-2 | the one-pole alternative was rejected "because the corpus does not carry it" while the adopted shape is not carried either | **CONFIRMED by B-2**: the asymmetry is real | both shapes become candidates under one convention, chosen by ear |
| C-6 | node00EE's bypass exists only on *"later A500 models"*, and the reference machine names no board revision | **CONFIRMED at source** | **the second thing put to Francesco**, and it may resolve B-1 entirely |
| C-4 | DDRA is 0 after reset, so PA1 reads 1 (pulled up) and a freshly reset machine boots **bypassed** | **CONFIRMED** (`am_cia.c`'s `port_read`) | to be stated in the redraft |
| C-1, C-3, C-5, C-7, C-8, M-1…M-4 | the Platform Output reconstruction question is a separate row; ADR-0045 D3's held-byte residual is undispositioned; the fixed-point contract; the instrument's description; the state's owner and the stronger regression; four minors | C-7 and M-1 applied to the record; C-5 is answered by the implementation (Q30/Q12, unity DC by derivation, 15 checks); the rest carried | see the redraft |

**What the session did NOT do:** apply B-2 and C-6 to the ratified text by
itself. A1.D2's shape and C-AU1's applicability are what Francesco
ratified, and B-2 says the shape rests on a reading the source does not
support while C-6 says the switch may not exist on the machine he owns.
Those go back to him.
