# R0454 — the Kickstart D8 block was never implemented (found 2026-09-12)

## What the defect is

ADR-0056 **D8's reading rule is pre-declared "for the scale, the R-PO
+pacing stage and Kickstart 1.3's stage"** — items 2, 3, 4 and 5 name
all three by name. Amendment A2.2(1) (ratified 2026-09-11) went further
and solved the obvious problem with the third: **the Kickstart stage
never ends** (`guest_run_kickstart` returns only on failure), so D8's
window `[prime, run end]` has no natural end, and the amendment
**declared** one — the t = 60 s status.

**None of that reached the code.** `src/hal/rpi4/main.c` had exactly
three `print_d8_line` call sites — `[R0454 scale]`, `[R0454 music]` and
`[R0454 R-PO+pacing]` — and no Kickstart one. `git log -S '[R0454 KS]'`
over `main.c` returns **nothing, in any commit**: the string has never
existed in the source. The Kickstart stage also never called
`print_audio_delivery`, so it did not even report which delivery path
it got.

## How it stayed hidden, and what it cost

The 2026-09-11 run sheet told Francesco: *"Let it run past t = 65 s. The
`[R0454 KS] D8` block prints **once**, right after the t = 60 s status
line."* That sentence was written **from the specification, not from the
code**. The 2026-09-12 run sheet repeated it verbatim, and so did two
Gate 4 documents.

The cost was paid by the person the process exists to protect. Francesco
ran the Kickstart image **twice** waiting for that block: once to
t = 55 s, and then — when told the block came after t = 60 s — again all
the way to **t = 270 s**. It could not appear either time. He then asked
"non ho capito cosa intendi per blocco `[R0454 KS]` D8", which is how
the defect was found: by his question, not by our checking.

**The process lesson, in one line:** *a run sheet must be written
against the code that has to produce the lines it promises, and every
line it promises must be greppable in that code before the sheet is
handed over.* It is entered in the live register with that wording.

## The repair

Three files, no behaviour outside the Kickstart image:

1. **`guest.h` / `guest.c`** — `on_status` now carries the line's own
   elapsed **seconds**, the value the runner already computed for the
   status line. It is passed rather than re-derived, and rather than
   letting the HAL count callbacks and call the twelfth one "60 s",
   which would hide the runner's 5 s cadence inside the caller (§7.2).
2. **`main.c`, `ks_on_start`** — prints `print_audio_delivery("[R0454
   KS]")`, as every other stage already did.
3. **`main.c`, `ks_on_status`** — at `AM_KS_D8_RUN_END_SECONDS` (60,
   named once), **snapshots first and prints after** — the print itself
   runs the producer through the UART's wait, and D8 puts that outside
   the window — then emits `[R0454 KS] D8 [prime, run end]: …` and the
   closing delivery line with its `refetch=` result. Guarded by a
   one-shot flag so it prints exactly once.

**Checked:** cross build 0 errors (four known `freestanding.c`
warnings); `verify` 29,012 PASS / 0 FAIL; `check_rpi4_boot_image.sh`
26 PASS / 0 FAIL with the cross toolchain on `PATH`.

## What has to be re-run, and what does not

- **Re-run: the Kickstart boot only.** New image
  `kernel8-r0454a3b-ks.img`, sha256 `5ceb6200817cc6b4…`, 811,840 B.
  Run it past t = 60 s; the block now appears right after that status
  line.
- **Do NOT re-run boot 2.** The R-PO image's behaviour is unchanged —
  everything added is inside `#ifdef AMINDS_KICKSTART` — and boot 2
  already produced every R-PO reading D8 asks for, including the
  binding capacity 126. Re-cutting it would cost a boot and buy
  nothing. The old `kernel8-r0454a3-rpo.img` stays the reference for
  those figures.
- **Nothing else about the sitting is invalidated.** The scale and music
  D8 blocks, A3's binding `rs_step_end`, the re-fetch VERIFY and
  R-AD3's FIFO depth were all read on both boots and stand.
