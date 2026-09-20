# R0475 — the bench: does Ctrl-Amiga-Amiga reboot the Amiga?

> ## SITTING 2 — short, and it is the only one outstanding
>
> **Your sitting 1 passed A–E and found a real defect through F.** The reset
> works; what broke was the loop's own sense of time. Details in
> `docs/gate4_sitting1.md`; what you need is below and nothing else.
>
> **Rebuild and recopy the image — the fix is in `kernel8.img`, not the Pico.**
> The `.uf2` is unchanged, so **do not reflash the RP2040.**
>
> ```sh
> cd /home/francesco/projects/Aminds
> git pull
> cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
>       -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
>       -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
>       -DAMINDS_IMAGE_NAME=r0475-reset2
> cmake --build build-rpi4-kickstart -j4
> ```
>
> Copy `build-rpi4-kickstart/kernel8.img` onto the card's FAT boot partition,
> replacing the one there. **The banner must read `r0475-reset2`** — if it still
> says `r0475-reset` you are running the image that failed F, and the sitting
> cannot settle anything.
>
> Bench, power, grounds: **unchanged, nothing electrical moved.** Keyboard
> plugged into the Pico, because this is the keyboard's combination.
>
> **One gesture.** Boot, let it settle past `t=15s`, press **Ctrl + Left-Amiga
> + Right-Amiga**, then keep the capture running for **60 more seconds** and
> **type something** partway through.
>
> | # | what to look for | why it decides |
> |---|---|---|
> | **F-a** | a line reading `MACHINE TIME REWOUND (reset)` | the loop now says a reset happened instead of leaving it to be inferred |
> | **F-b** | the **next** `t=` line arrives within a few seconds of that, not after a minute of silence | the status window was stale; 75 s of the last capture had no lines at all |
> | **F-c** | **`ratio=` back to 100** within a window or two, and staying there | **this is the whole sitting.** Last time it sat at 115–126 for a full minute: the governor had stopped pacing |
> | **F-d** | the machine still comes back to the insert-disk hand, and typing still works | the fix must not undo what already passed |
>
> **`uart_rx_overruns=2` is expected and is not a fault** — it is registered as
> **R-RS6** and belongs to the SD-card load, not to this release. Ignore it.
>
> Capture the whole session to a file either way.

---

**2026-09-20.** One press, and two questions — **and the second matters as much
as the first.**

---

## 0. The image

Same build as the other plans, new name because the image changed:

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0475-reset
cmake --build build-rpi4-kickstart -j4
```

Copy `kernel8.img` to the card. Banner must read **`r0475-reset`**.

**Bench, grounds and preconditions: exactly as before.** Nothing electrical
changed. **A keyboard must be attached to the Pico** — this is the keyboard's
combination, so with no keyboard there is nothing to press.

---

## 1. What the combination is, and what it should do

**Ctrl + Left-Amiga + Right-Amiga**, on the USB keyboard. The RP2040 detects it
and sends one RESET packet; until this release **nothing on the Pi read it**.

**Expected:** the Amiga **warm-resets** — Kickstart restarts and comes back to
the insert-disk hand, then boots the diskette again.

**It is a WARM reset, and that distinction is the release:**

| | expected |
|---|---|
| the diskette | **stays in the drive** — it is not ejected |
| chip RAM | **survives** — this is what makes reset-resident software possible on a real Amiga |
| the ROM | answers at `$000000` again, as at power-on |
| audio and video | keep working, uninterrupted |

---

## 2. What to do

| # | do this | expected |
|---|---|---|
| **A** | let Kickstart boot normally, to Workbench or the hand | as today |
| **B** | press **Ctrl + Left-Amiga + Right-Amiga** | the screen goes through a reset and Kickstart restarts |
| **C** | watch it come back | it reaches the insert-disk hand and boots the diskette again, **without you touching the disk** |
| **D** | **type something afterwards** | **characters still appear.** See §3 — this is not a formality |
| **E** | press the combination **a second time** | it resets again — the handshake re-arms rather than firing once |
| **F** | watch the status line across the reset | `ratio=` stays sane; `frame=` and `cck=` **restart from small numbers**, which is correct and expected |

---

## 3. Why D is a real criterion and not a courtesy

**The keyboard surviving the combination is what already works today.** Before
this release the combination reset nothing — but the keyboard kept working
afterwards, which is what the R0470 sitting showed.

So a release that resets the machine and leaves the keyboard **dead** would be
**a worse outcome than the gap it closes**, and it would be easy to miss in the
excitement of seeing the reset work. Type after every reset.

---

## 4. What a failure would mean, said in advance

- **Nothing happens at all** → the RP2040 is not sending the RESET packet. Check
  `kbd_packets` is climbing on the status line; if it is, the link is fine and
  the combination detection is the suspect.
- **It resets over and over, continuously** → the loop is not closing: the line
  is being read but never cleared. That is a code defect with a named cause
  (`am_kbd_model_reset` is the only thing that clears it).
- **It resets but the diskette is gone** (it asks for a disk and never boots) →
  the reset is behaving as a cold boot. Host-tested against exactly this, so it
  would be a surprise worth a capture.
- **It resets and the keyboard is then dead** → criterion D, above.
- **`ratio=` goes absurd after the reset** → the rewind guard. Also host-…
  *no*: that one is **structural-only**, so the bench is its first real
  exercise. Worth watching.

---

## 5. Outcome record

| case | outcome | notes |
|---|---|---|
| A boot | | |
| B combination | | |
| C comes back, disk still in | | |
| **D keyboard still works** | | |
| E second reset | | |
| F ratio sane across it | | |
