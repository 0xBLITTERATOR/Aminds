# ADR-0008: Bare-Metal Bootstrap Directory Boundary, Full HAL Interface Deferred

**Status:** Accepted
**Release:** R0123_CPU_Bare_Metal_Bring_Up
**Date:** 2026-08-18

## Context

Francesco's Raspberry Pi 4 Model B Rev. 1.5 (1GB RAM) reference hardware
has physically arrived and been tested. He requested a Release dedicated
exclusively to bare-metal bring-up on it — boot to a known state and
prove the PL011 UART0 serial port works, both directions — before any
further CPU Architecture `<ea>` work continues. This is the first
Release in the project's history to introduce ANY platform-specific
code: R0001-R0122 are all purely host-side, and R0002's own Release
Document explicitly excluded "Raspberry Pi 4 boot code... `kernel8.img`
or equivalent artifacts, firmware configuration, target UART/exception-
vector setup" from its own scope, deferring all of it to whenever
hardware became available.

The Manifest (Sec 14.4, "Bare-Metal HAL Boundaries") requires that every
piece of platform-specific code be confined to a Hardware Abstraction
Layer, behind an interface with a host-side mock/simulator implementation
and a target-side real implementation, so a new ARM64 platform can be
supported "by writing a new HAL implementation against the existing HAL
interface" (Sec 13.6). Today, however, no component of the emulation
core has any reason to call such an interface: no device model yet
submits a video frame, an audio buffer, an input event, or a hardware
tick. This is structurally the same situation ADR-0004 (Deferred Machine
Bus) already resolved for inter-subsystem communication: an abstraction
whose entire purpose is mediating access for real callers, built before
any real caller exists.

## Alternatives Considered

- **Design a full abstract HAL interface now** — an `am_hal_uart_t`-style
  interface header, a host-side mock/simulator implementation, and the
  Raspberry Pi 4 real implementation behind it, even though nothing in
  the emulation core consumes it yet. More architectural work up front;
  avoids a future refactor when the first real consumer (most likely
  Paula's audio output, or a Machine Timing hardware tick source) needs
  one. Rejected for the same reason ADR-0004 rejected an early Machine
  Bus: building an abstraction with nothing yet to abstract over is
  speculative complexity (Manifest Sec 4.6; Roadmap Sec 10, one new
  architectural concept per Release — this Release's own concept is
  "does the board boot and talk over serial," not "the shape of every
  future HAL interface").
- **Skip the boundary entirely and put boot/UART code wherever is
  convenient** — e.g. directly under `src/machine/` or `src/bootstrap/`.
  Rejected outright: it would violate Manifest Sec 14.3 (No Leakage) and
  Sec 14.4 from the very first line of platform-specific code the
  project ever writes, exactly the kind of "architectural defect in the
  HAL boundary" Sec 13.6 says must be corrected via an ADR rather than
  left as a platform-specific exception.
- **Directory-boundary-only now, formal interface deferred.** Chosen.

## Decision

`src/hal/rpi4/` becomes the confined home for all Raspberry Pi 4
platform-specific code, starting with R0123's own boot assembly, linker
script, and PL011 UART0 driver. This directory boundary is established
and enforced now. No abstract `am_hal_*` interface header, and no
host-side mock/simulator, is introduced yet — R0123's own `main.c` calls
`uart0_init()`/`uart0_putc()`/`uart0_getc()` directly, since it has no
caller of its own to abstract away from. `include/aminds/hal/` is
reserved as the future home for that interface header once a real
consumer exists, but is not created empty in this Release (no placeholder
files without content, matching this project's own established practice
of not scaffolding structure ahead of genuine need).

## Consequences

- Every future piece of Raspberry Pi 4 platform-specific code (display,
  audio, input, timers, storage) belongs under `src/hal/rpi4/` from this
  point forward — the boundary is now a real, enforceable rule, not just
  a Manifest aspiration.
- The bare-metal build is a fully independent CMake project rooted at
  `src/hal/rpi4/CMakeLists.txt`, configured and built separately from
  the host-side native build via `tools/rpi4-baremetal.toolchain.cmake`
  (reserved for exactly this purpose since R0002's own `tools/README.md`).
  This keeps the existing 8073-check host-side `verify` pipeline (every
  Release R0001-R0122) completely untouched — the root `CMakeLists.txt`
  has zero diff from this Release.
- `uart0_init`/`uart0_putc`/`uart0_getc`/`uart0_puts` are concrete
  functions, not an interface implementation. They will very likely need
  to be re-shaped (e.g. behind a function-pointer table, or renamed to
  match whatever the eventual interface's own naming convention turns
  out to be) once a real interface is designed — this is accepted,
  expected rework, not a defect being introduced now.

## Future Implications

> **Trigger FIRED and the interface DISCHARGED for video by ADR-0044
> (R0436, 2026-09-05, ratified by Francesco).** The deferred abstract
> HAL interface below was designed at R0436's Gate 2 as the **HAL display
> sink** (`am_display_sink.h`): a per-completed-line callback boundary
> invoked from the bus (`am_bus.c`), NULL by default, with a Pi 4
> VideoCore-mailbox framebuffer implementation and a host mock — exactly
> the "abstract HAL interface + host-side mock … per Manifest §14.4" this
> section required. Display output, not audio, fired the trigger first
> ("the first Release that gives a real emulation-core component … an
> actual reason to call a platform service"); ADR-0029 D8's re-pointing
> to the audio-output release stands for the AUDIO half, which gets its
> own sink behind the same pattern in a later Platform Output release.

> **AUDIO TRIGGER FIRED and the interface DISCHARGED for audio by
> ADR-0046 (R0438, 2026-09-05, ratified by Francesco).** With the video
> half discharged at R0436 (ADR-0044) and the audio half here, this ADR's
> deferred abstract HAL interface is now **fully discharged**: the HAL
> audio sink (`am_audio_sink.h`) is a per-mixed-stereo-sample callback
> invoked from the bus, NULL by default, with a Pi 4 PWM audio device and
> a host mock — the "abstract HAL interface + host-side mock … per §14.4"
> this section required, for audio. SRC-4 (the stereo-side resolution the
> re-pointing paired with the audio release) was resolved at R0437
> (ADR-0045 D4: 0,3=LEFT, 1,2=RIGHT).

> **Trigger RE-POINTED by ADR-0029 D8 (2026-08-28), acknowledged by
> Francesco in writing the same day:** R0413 (Paula's audio DMA) did
> NOT fire this section's revisit trigger — it gives audio no output
> and calls no platform service (the DAC path is
> stored-not-consumed). The deferred abstract HAL interface's
> design point now anchors to the release that gives audio a
> PHYSICAL output (the bare-metal audio-output work), paired with
> SRC-4's stereo-side resolution, which that release also owns.

Revisit this decision no later than the first Release that gives a real
emulation-core component (most likely Paula's audio output in the
Custom Chipset milestone, or a hardware tick source in the Machine
Timing milestone) an actual reason to call a platform service. That
Release's own Architecture Review (Gate 2) should explicitly reference
this ADR and design the deferred abstract HAL interface + host-side mock
at that point, per Manifest Sec 14.4 — rather than silently accumulating
more directly-called concrete HAL functions the way R0123 itself does.

> **Diagnostic EL2 fragments under OFF-default build options are permitted
> (R0534, SMP Substrate; Francesco, 2026-10-08; frozen 2026-10-09).** R0534
> added the first C that runs at EL2 on the Pi 4: a read-only probe
> (`src/hal/rpi4/substrate_probe.c`) called from a conditional fragment of
> `boot.S` that sets its own stack pointer and clears `.bss` before the first
> EL2 write. This ADR's boundary admits it on three conditions, each checked by
> the release: it lives in `src/hal/rpi4/` and includes no machine header; it
> exists only when `AMINDS_SUBSTRATE_PROBE` is ON, the option is OFF by default
> and OFF the shipped images are byte-identical to the previous release's (by
> hash for the plain and the Kickstart bench configuration, by the preprocessed
> `boot.S` and the generated build files for the others); and it writes no
> system state beyond one cache selector (`CSSELR_EL1`, restored) and no memory
> beyond its own stack, the driver's ring variables and the `.bss` that
> `boot.S` clears again. The fragment is a diagnostic path, **not the project's
> EL2 path and not a precedent for shipped EL2 code**: the real EL2 path for
> every core is R0535's ADR, whose Gate 2 decides whether the fragment is
> deleted or stays OFF (register row R-PROBE-FRAGMENT). It ran on the board on
> 2026-10-09 and completed (`releases/R0534_Substrate_Probe/docs/gate4_board_sitting.md`).

> **[Annotated by ADR-0074 (R0535), RATIFIED by Francesco 2026-10-09 ("atifico ADR-0074, A-Q3 a"; first letter lost in transmission).]** **The EL2 path for cores 1–3** (ADR-0074 Amends 1; D2–D4, D8). It is `src/hal/rpi4/smp_entry.S`, an assembly path entered from the firmware's spin table (not from `_start`), under the OFF-default option `AMINDS_SMP`, in `src/hal/rpi4/`, with no machine header; `boot.S` has no diff. R0123's parking loop (`boot.S:30-32`) stays and is what a core that reaches `_start` still does; R0123's specification said a future release "would replace this parking loop with real spin-table wakeup logic, not remove it" (`releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md:23-24`) — the wake-up logic is added beside it, and the protocol it relies on is the firmware stub's, admitted as hypothesis-grade by ADR-0073 S3 and confirmed or not by R0535's sitting. R0534's diagnostic fragment remains OFF and unchanged (ADR-0074 D11), so the sentence above that leaves its deletion to R0535's Gate 2 is answered: **kept OFF**, deletion trigger the milestone's closure audit or the first release whose `boot.S` change would have to edit it (R-PROBE-FRAGMENT).

> **[Annotated by ADR-0078 (R0539), RATIFIED by Francesco 2026-10-10 ("A-Q1: sì; C1 a; C8 ramo").]** **Amends 1: "`boot.S` has no diff" ends for `AMINDS_SMP` images** (ADR-0078 D3: the gated FP/SIMD enable, seven instructions after the `MDCR_EL2` clear). R0123's parking loop stays what a core that reaches `_start` with a non-zero core number does; the option is now ON by default (ADR-0078 D1.1).

> **[Annotated by ADR-0074 (R0535), RATIFIED by Francesco 2026-10-09 ("atifico ADR-0074, A-Q3 a"; first letter lost in transmission).]** **Closing R-0008-D25 (ADR-0074 Amends 2).** ADR-0057 (R0460, RATIFIED 2026-09-12) D2.5 amends this ADR's bootstrap in one place: `boot.S` clears `MDCR_EL2.TPM` and `.TPMCR` (bits 6 and 5) in **every build** before the drop to EL1 (`boot.S:86-101`; ADR-0057 Consequences, `docs/adr/0057-image-layout-policy.md:306`), where it had been inside `#ifdef AM_ENGINE_PROFILE` until R0460. ADR-0057 said this ADR "is annotated in place at Gate 3" (`docs/adr/0057-image-layout-policy.md:156`); it was not, until this note. ADR-0074 D3 mirrors the clear on cores 1–3 in AMINDS_SMP images.

> **[Annotated by ADR-0078 (R0539), RATIFIED by Francesco 2026-10-10 ("A-Q1: sì; C1 a; C8 ramo").]** **Amends 2:** the EL2 prologue gains, beside the `MDCR_EL2` clear (ADR-0057 D2.5), the FP/SIMD enable `CPTR_EL2.TFP` := 0 and `CPACR_EL1.FPEN` := `0b11`, under `#ifdef AMINDS_SMP` (ADR-0078 D3). The `MDCR_EL2` clear itself is unchanged.

---

## Annotation by R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", form B "a: assembly, forma B (Recommended)"); placed at R0583's Gate 3, 2026-12-08

The clauses above are kept as they were ratified; this note records what ADR-0094 (docs/adr/0094-neon-kernels.md, its Amends table 0094.A) changes or annotates in them.

- **The HAL boundary and src/hal/rpi4/CMakeLists.txt's "src/machine is platform-independent by construction ... compiled here unmodified" (row 24, ANNOTATES).** The two kernels in `src/machine` are ISA-specific (AArch64 Advanced SIMD), not board-specific: no board fact is in them; the board precondition (FPEN) stays in the HAL and the build; AM_SIMD_NEON is defined by CMake only (ADR-0094 0094.H).
