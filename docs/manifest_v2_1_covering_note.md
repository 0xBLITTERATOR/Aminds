# Manifest v2.1 and Roadmap v2.1 — covering note

**PROPOSED 2026-10-02; awaiting Francesco's ratification.** v2.0 governs
until then.

## What he asked, and what he confirmed

After six blind Gate 2 reviews of the Scanline Skeleton's first three
ADRs failed on one point, Francesco chose **A** (the 68000 and the Blitter
one process; the sixth review found that pair sound) and then **A2**: the
Copper, the audio and disk DMA engines and Agnus's slot arbitration join
it — **one bus process**, the Frozen Reference's bus loop kept whole,
with Denise, Paula's output, the peripherals and presentation as the
line-granular independent processes. He confirmed a ten-line restatement
and two readings: the bus process's cycle-identity with the Reference is
a **measured property**, not a constitutional constraint; **Denise stays
independent**, one line behind, the `CLXDAT` two-line latency disclosed.

## Why — the record, in one paragraph

Every line-start substitute for the 68000's in-line demand gave the
Blitter–CPU nasty-off share a large error in some lines (analytically a
whole line slower or 0.65 faster for the CPU), and once the 68000
observed anything one line late its program-time displacement
accumulated without a resynchronisation anyone could state exactly; the
Oracle's tolerance was either not an upper bound or empty on *Capricorn
One*, whose CPU polls the beam 664 times a field. Measured on the
Reference's golden runs: no title of the acceptance set reads `CLXDAT`,
`DSKBYTR` or `SERDATR`; all three run a disk loader throughout
(`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`). The
honest machine is the Reference's bus loop plus the processes the
Deterministic Temporal Parallelism research found could move.

## What changes, and what does not

Changed: §4.4's note on colour-clock determinism (a measured property
inside the bus process), §13.5, §15.6, §17.2, §17.3 (schedule, blit
start, positions, no cross-core wait, no per-line budget, the tie-break),
§17.5, §17.6 (the disclosed list reduces to `CLXDAT`'s latency, Paula's
output lag and input at the barrier), §17.8 (ε = 0), §18.3 (per-slot
arbitration inside the bus process), §19.6, §20.3, §20.4, §34.6, the
Timing Fidelity Doctrine, Appendix A. Roadmap: the Scanline Skeleton's
content, the Independent Components' list, the SMP go/no-go's dependency
graph and the headroom stated in advance (≈ 1.4–1.5× on bus-bound titles).

Unchanged: the Frozen Reference and its ADR record; scanline determinism
as the contract; the barrier; Erratum E1; the Oracle's definition and
tools; the acceptance set; the priority orders; milestone names and order.

## What Francesco is asked to ratify

1. Manifest v2.1 as written (the revision entry lists every section).
2. Roadmap v2.1.
3. ADR-0063/0064/0065 at revision 7, after their seventh blind Gate 2.

## What was not done

No `src/` change. The bus process is the Reference's code; the first
implementing release copies it, not before ratification.
