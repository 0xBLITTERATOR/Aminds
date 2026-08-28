# R0413 — Audio DMA Implementation Specification (binding)

Authority (§11.1): ADR-0029 (Accepted subject to ratification,
rev 4 + condition pass) + the design rev 4. Where this names a
decision or a value, do not re-decide it. Four Gate 2 reports and
the attempt-4 simulator (`../docs/evidence/sim4.py` — re-runnable)
are the record.

## S-1 Chipset state
ADR D1 verbatim: THIRTEEN fields ×4 channels (`aud_lc` u32 under
`AM_CHIPSET_BPL_PT_MASK`, `aud_len/per/vol/dat` u16, `aud_ptr` u32,
`aud_lencnt/percnt/outbuf` u16, `aud_state/dr/dmasen/intreq2` u8)
+ `adkcon` u16. State encoding = the figure's sq2-0 codes: IDLE=0
(CC-23), DMA_START=1, OUT_HI=2, OUT_LO=3, FIRST_DISCARD=5; codes
4/6/7 unreachable. All reset lines explicit, all zero. dmasen's
rule per D1 (m-11). The ELEVEN machine_state_equal memcmps need no
edit — verify, don't assume.

## S-2 Registers — 26 rows in the ONE decode table
AUDxLCH/LCL composing pairs ($0A0+16x); AUDxLEN/PER/VOL direct
stores; AUDxDAT store + the machine event (manual entry
000→010 on /AUDxON·/AUDxIP; holding-latch reload otherwise);
ADKCON $09E SET/CLR; ADKCONR $010 read. W-only reads → placeholder.

## S-3 The engine (`aud_tick`, BEFORE the CIA/VERTB derive block — ADR D7)
D2's arc table VERBATIM (including the SRC-6 action in the 101→010
row and SRC-5's literal attach gate) + D9's service rule (re-raise
in state 001, evaluated at the moment of service — M-10's pin) +
the fetch service at slot $0D+2x (restart via dmasen first; NULL
storage → pending). AUDxON = DMAEN·AUDxENx; AUDxIP read live per
channel per arc; AUDxIR → the `changed` path (derive same CCK).
Attach per D4: pbufld1's three sites for volume, pbufld2 for
period, into the next channel's stores. Ordering contracts per D7
(register writes seen at N+1; channel order free).

## S-4 No arbiter, trace, bus or router change
Structural (odd slots below the DDF clamp). check_bus_discipline
all three checks (storage sextet only).

## S-5 Acceptance tests — new `tests/machine/test_audio_dma.c`
Design §5's nine groups verbatim, with the corrected observables:
group 3's cadence per D9 (N≥3; pointer sequence A…A+2(N−1) then A;
first pass outputs 2…N; lenfin+restart at W(N)'s boundary; AUDxIR
2·PER later) and the N=2 edge as its own disclosed case; group 4's
arrival-counting and delayed AUDxIR; group 5's chaining (old block
completes, next restart reads the new LC); group 7's manual mode
with the literal exit; group 8's attach with SRC-5's per-word
observable; group 9's casualty — `test_agnus_skeleton:848`'s exact
INTREQR==VERTB assertion WILL break: repair minimally (the R0411
park precedent: mask AUD bits into the expectation or park the
channels), count-preserving, REPORTED. sinewave.asm end-to-end
(LEN 4, PER 447, VOL $40) and node00DA's 16-word table as SEPARATE
vectors. Register in CMakeLists under verify.

## S-6 Regression discipline
`cmake --build build --target verify`: 26,614/0 before; after —
every prior suite unchanged EXCEPT the justified agnus_skeleton
repair (reported), plus test_audio_dma fully passing. Smallest
Correct Change; C99 house style with node/F-AU citations.
