# R0470 — Validation plan and captures template: the first keystroke

**For Francesco. This sitting is yours alone**, and no figure below may be
inferred from the host. **Written against the CODE** as it stands on `main`, not
against the specification — every line quoted was read out of the source.

R-e's brief says what my half ends at: *"the agent produces the validation plan
and captures template, and **stops**."* This is that document, and I have
stopped.

---

## 0. What changed, in one paragraph

Until this release **no shipped image let a keystroke reach the guest.** The
model was never bound (`am_kbd_bind` was called from nowhere in `src/`), and the
driver that posts into it was never installed (`kbd_input_init` likewise). A key
was decoded, framed, validated, posted into the model — and stopped there, one
call short of the machine. R0470 adds the binding to the Kickstart stage's
one-time hook and a per-frame poll-and-tick to its run loop. **Nothing else
moved:** the R-PO and pacing stages, the audio drain, the governor and the R0422
bring-up stage are untouched.

## 1. Before the session, on the host

### 1.1 The image

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0470-kbd2
cmake --build build-rpi4-kickstart -j4
```

**The name changed after the first sitting, deliberately.** That sitting's
capture is in the record under `r0470-kbd`, and this is not that image — it
carries the keyboard diagnostic the first one lacked. Two different images
answering to one banner is exactly what the image-name rule exists to prevent,
so the second sitting gets a name of its own. **It is already built**; the
commands above are here so it can be rebuilt, not because you must run them.

**Check the banner first in the capture** — `=== Aminds IMAGE: r0470-kbd2 [...]
===`. If it says `r0470-kbd` you are looking at the **first** sitting's image,
which has no keyboard diagnostic and cannot tell a dead wire from a defect;
anything else, and it is not this release at all.

### 1.2 The wire — and the fault the second sitting found

> **Read this before wiring anything.** The second sitting (2026-09-18) showed
> the Pi **hearing its own console**: `kbd_bad_sync` climbed by ~280 every five
> seconds whether or not Francesco typed, and one `[R0449 KS]` status line is
> **281 bytes**. Every byte of the log was arriving back on the receive pin and
> being correctly rejected as unframed.
>
> **So: nothing may connect the Pi's GPIO14 (TXD) to GPIO15 (RXD).** If the
> console capture uses a USB-serial adapter on those pins, **that adapter's TX
> line must come off GPIO15 while the keyboard is wired** — the console and the
> keyboard cannot share the receive pin. Only the RP2040's TX belongs there.



The RP2040's **UART TX → GPIO15 (RXD0)**, 115200 8N1, **grounds common** — the
same wiring R0422's bring-up stage documents in its own banner. A USB keyboard
on the RP2040.

### 1.3 The diskette — and it must NOT be the original

> **Corrected 2026-09-18, and the correction is Francesco's finding, not mine.**
> This section first said *"as for any Kickstart boot: `/aminds/disks/Wb13_1.adf`
> … the diskette is not the subject here"*. He asked the obvious question I had
> not: *booting an original Wb13 reaches the Workbench icon screen, which has no
> CLI prompt* — so there would have been **nowhere to type**, and the sitting
> would have been spent finding that out. The plan assumed the prompt it needed
> without saying which diskette produces one.

**Why the original gives no prompt.** Workbench 1.3's own `s/startup-sequence`
ends with `LoadWB` and `EndCLI`: the CLI closes and you get the icon screen.
**Why R0465's photograph had a `1>`**: that boot used the *prepared* copy, and
`adf_startup_edit.py` **replaces** the startup-sequence rather than appending to
it (`write()` rewrites every data block of the chain), so the disk's own
`LoadWB`/`EndCLI` are simply gone and the CLI stays open.

**Use the diskette prepared for this sitting: `/tmp/wb13_kbd.adf`.** It is
already made, and its startup-sequence was read back out of the image to check
rather than assumed:

```
cd c:
Echo "AMINDS R0470 keyboard sitting - type here, characters should appear."
```

**It writes nothing** — no `MakeDir`, no redirection — deliberately: R0462's
default script writes to the medium, which is irrelevant here, would dirty the
diskette, and would arm the Kickstart image's one-shot write-back for no reason.

Copy it onto the card's FAT boot partition as `/aminds/disks/Wb13_1.adf`
(the name the loader looks for), beside `kernel8.img`.

**The `.adf` itself lives in `/tmp` and is not in this repository — deliberately:
diskette bytes are never committed.** So it does not survive a reboot, and the
two commands that rebuild it are given here with the content file **committed
beside this document**, not left in `/tmp` where the instruction would rot:

```sh
cp ~/Amiga_Floppy/Wb13_1.adf /tmp/wb13_kbd.adf
python3 releases/R0462_Drive_And_Medium/tests/host/adf_startup_edit.py \
        /tmp/wb13_kbd.adf --write \
        --content releases/R0470_Input_Integration/host/kbd_startup.txt
```

The original at `~/Amiga_Floppy/Wb13_1.adf` is read and copied, never edited.

## 2. What to do, and what it means

**First, one line tells you the right diskette is in.** The prepared
startup-sequence prints, before anything else on the guest's screen:

```
AMINDS R0470 keyboard sitting - type here, characters should appear.
1>
```

If you see the Workbench **icon** screen with no prompt, the card carries the
**original** diskette, not the prepared one — stop and swap it, because there is
nowhere to type and the sitting would prove nothing.

With the `1>` on screen, **type**.

> **Rewritten after the first sitting, 2026-09-18 — and the rewrite is the
> lesson of it.** The first attempt produced no characters, and **the capture
> could not say why**: this table told you to read `events=`, a counter printed
> only by the R0422 bring-up stage, which sits at the end of `kernel_main` and
> which a Kickstart run **never reaches**, because `guest_run_kickstart` does not
> return. So the run could not separate a wiring fault from a defect of mine, and
> a board session went on a question it was not built to answer. **That was my
> defect, not your cabling.** The status line now carries the keyboard's own
> counters, read from the bridge the Kickstart poll actually feeds.

Every `[R0449 KS] t=…s` line now ends with:

```
kbd_present=<true|false> kbd_bad_sync=<n> kbd_bad_frame=<n> kbd_seq_gaps=<n>
```

| what you see | what it means |
|---|---|
| **characters appear at the prompt** | the whole chain works: USB → RP2040 → UART → bridge → model → CIA-A → Kickstart. **That is the release's acceptance, and only you can produce it.** |
| nothing appears, and **all four stay at `false` / 0 / 0 / 0** | ⚠️ **THIS ROW WAS WRONG AND IS CORRECTED 2026-09-18.** It said *"no byte ever reached the Pi … check the cabling"*. **That signature is ALSO produced by a keyboard that works perfectly.** `present` is set only by a STATUS attached packet, and the RP2040 emits that at **USB mount time** — when the Pico enumerates the keyboard, typically long before the Pi has booted and started polling. A keyboard already plugged in at power-on therefore never produces one the Pi can see, so `present` stays false; and `bad_sync`/`bad_frame`/`seq_gaps` stay at zero precisely **because the link is clean**. **Keystrokes work regardless:** `am_input_bridge.c`'s MAKE and BREAK branches call `held_set` and `emit_event` without ever consulting `present`, which is written at `:95`/`:100` and **never read as a gate** anywhere in the bridge, the driver or the model. **So this row proves nothing about the wire. To decide, TYPE — or unplug and replug the keyboard with the Pi running, which produces a STATUS attached the Pi can see.** This defect cost three board sittings |
| nothing appears, but **`kbd_bad_sync` climbs** | bytes ARE arriving and none of them frames: almost always the baud rate, the wrong pin, or a floating line. Still the wire, but now you know the wire is live |
| nothing appears, `kbd_bad_sync` is 0 and **`kbd_present=true`** | the bridge is decoding whole packets and the guest still sees nothing — **the failure is at or after the model, which is mine** |
| `kbd_bad_frame` or `kbd_seq_gaps` climbing | the link is lossy: framing or sequence breaks, i.e. signal quality rather than logic |
| characters appear but wrong, doubled or missing | the keymap or the wire encoding — R0424's half, not the binding |

**`bad_version` is deliberately not printed.** ADR-0034 records that it can never
move in v1: the version nibble and the frame marker are the same byte, so a wrong
version is rejected as `bad_sync` at the marker. A field that cannot change is a
field that says nothing, and this release has spent the night removing those.

## 3. The captures template

Send whatever the UART produced, whole, plus:

```
IMAGE banner line:            =========================================
first keystroke typed:        (which key, and at what point in the boot)
did characters appear:        yes / no
if yes, were they correct:    yes / no  (note any doubling or loss)
screen photograph:            attached / not taken
anything odd in the capture:  
```

**A photograph of the screen with typed characters on it is the acceptance
evidence**, for the same reason R0465's screen was: the result of this release is
something you see. Drop it in `releases/R0470_Input_Integration/docs/gate4/`.

## 4. What is already true, so you are not checking it again

- Host `verify` green, and the cross image builds (`kernel8.img` produced).
- A structural guard, `tests/check_input_integration.sh`, asserts the binding
  order, the per-frame order, that exactly one call site moved and that the
  interval is derived rather than rounded — and it is **shown to bite on six
  mutations, one per clause**.
- The binding follows ADR-0034 D9's normative order, and the tick interval is
  **19 967 µs**, derived from `AM_TIMING_CCK_PER_FRAME_PAL / AM_TIMING_CCK_HZ_PAL`
  rather than rounded to 20 ms.

## 5. The honest limit — R-KB1

**This release wires the path; it does not prove the wire.** `main.c`, `guest.c`
and `kbd_input.c` are compiled in the cross target only, so **nothing host-side
can execute this path**. Until your sitting, every piece of evidence for R0470 is
structural: the code is shaped correctly and the guard says so. Whether a
keystroke actually crosses is a thing only the board can answer.

**If it does not work, that is a result, not a failure of the sitting** — send
the capture and the photograph and I will take it from there.
