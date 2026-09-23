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
  counts.
  Build: every `src/machine` source except `am_engine_profile.c` with
  `-std=c17 -O2 -DNDEBUG -I include`, `am_chipset.c` with the two `-D`
  above, plus `run_chipdep.c`; run
  `run_chipdep <rom> <adf> <frames> <from_frame>`.
  Windows used: `docs/chipdep_*.txt` (demo 9250–10250, 7000–9000,
  2236–2300; Kickstart 1.3 + Wb13_1.adf 3500–4500, 500–1500). The ROM and
  the disk images are read in place and are not in the repository.
