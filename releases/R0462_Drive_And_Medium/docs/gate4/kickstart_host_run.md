# R0462 Gate 4, specification §7.2 — Kickstart 1.3 on the host, with a diskette

**Run 2026-09-16, on this release's merged library. Outside `verify`** (the
ROM never enters the tree). Nothing here was measured on hardware: §7.5's
board sittings remain Francesco's alone.

## What was run, and with what

| | |
|---|---|
| instrument (medium) | `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c` — `ks_dryrun.c` plus the medium and the five figures §7.2 asks for |
| instrument (control) | `research/Historical_Boot_Readiness/tools/ks_dryrun.c`, **unmodified**, exactly as ADR-0055 D6 requires |
| built | `gcc -O2 -Wall -Wextra -I include -o ks_disk_run <file> <build>/libaminds_machine.a -lm` |
| ROM | `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, 262,144 bytes, sha256 `ee05862d8102a084…c113ca53` — **read in place, never copied, no byte of it below** |
| diskette | `/home/francesco/Amiga_Floppy/Wb13_1.adf`, 901,120 bytes, sha256 `921ccb7e662e0c28…ad6dc4c5` — **read in place, never copied, no byte of it below** |
| insert | `am_machine_disk_insert` after `am_machine_reset`, before the first step (ADR-0061 D6) |

## The control — ADR-0055 D6's GO, re-run with no diskette

`ks_dryrun.c` unmodified, 500 PAL frames, ~60 s of host time. Frame 500:

```
stopped=0  dsk_len=4000  bplcon0=0302  diwstrt=0581  pra=FC  pc=FC072C
```

Every clause of D6's GO holds, and the PC is **not** parked at `$FC0F94`.
D6's GO therefore survives this release: a DF0 that is present, empty and
now **mechanically real** (a head at cylinder 0, a change latch, a motor)
answers the strap exactly as the constant sense lines did.
Evidence: `ks_host_nomedium_500.log`; the hand it draws:
`screen_hand_nomedium_f500.png`.

## The run with a diskette — 9,000 PAL frames (180 s of Amiga time)

Evidence: `ks_host_medium_9000.log`, ~11 minutes of host time.

**The five figures §7.2 asks for**, at frame 9,000:

| figure | value |
|---|---|
| DSKBLK | **131** |
| DSKSYN | **0** |
| INDEX (CIA-B ICR FLAG edges) | **1** |
| INDEX (drive rotation past word 0) | **300** |
| head cylinder / side | **8 / 0** (highest cylinder reached: **71**; 2,000 steps) |
| DSKLEN values entered | `0000` ×1, `4000` ×132, `9CBE` ×131 |
| `bad_sectors` | **0** |
| `generation` | **0** (the guest wrote nothing; see §7.3) |

**DSKSYN = 0 is not a defect and was checked**: `DSKSYNC` stays `$0000` and
ADKCON reads `$1100` all run — **WORDSYNC (bit 10) is never set**, so
Kickstart 1.3's trackdisk never asks for a sync interrupt on this path. Every
transfer is a read: `$9CBE` has DMAEN set and bit 14 (WRITE) clear.

**The two index counts differ for a stated reason.** The FLAG count is the
guest-visible one and undercounts by construction — reading the ICR clears
the latch, so an index falling while the bit is already set leaves no edge.
Kickstart enables the CIA-B FLAG interrupt once and never reads it again
here, so exactly one edge is seen. The rotation count (300) is the physical
figure and is what the drive actually produced. Both are reported rather
than one being chosen.

**What the machine did**, from the log: first step at frame ~175, the change
latch cleared by that step (`chng` 1 → 0, I-DM1), the motor latched on at
SEL0\*'s edge, the first track read completing at frame ~225, then 131 track
reads with the head ranging over cylinders 0–71 on both sides. **Disk
activity ends between frames 3,100 and 3,200**; the motor stops, and from
frame ~5,000 the machine sits in exec's idle STOP at `$FC0F94` with nothing
armed — an idle machine, not a stalled one (`dsk_len` is the disarmed
`$4000`).

**All 131 reads were structurally correct**: `bad_sectors` stayed 0, no read
was retried indefinitely, and DOS ran command after command out of the
diskette. The medium the model handed back after 9,000 frames is
**byte-identical to the file on disk** (sha256 `921ccb7e…`, compared) and
`unadf` mounts it and lists its volume.

## The GO frame count, fixed here — 6,000 frames

§7.2 left this figure owed at Gate 3/4 and it is fixed now, from the first
real runs, as **6,000 PAL frames (120 s of Amiga time)**:

- the boot's **last disk activity falls between frames 3,100 and 3,200** —
  measured, not estimated, in the 9,000-frame run;
- nothing whatever happens between frames 3,200 and 9,000: the counters are
  identical at 5,000 and at 9,000. The boot has finished doing what it is
  going to do long before the budget;
- **6,000 is 1.88× the measured figure**, which absorbs a slower guest path
  (a re-read, a retry, a different image) without being so generous that a
  real stall would hide inside it. A budget below ~3,500 would fail runs
  that are merely slow; one above ~9,000 would stop being a bound at all.

## The pre-declared GO is NOT discharged, and the reason is not the disk

§7.2's GO is *"Workbench 1.3's screen drawn from `Wb13_1.adf`"*. **It was not
drawn**, inside the budget fixed above or at any point up to 9,000 frames,
and this is reported as a **NO-GO** rather than reinterpreted.

What is on screen from frame ~550 onward is an AmigaDOS screen in the
Workbench 1.3 palette (`color0=05A` blue, `color1=FFF` white, orange
present, ~7 distinct colours) carrying the boot's text — but **the text
raster is sheared**: each line's pixels drift diagonally instead of sitting
in rows (`screen_dos_text_f9000.png`).

Three things separate this from a disk fault, and they are the reason it is
recorded here rather than acted on:

1. **The disk side is demonstrably healthy** — 131 structurally valid track
   reads, `bad_sectors` 0, the medium byte-identical, and DOS itself loading
   and running commands off the diskette for 3,200 frames. Corrupted sector
   data would give garbled glyphs, not a geometrically sheared raster.
2. **The same instrument renders the ROM's own hand screen correctly**
   (`screen_hand_nomedium_f500.png`) — the disk, the hand and the sheared
   text all come through one display sink, and only the guest-drawn screen
   shears. The instrument is exonerated.
3. The screen that shears is the **first non-ROM screen this project has
   ever drawn**: `BPLCON0` reads `$0302` with LACE set and the copper
   rewriting it per line, a configuration no earlier release exercised.

> **Correction note added 2026-09-16 by R0465's Gate 0. R0462 is frozen, so
> item 3 above is left standing and corrected here rather than rewritten.**
> Both of its claims are false, and R0465's register snapshot falsifies them.
> `AM_CHIPSET_BPLCON0_LACE` is bit 2 (`0x0004`), which `$0302` does not set;
> `$0302` is only the end-of-list value with BPU = 0, and the screen itself
> runs at `BPLCON0 = $A302` (HIRES, BPU = 2). The Copper writes BPLCON0
> **twice per frame**, not per line. Interlace is not involved. Items 1 and 2
> stand, and so does the disposition below: the finding is the display path's,
> and it is now **R0465**, whose Gate 0 has found the cause — ADR-0026 D3's
> fetch-stop rule fetching 39 words where Kickstart's 80-byte row needs 40.
> See `releases/R0465_Guest_Raster_Shear/docs/research_gate0.md`.

**Disposition:** a display-path finding, owner Platform Output, not R0462's
to repair (§6.5). It is registered in the specification with its trigger.
**§7.2's GO stays owed** until that finding is resolved and the run repeated;
G1–G4, I-DM3, I-DM4 and I-DM5 stay exactly as ADR-0061's Register carries
them, as §7.2 says a GO would not have discharged them either.

## Sampling limitations, stated

- DSKBLK/DSKSYN are 0 → 1 edges of INTREQ bits 1 and 12 sampled once per
  machine step. A raise and a clear inside one instruction would be missed;
  neither interrupt can be raised and cleared by a single instruction, so
  the counts are exact for this run.
- The rotation index count is sampled per step: a step longer than 112
  colour clocks that spans word 0 entirely would be missed. The machine's
  long steps here are STOP instructions, during which the counter is still
  sampled every step, so no revolution is lost.
