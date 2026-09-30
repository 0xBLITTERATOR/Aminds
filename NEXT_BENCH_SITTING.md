# The next target session — *State of the Art* (R0504)

**2026-09-29.** Manifest v2.0 is in force; the Frozen Reference milestone is open;
this is its step (2) for the first acceptance title. On the host the demo
now shows its dancers in every scene (the LINE-mode D write follows USEC,
R0504, ratified today). **One image, one boot, one question: do the dancers
appear, in every scene, with the music, and does `ratio` stay stable?**

## 1. WORK ON COPIES

As always: the card's images are yours; the demo does not write to disk.

**FIRST, copy the demo onto the card** — `/aminds/disks/` currently holds
only the Workbench images (the boot of 2026-09-30 listed `BB_WB13_1.adf`,
`Wb13_1.adf`, `ORIGINAL_Wb13_1.adf` and refused the load with `fr=4`, file
not found, so Kickstart waited for a diskette). From
`/home/francesco/Amiga_Floppy/` copy, with exactly this name, spaces and
parentheses included:

    State of the Art (Spaceballs).adf

(and *Capricorn One (Cydonia).adf* too, if you want it back on the card).
The image names the diskette at configure time and reads it from there.

## 2. Build and copy

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0504-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf"
cmake --build build-rpi4-kickstart -j4
```

Copy `build-rpi4-kickstart/kernel8.img` to the card's FAT boot partition
(the image already built here is 872,148 B; the UART banner reads
`r0504-bench`).

## 3. The session

1. Power on; the banner names the image. The demo boots by itself from the
   named diskette — nothing to type.
2. Watch and listen to the end (about 4 min 15 s on the host; the end screen
   is a static text page). Note, per scene: dancers visible or not; anything
   that looks wrong to your eye (the host shows grainy textures behind the
   dancers, streaks in the white-dancer scene at ≈ 2:10–2:30 — tell me
   whether the real thing / Amiberry looks the same).
3. Capture the whole UART status stream; the `ratio` column is the trace.

## 4. Outcome record

Paste the capture and your notes; R0504 freezes on them, or opens the next
step-(2) release on what you saw.

## 5. Known and NOT faults

- Grain behind the dancers and stripes in the first dancer scene come from
  plane pointers the demo computes itself — possibly its intent; not a
  known fault of the machine.
- The crackle heard at `r0498-bench` belongs to the demo's own material
  (2026-09-24 reading); the gaps are gone since R0496.
