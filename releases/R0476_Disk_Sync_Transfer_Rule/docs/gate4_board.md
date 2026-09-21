# R0476 — Gate 4, on the board: a demo runs

**2026-09-21.** Image `r0480-session`, run by Francesco. **Criterion D11 —
*"on the board, a demo actually renders"* — DISCHARGED.** His words: *"il disco
è cambiato e la demo è partita."*

## What this is

**The first Amiga demo to run on Aminds.** Capricorn One (Cydonia), on the
Raspberry Pi 4, from a diskette changed while the machine was running.

Until 2026-09-20 every demo stopped at its first screen. The cause was one
ratified interpretation of node0195 — *a word equal to DSKSYNC is a SYNC MARKER
and is never transferred* — which meant no `$4489` ever reached a guest's DMA
buffer, so a trackloader scanning a raw track for sector marks scanned for ever.
The AHRM refutes that rule in three independent places, and node0192 calls the
method it breaks *"the recommended method of reading from the disk"*.

## The route it took, which is itself the evidence

The demo did not boot from a cold start. It was reached by **chaining three
releases in one session**, and each link shows in the capture:

1. **R0478** named `Wb13_1.adf` at build time; the banner carried
   `disk=Wb13_1.adf`, so the sitting is attributable.
2. **R0479** changed the diskette with **Ctrl + Left-Amiga + Left-Alt**, on a
   running machine: `[R0479] disk change requested: Capricorn One (Cydonia).adf`
   … `[R0479] inserted:`.
3. **R0475** reset the machine with Ctrl-Amiga-Amiga so the demo's own bootblock
   could run — a demo cannot start from an already-booted Workbench.

**Workbench's complaint was the proof that step 2 worked.** On the swap it said
*"Error validating disk — key 880 checksum error"*, and that is correct: block
880 of Capricorn One is **not** an AmigaDOS root block. Verified on the image
rather than assumed — `type=202115593`, `sec_type=218958603`, checksum sum
`0xc8c6c7bd`, against the control `Wb13_1.adf`'s `type=2`, `sec_type=1`, sum
`0x00000000`. The first bytes of the block are `0c 0c 0a 09 09 09 …`: demo data,
not a filesystem. **Workbench saw the new medium, read its root block and judged
it correctly** — which is exactly what a real Amiga does with a custom-format
diskette, and is the signal that DSKCHANGE reached the guest.

## What the host predicted, and what it could not

**Predicted here, before the board saw it** (`tools/research/run_guest_host.c`):
the demo would leave the `$67A` scan loop, seek well past cylinder 1, stop its
motor and open a four-bitplane display. The host reached cylinder 42.

**What the host could not tell us, and is why this sitting existed:** whether it
*looks* right. That is Francesco's judgement and no harness has it.

## Still outstanding from this sitting

- **B3**, `ratio=` while the demo runs — **the first real-software performance
  number this project has** (R-PERF1). Workbench at idle is the light case.
- Whether it renders correctly, in his own eyes.
