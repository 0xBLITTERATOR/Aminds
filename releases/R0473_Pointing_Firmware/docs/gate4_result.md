# R0471 + R0473 — Gate 4: the mouse moves the Amiga's pointer

**2026-09-20.** One sitting, run by Francesco, image `r0471-pointing` (banner
confirmed in the capture), firmware `aminds_kbd.uf2`.

**Outcome: ACCEPTED.** The acceptance both releases were written for — *a guest
tracking a real mouse* — is met.

## 1. The cases

| # | case | outcome |
|---|---|---|
| **A** | boot with the mouse plugged in; the pointer follows | **OK** |
| **B** | move slowly, one centimetre | **OK** |
| **C** | move fast; no coasting after stopping | **OK** |
| **D** | left-click selects | **OK** |
| **E** | right button raises the menu bar | **OK** |
| **F** | hold a key, unplug the mouse; the key keeps repeating | **NOT RUN** — see §3 |
| **G** | plug the mouse back in; works within a second | **OK** |

**B and C together are the CPI residual and the anti-windup cap, confirmed on
hardware**: slow motion moves the pointer at all (the residual carries the
fraction that would otherwise truncate to zero), and fast motion stops when the
hand stops (the cap discards rather than queues).

## 2. A DEFECT FOUND IN THE CAPTURE, not reported by the operator

The counters on the Kickstart status line are not clean, and the capture is
what shows it:

```
t=  5..20 s   bad_frame   1    seq_gaps   1
t=     25 s   bad_frame  31    (+30)
t=     30 s   bad_frame 105    (+74)
t= 35..90 s   bad_frame 105    FLAT for 60 s
t=     95 s   bad_frame 111    (+5)
t=100..120 s  bad_frame 229    (+118 over four samples)
t=125..215 s  bad_frame 229    FLAT for 95 s
```

**229 bad frames, 230 sequence gaps, and `bad_sync` only 10.**

**Three readings, each from the numbers rather than from a theory:**

1. **`seq_gaps / bad_frame` = 1.00 exactly.** Every rejected frame produces one
   gap and no more. That is the signature of **a single byte lost inside a
   frame**, after which `resync()` realigns on the next marker — not of line
   noise, which would corrupt whole windows and drive `bad_sync` up with it.
2. **The losses are BURSTS, not background.** Two windows (t=20–30 s and
   t=95–120 s) carry all 229; between and after them the counter is flat, and
   **the last 95 seconds have not one error**. Continuous corruption would grow
   steadily. This tracks *activity*.
3. **Idle traffic fits; moving traffic does not.** The firmware's unconditional
   floor sends one packet every 8 ms — 125 packets/s, **12.5 bytes per field
   drain**. A moving mouse adds DX and DY: up to three packets per report at
   125 reports/s = **~37 bytes per field drain**. The Pi drains UART0 **once per
   field** (`main.c:1620`, the only call site), and the PL011's receive FIFO is
   far below 37 bytes deep. So idle is comfortable and motion overflows —
   exactly the pattern above.

**And the loss is SILENT by construction.** `uart0_getc_nb`
(`src/hal/rpi4/uart0.c:128`) tests only the FR register's RXFE (FIFO-empty)
flag. **It never reads the overrun bit.** Nothing counts a dropped byte;
`bad_frame` is the downstream shadow of an event that has no instrument of its
own — the shape R0469 was opened to remove elsewhere.

**Guest-visible cost:** each gap clears the pointing device's button word, so a
click held across a gap is released. At this rate that is an occasional dropped
click during fast movement, not a broken pointer — which is why the acceptance
still stands and this is a defect of its own rather than a Gate 4 failure.

**Carried to R0474**, opened for it.

## 3. Case F could not be run, and it is not skipped

**F needs a keyboard and a mouse attached at once**, and the RP2040's single
USB-A host port cannot power both — Francesco reports a **powered USB hub is
needed** and he does not have one. The case is therefore **unrun on hardware**,
not passed and not failed.

**What covers it instead, and it is not nothing:** the hazard F exists to catch
— one device's unplug releasing another family's held state — is proved on the
host by `test_rp2040_firmware`'s
`test_mouse_unplug_does_not_touch_the_keyboard`, which drives two independent
`am_hid_mount_t` instances and asserts the keyboard's presence survives the
mouse's detach. Three separate trackers is the mechanism; the host test is the
evidence.

**Residual R-PT8:** F remains unrun at the bench. Owner: Francesco; trigger: a
powered USB hub, or any sitting where a keyboard and a mouse are attached
together.

## 4. What the capture also confirms, in passing

- `kbd_present=false` for most of the run is **correct and expected**: no
  keyboard was attached, so no keyboard STATUS attached was ever sent. It reads
  `true` at t=205–210 s, when one was briefly connected.
- The machine is healthy throughout: `ratio=100`, `dsk_overflows=0`,
  `dsk_underruns=0`, `fifo_empty_drains=0`, `throttled=0x0`, and R0454's DMA
  audio path reports `underruns=0`, `dma_errors=0`, `dma_fallbacks=0` on every
  stage.
