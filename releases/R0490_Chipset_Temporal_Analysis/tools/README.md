# R0490 tools — the chipset dependency instrument

Research only; no `src/` change. Base commit `7c2b7987`.

- `run_chipdep.c` — a harness over the public machine API and the bus
  trace. `am_chipset.c` is compiled with
  `-Dam_memory_storage_read16=dtp_sread16 -Dam_memory_storage_write16=dtp_swrite16`
  so that every DMA-side chip-RAM access (bitplane, Copper, sprite, audio,
  disk, blitter A/B/C/D and line mode's dot through `blt_pt[3]`) passes
  through the harness's wrappers, which record it and call the real
  accessor; the CPU's accesses come from `AM_BUS_TRACE_CYCLE` records
  drained per step. Events are merged in machine-time order per step (DMA
  before the CPU at the same clock). Per chip-RAM word it keeps the last
  writer/reader and clock; it reports RAW and WAR distances between
  participants in buckets, accesses per frame per participant, blitter busy
  step-clocks, the Copper's MOVE/WAIT/SKIP (decoded from its own fetches),
  every custom-register write (CPU by bus trace; Copper by decode) and read
  (CPU) per offset, ESYNC cycles and CIA accesses. Revision 2 (after the
  first blind review): an access matching two engines' pointers is
  AMBIGUOUS — counted per pair, excluded from the distance tables (the
  Copper decode still follows it, to stay in phase); the blitter's pointers
  are matched only while it is busy; CPU byte accesses are counted and
  excluded; the blitter's self-RAW, DMACONR reads by `blt_busy`/`blt_zero`
  (sampled at the step's end), CPU writes to $040–$074 in a step busy at
  both ends, and busy steps with BLTPRI set are reported. Revision 3 (after
  the second review): the Copper's IR1/IR2 phase is taken from `cop_state`
  recorded at each fetch (FETCH1 = IR1, FETCH2 = IR2) instead of a private
  flag; an ambiguous read is resolved at the step's end to the one
  candidate whose pointer moved off the address, and only the remainder
  is excluded; Copper MOVEs to $040–$074 while `blt_busy` are counted.
  Revision 4 (after the third review): a bitplane pointer is a candidate
  only for a plane BPLCON0's BPU admits; a read still unresolved at the
  step's end STAMPS the word as read by `amb` (so a later write measures a
  WAR against it, row `amb->X`) instead of being dropped; the frame bucket
  is 70,824 (a PAL frame; it was 70,908); the sub-line buckets print raw
  counts. Two edges of the BPU rule, stated: at BPU = 7 the rule admits
  six planes where the fetch engine fetches none, and it does not test the
  DDF or vertical windows, so a plane below BPU can still be a stale
  candidate (the late resolution then decides). Revision 5 (after the fourth review): an "EXACT category totals"
  line for the register writes (CPU and Copper, by category, and the
  crossings) so the document need not sum rounded cells; the destination
  of every ambiguity resolved at the step's end; every cross-participant
  event within a line printed with its distance, address and clock (cap
  4,096 from revision 7, was 64; the total is printed regardless); an unresolved read takes part in RAW as reader `amb` as well as
  stamping the word.
  Revision 6 (after the fifth review): raw counts on every bucket; the kind
  of every sub-line write (`blt_d_addr` / `blt_pt[3]`, BLTCON1 LINE); raw
  BLTSIZE writes and DMACON writes while a blit is in progress (CPU, step
  busy at both ends; Copper); a Copper fetch is decoded unless the
  step's end resolved it to another engine (an unresolved `cop_pc`
  candidate is still decoded).
  Revision 9: the raw count of Copper MOVEs below $080 by offset.
  Revision 12: among busy steps (busy at both ends), those ending with a D
  word latched (`blt_d_pending`) and those in line mode (BLTCON1 LINE).
  Revision 13: every late resolution's winner/loser pair; the line-mode
  busy steps that also end latched (the joint count); DMACONR reads made
  inside a step that changed `blt_busy` or `blt_zero` (the ones the
  step-end classification can misplace); the CPU byte accesses split into
  reads and writes.
  Revision 15: the transition-step DMACONR reads split by the column they
  were binned into; the unlatched busy step ends split by cause (line mode
  / source-less D-only / sourced with a padded cycle / other).
  Revision 16: the transition-step DMACONR reads also split by which flag
  moved in the step (only `blt_busy`, only `blt_zero`, both).
  Revision 17: the joint column × flag table of those reads; BLTSIZE steps
  whose blit has BLTDMOD ≠ 0 with width and height above 1; BLTSIZE steps
  in which BZERO was set and cleared inside the same step.
  Inputs: the ROM at `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`;
  the Workbench diskette at `/home/francesco/Amiga_Floppy/Wb13_1.adf`; the
  demo `Capricorn One (Cydonia).adf` in the session's scratch directory
  (`scratchpad/demo/`, not in the repository — a copy of Francesco's own
  image, read in place).
  Build: every `src/machine` source except `am_engine_profile.c` with
  `-std=c17 -O2 -DNDEBUG -I include`, `am_chipset.c` with the two `-D`
  above, plus `run_chipdep.c`; run
  `run_chipdep <rom> <adf> <END_FRAME> <FROM_FRAME>` — the third argument
  is the frame the run STOPS at (exclusive), not a count; a run whose end
  is below its start exits 0 with an empty capture. The five windows,
  verbatim:
  `run_chipdep $ROM "$DEMO" 10250 9250`, `run_chipdep $ROM "$DEMO" 9000 7000`,
  `run_chipdep $ROM "$DEMO" 2300 2236`, `run_chipdep $ROM $WB 4500 3500`,
  `run_chipdep $ROM $WB 1500 500`.
  Windows used: `docs/chipdep_*.txt` (demo 9250–10250, 7000–9000,
  2236–2300; Kickstart 1.3 + Wb13_1.adf 3500–4500, 500–1500). The ROM and
  the disk images are read in place and are not in the repository.
