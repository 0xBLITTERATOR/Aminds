# R0426 (Blitter) — Gate 0 research record

**Status:** OPENED 2026-09-02 (kickoff). **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` (Family A completeness;
Family B source weighting). **Milestone:** Custom Chipset — the Blitter
is the component after Paula in the order (CIA A → CIA B → Agnus →
Copper → Paula → **Blitter** → Denise), and DS-1 prefetch (R0425,
frozen) was done before it precisely so its bus contention is modelled
against a CPU that fetches where the hardware does.

## What the Blitter is (scope to research and specify)

The Amiga blitter: a DMA engine that copies and combines rectangular
bitplane regions (AREA mode) and draws lines (LINE mode). The research
must establish, from the Authorized Technical Ground Truth (AHRM
chapter 6 blitter nodes — node0118 onward — and the register appendix):

- **Registers:** BLTCON0/BLTCON1 (minterm LF, ASH/BSH shifts, USE
  A/B/C/D, EFE/IFE fill, line-mode bits, FCI/OVF, SIGN, SUD/SUL/AUL,
  ONEDOT), BLTAFWM/BLTALWM (first/last word masks), BLTxPTH/PTL (A/B/C/D
  pointers), BLTxMOD (modulos), BLTADAT/BLTBDAT/BLTCDAT (source data
  regs), BLTDDAT (destination, the ER-class member — see below),
  BLTSIZE (H/W, the start trigger), and the ECS BLTSIZV/BLTSIZH (OUT of
  Roadmap §12 — OCS only).
- **AREA mode:** the A/B/C→D minterm pipeline, the barrel shifter, the
  fill logic, descending mode, the word masks.
- **LINE mode:** Bresenham via BLTCON1 bits, one dot per line option.
- **DMA & timing:** the blitter's use of the fixed DMA slot grid
  (R0395), its priority vs the CPU (BLTPRI / DMACON), the cycle
  sequence per word (A,B,C,D reads/writes), and BBUSY/BZERO status —
  the H-2/H-3 contention stress DS-1 was staged for.

## Inherited items this release must discharge (from the state file)

- **The odd free slots $35/$37** — the state-file DMA grid rows.
- **The slot-request scalar question** — how a blitter cycle requests a
  slot on the grid.
- **BLTDDAT's ER-class membership** (CC-27): BLTDDAT $000 is the second
  member of the "CPU reads return the last DMA data" class (DSKDATR was
  the first, R0416); the blitter release decides its CPU-read behaviour.
- **BFD / I-7** (BBUSY/BZERO = 0 at reset, sourced R0409 node0123/0126):
  the blitter release re-derives BBUSY/BZERO.

## Source plan (two-family)

- **Family A (completeness):** sweep the AHRM blitter nodes
  (node0118–011F and the surrounding chapter-6 range) and the register
  appendix under the protocol's rules — the tag-strip + newline-flatten
  discipline, and A-iv-quater for figures (the blitter cycle-sequence
  diagrams). Disposition every node.
- **Family B (weighting):** AHRM primary; the fixed DMA slot grid
  (R0395) and the arbiter (R0409/R0410/R0411) as the in-repo
  architecture the blitter plugs into; Emu68 as an approved secondary
  cross-check only.

## Dependency analysis (for the Gate Model Policy)

Genuinely NEW architecture and chipset state (a new DMA participant with
its own engine, registers and cycle sequence) — so Gate 2 escalates to
Opus (`gate-architecture-review`) and, if approved, Gate 3 to Opus.
New ADR required; ratified by Francesco before implementation (§6.3).

## Next (the focused Gate 0 work)

Read the AHRM blitter chapter under the two-family discipline and write
the verbatim research record (F-BL findings), then the ADR.
