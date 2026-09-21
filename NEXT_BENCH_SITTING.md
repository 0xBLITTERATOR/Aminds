# The target session — one boot chain, five releases

**2026-09-21.** Read §0 and §1 before touching anything. §1 is the one that can
cost you data.

---

## 0. What is in this image, and what is only proposed

| | release | what it proves | state |
|---|---|---|---|
| **A** | **R0475** | Ctrl-Amiga-Amiga resets, the keyboard survives, **and `ratio=` stays at 100** — the part that failed last time | ratified |
| **B** | **R0476** | **an Amiga demo runs** | ADR-0031 A2 **ratified** |
| **C** | **R0479** | **Ctrl + Left-Amiga + Left-Alt changes the diskette** while the machine runs | **NOT ratified** (§6.3) |
| **D** | **R0480** | **what the guest writes reaches the card immediately** — power off whenever you like | **NOT ratified** (§6.3) |
| — | R0478 | the diskette is named at build time | ratified, used below |

**C and D are architecture you have not ratified.** They are in the image
because a sitting is the scarcest thing this project has and because you cannot
judge them without running them. Nothing forces you to ratify them afterwards.

---

## 1. WORK ON COPIES — this is the one warning that matters

**R0480 writes to the card whenever the guest writes**, where before it wrote
rarely and late. That is the point of it — and it means a defect in it damages a
diskette image instead of merely failing.

**So: copy your `.adf` files to the card. Keep the originals somewhere the Pi
cannot reach.** If anything goes wrong you lose a copy and we learn something.

*(A `sha256sum` of each original before you start costs you ten seconds and
settles any later argument about whether an image changed.)*

---

## 2. Build and copy — one image, one command

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0480-session \
      -DAMINDS_DISK_IMAGE=Wb13_1.adf
cmake --build build-rpi4-kickstart -j4
```

Copy `build-rpi4-kickstart/kernel8.img` onto the card's FAT boot partition.

**On the card, in `/aminds/disks/`, put BOTH:**
- `Wb13_1.adf` — the **original** Workbench (not R0470's prepared one)
- the demo, under its own name, e.g. `Capricorn One (Cydonia).adf`

**The banner must read:**

```
=== Aminds IMAGE: r0480-session [... disk=Wb13_1.adf] ===
```

If it says anything else, the flags did not take and the session cannot be
attributed.

**Bench, power, grounds: unchanged. Keyboard into the Pico. Do NOT reflash the
RP2040** — its firmware is untouched by all five releases.

---

## 3. The chain, in order — each step sets up the next

### A — the reset (R0475)

Boot, let it settle past `t=15s`, press **Ctrl + Left-Amiga + Right-Amiga**,
keep capturing for 60 s and **type something** partway through.

| # | look for | why it decides |
|---|---|---|
| **A1** | a line `MACHINE TIME REWOUND (reset)` | the loop says a reset happened instead of leaving it to be inferred |
| **A2** | the next `t=` line within seconds, not after a minute of silence | the status window was stale last time; 75 s had no lines at all |
| **A3** | **`ratio=` back to 100** and staying | **this is the whole of A.** Last time it sat at 115–126 for a minute: the governor had stopped pacing |
| **A4** | it returns to the insert-disk hand, typing still works | the fix must not undo what already passed |

### D — persistence, and it answers your own question

**This is the one you asked for: what happens if you switch off after writing.**

1. Boot to Workbench, open a **Shell** (System drawer).
2. Type: `echo test >df0:aminds.txt` then `dir df0:` — the file is listed.
3. **Immediately switch the Pi off.** No wait, no ceremony. Within seconds.
4. Power on again, open a Shell, `dir df0:`.

| # | look for | meaning |
|---|---|---|
| **D1** | a line `[R0480] write-through: the guest committed a track` right after the write | the card was touched when the guest wrote |
| **D2** | **`aminds.txt` is still there after the power cycle** | **this is the release.** With the old code it would be GONE — nothing reached the card before t=65s at all |
| **D3** | `ratio=` and the audio across the write | the stop should be a few ms and inaudible. **A pitch dip here is a finding** — record it |

**If D2 fails, stop and tell me.** Everything after this point assumes writes
are safe.

### C — changing the diskette (R0479)

With Workbench running, press **Ctrl + Left-Amiga + Left-Alt**.

| # | look for | meaning |
|---|---|---|
| **C1** | `[R0479] disk change requested:` naming the **demo** | the catalogue was built from the card, in the listing's order |
| **C2** | `[R0479] inserted:` and the machine still alive | eject, load and insert all worked |
| **C3** | press it again: it cycles back to `Wb13_1.adf` | the catalogue wraps |
| **C4** | **the `._` files are never named** | macOS resource forks are skipped, as they must be |

### B — the demo runs (R0476)

With the demo diskette now in, press **Ctrl + Left-Amiga + Right-Amiga** to
reboot from it.

| # | look for | meaning |
|---|---|---|
| **B1** | the drive seeks **well past cylinder 1** and the motor eventually stops | it is loading. On the host it reached cylinder 42 |
| **B2** | **something on screen beyond the first frame** | **this is the release.** On the host the demo opened a four-bitplane display with blitter and vblank interrupts live |
| **B3** | `ratio=` while it runs | **the first real-software performance number this project has.** Below 100 is a finding, not a fault — record it (**R-PERF1**) |

**What the host cannot tell us, and is why B exists:** whether it **looks
right**. Colours, scrolling, sprites, music — that is your judgement.

**If it hangs**, a `pc=` pinned at the same address across several status lines
is the loop it is stuck in, and that address alone is usually enough for me to
disassemble it here.

---

## 4. Outcome record

| case | outcome | notes |
|---|---|---|
| A1 `MACHINE TIME REWOUND` | | |
| A2 no long silence | | |
| **A3 `ratio=` back to 100** | | |
| A4 reset + typing still work | | |
| D1 write-through line appears | | |
| **D2 the file SURVIVES power-off** | | |
| D3 no audible dip on a write | | |
| C1 the swap names the demo | | |
| C2 inserted, machine alive | | |
| C3 it cycles and wraps | | |
| C4 `._` files never named | | |
| B1 it seeks and the motor stops | | |
| **B2 something is on screen** | | |
| B3 `ratio=` under a demo | | |

**Capture the whole UART session to a file, clean run or not.** And note which
`.adf` copies you used, so a hash can settle what changed.

**No row above has an expected value that is also the signature of a broken
system.** That rule cost three sittings once.

---

## 5. Known and NOT faults — ignore these

- `uart_rx_overruns=2`, flat — **R-RS6**, the SD-card load. Not a fault.
- A `D8 CONTAMINATED:` line **if you change disks in the first minute** — that
  is R0479 declaring it, working as intended.
- The demo's own `ADKCON=$1500` with WORDSYNC set — the demo's doing, correct.
