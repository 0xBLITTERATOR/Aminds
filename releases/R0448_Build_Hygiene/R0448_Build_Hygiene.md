# R0448 — Build hygiene (housekeeping): verify compiles in Release, the Pi 4 image's segments are a decision, R0447's profile-build erratum

> **Status, recorded 2026-09-11 by R0455 (Documentary Consistency):**
> **SHIPPED 2026-09-10** — merged to `main` (`bc479f77`), as recorded in
> the Custom Chipset milestone's ledger. The status line below ("Gate 4
> in…") predates its Gate 4 and 5 and is kept as written (§36.2).

**Status:** Gates 0–3 complete on `release/r0448-build-hygiene`; Gate 4 in
progress (host `verify` in BOTH configurations, both cross builds). Opened
autonomously 2026-09-10 after R0446 closed, to discharge two register
findings and one erratum found while discharging them. **Milestone:**
Custom Chipset (housekeeping — no component, no convention, no ADR; every
change is build/test hygiene with no behaviour). **Model policy:** main
session, every Gate. **Ground truth:** the compiler's and linker's own
diagnostics, `readelf -lW`, the byte-identity of the flat image.

## Objective and scope (§6.5: three one-place changes, nothing incidental)

1. **`tests/machine/test_serial_quiescence.c` (R0434):** `trimmed[512]`
   sized to the caller's `line[1024]`. Under `CMAKE_BUILD_TYPE=Release`
   (`-O2` and above) GCC's `-Wformat-truncation` saw a 1,024-byte source
   copied into a 512-byte buffer and `-Werror` stopped the build, so
   `verify` had only ever been run in the default, unoptimised
   configuration (register finding, 2026-09-09). No behaviour: the lines
   the check reads are far shorter than 512 bytes; the buffer is now sized
   to what the compiler can see.
2. **`src/hal/rpi4/link.ld`:** explicit `PHDRS` — `text` R X, `rodata` R,
   `data` RW (`.data` + `.bss`). Without them the linker derived the
   segments from addresses alone, and whether `.bss` shared a segment with
   `.text` depended on where `.rodata` ended relative to a 64 KiB page
   (R0446's pre-amendment image: 664 bytes short → separate RW segment;
   R0447 and R0446 as shipped: past it → one RWX segment and the note
   "LOAD segment with RWX permissions" on every build — register finding,
   2026-09-10). The program headers carry no behaviour on the target (the
   firmware loads the flat `objcopy` image; `mmu.c` sets the attributes);
   they carry the diagnostic. **The flat image is byte-identical** (Gate 4
   asserts it: sha256 `44c24df8…`, 528,152 bytes, before and after).
3. **`src/hal/rpi4/main.c` — R0447 erratum, post-ship:** `audio_drain_cb`
   was defined inside the `#ifndef AM_ENGINE_PROFILE` block of the R-PO
   stage, and R0447's last commit (the mailbox wait hook, installed in the
   R0438 stage that every image runs) referenced it from outside that
   block. The **engine-profile cross build of main did not compile** from
   R0447's merge (`5cfe4763`) until this release; R0447's Gate 4 had built
   only the default configuration for its last two images, and R0446's
   Gate 4 re-run built the profile configuration on its own branch, before
   R0447 was merged under it. Found here by building both configurations.
   The definition moves before the block; no behaviour.

## Exclusions

`freestanding.c:113`'s four `-Wstringop-overflow=` warnings (present since
the freestanding `snprintf` was written; they are warnings, not errors, in
the cross build): NOT touched here — the register row records them with
an owner. Anything in the model, tests' semantics, goldens, HAL behaviour.

## Acceptance (Gate 4)

- `verify` green in the default configuration AND in
  `CMAKE_BUILD_TYPE=Release` (the first time the latter has been run).
- Default cross build: `kernel8.img` byte-identical to main's
  (`44c24df8…`, 528,152 B); three `LOAD` segments (R X / R / RW); the RWX
  note gone; the only warnings the four pre-existing `freestanding.c:113`.
- Profile cross build (`-DAMINDS_ENGINE_PROFILE=ON`): compiles; same
  warning set; three segments.
- No file outside the three named changes and the release folder.

## Gate plan

- **Gates 0–2:** the two register rows and the erratum are the record; no
  research, no ADR, no review beyond the main session's reading of the
  diagnostics (`readelf -lW` before/after committed in `docs/gate4_result.md`).
- **Gate 3 (2026-09-10):** the three edits on the branch.
- **Gate 4:** `docs/gate4_result.md`.
- **Gate 5:** `--no-ff` merge; the two register rows resolved and the
  erratum recorded against R0447 in the state file; `freestanding.c:113`
  gets its row.
