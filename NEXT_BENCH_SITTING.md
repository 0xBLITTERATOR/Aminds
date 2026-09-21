# The next bench sitting — two releases, one session

**2026-09-21.** Written so one session settles both. Read §0; it is short and it
is what decides whether the session is worth taking.

---

## 0. What is waiting for you, and why it is two images

| | release | what it proves | image |
|---|---|---|---|
| **A** | **R0475** | Ctrl-Amiga-Amiga resets the machine and the keyboard survives — **and `ratio=` stays at 100 across the reset**, which is what failed last time | `r0475-reset2` |
| **B** | **R0476** | an Amiga **demo runs**, which it could not before | `r0478-demo` |

**They are two builds because they load two different diskettes**, and the
banner now names the diskette as well as the image — so a capture can never be
attributed to the wrong disk. Do **A** first: it is short, and it re-uses the
diskette already on the card.

**Nothing electrical has changed.** Same bench, same wiring, same grounds as
your last sitting. Keyboard plugged into the Pico. **Do not reflash the
RP2040** — the `.uf2` is untouched by all of this.

---

## 1. Before anything: get the current tree

```sh
cd /home/francesco/projects/Aminds
git pull
```

Everything below is built from that.

---

## 2. Sitting A — the reset (R0475)

### Build and copy

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0475-reset2
cmake --build build-rpi4-kickstart -j4
```

Copy `build-rpi4-kickstart/kernel8.img` onto the card's FAT boot partition,
replacing the one there. **The diskette on the card stays as it is** —
`Wb13_1.adf`, which is this build's default.

**The banner must read:**

```
=== Aminds IMAGE: r0475-reset2 [... disk=Wb13_1.adf] ===
```

If it still says `r0475-reset`, you are running the image that failed, and the
sitting cannot settle anything.

### What to do — one gesture

Boot, let it settle past `t=15s`, press **Ctrl + Left-Amiga + Right-Amiga**,
then keep the capture running for **60 more seconds** and **type something**
partway through.

| # | look for | why it decides |
|---|---|---|
| **A-a** | a line reading `MACHINE TIME REWOUND (reset)` | the loop now says a reset happened instead of leaving it to be inferred |
| **A-b** | the **next** `t=` line within a few seconds, not after a minute of silence | the status window was stale; 75 s of the last capture had no lines at all |
| **A-c** | **`ratio=` back to 100** within a window or two, and staying | **this is the whole sitting.** Last time it sat at 115–126 for a full minute: the governor had stopped pacing |
| **A-d** | it still returns to the insert-disk hand, and typing still works | the fix must not undo what already passed |

`uart_rx_overruns=2` is **expected and not a fault** (R-RS6, the SD-card load).

---

## 3. Sitting B — a demo actually runs (R0476)

### Put the demo on the card

Copy the demo `.adf` into `/aminds/disks/` on the card. **Do not rename it** —
that is the whole point of R0478. Leave `Wb13_1.adf` there too; both can live on
the card now.

*(If you unzip it on a Mac, the card will also get a `._Name.adf` file. Harmless
— it is ignored — but do not name it in the flag.)*

### Build and copy — note the NEW flag

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0478-demo \
      -DAMINDS_DISK_IMAGE="Capricorn One (Cydonia).adf"
cmake --build build-rpi4-kickstart -j4
```

**The name in the flag must match the file on the card exactly**, spaces and
capitals included. Copy `kernel8.img` to the card as before.

**The banner must read:**

```
=== Aminds IMAGE: r0478-demo [... disk=Capricorn One (Cydonia).adf] ===
```

**If it says `disk=Wb13_1.adf` the flag did not take and you are testing
Workbench.** That is the one check that makes this sitting attributable.

### What to expect, and what each outcome means

| # | look for | meaning |
|---|---|---|
| **B-a** | `[R0463] storage: loaded Capricorn One (Cydonia).adf bytes=901120` | the card and the flag agree |
| **B-b** | the drive **seeks well past cylinder 1** and the motor eventually stops | it is loading. On the host it reached **cylinder 42** |
| **B-c** | **something appears on screen beyond the first frame** | this is the release. On the host the demo opened a **four-bitplane** display with blitter and vertical-blank interrupts live |
| **B-d** | `ratio=` while it runs | the demo is a far heavier workload than Workbench; **a ratio below 100 here is a finding, not a fault** — record it, it is the first real-software performance number this project has |

**What the host CANNOT tell us, and is why this sitting exists:** whether it
**looks right**. The harness has no display sink. Colours, scrolling, sprites,
music — all of that is yours to judge, and a capture plus what you see is the
evidence.

**If it hangs again**, the status line names the wait: a `pc=` pinned at the same
address across several lines is the loop it is stuck in, and that address alone
is usually enough to disassemble it here.

---

## 4. Outcome record

| case | outcome | notes |
|---|---|---|
| A-a `MACHINE TIME REWOUND` | | |
| A-b no long silence | | |
| **A-c `ratio=` back to 100** | | |
| A-d reset + typing still work | | |
| B-a the demo diskette loads | | |
| B-b it seeks and the motor stops | | |
| **B-c something is on screen** | | |
| B-d `ratio=` under a demo | | |

**No row above has an expected value that is also the signature of a broken
system.** That rule cost three sittings once and is applied deliberately here.
