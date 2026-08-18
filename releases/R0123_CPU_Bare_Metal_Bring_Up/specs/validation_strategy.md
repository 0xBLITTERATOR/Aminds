# Validation Strategy — R0123

This is the first Release in the project's history where Bare-Metal
Target Validation is actually applicable rather than deferred — see
`target/validation_report_template.md`. It is also the first Release
whose Host-Side layer cannot use the project's usual CHECK()-based test
harness, since the build target is a freestanding AArch64 environment
with no C library to run it in.

## Host-Side Automated Validation

Two independent layers, both required to pass:

1. **Clean cross-build.** `cmake --build build-rpi4 --target
   aminds_rpi4_boot` succeeds under the same warnings-as-errors
   configuration (`-Wall -Wextra -Werror`) used by every native
   Release since R0001, plus `-ffreestanding -mgeneral-regs-only
   -fno-builtin` and a `-nostdlib` link with the Release's own
   `link.ld`.
2. **Static ELF/objdump inspection** (`tools/check_rpi4_boot_image.sh`,
   invoked as this sub-project's own `verify` target):
   - the linked ELF's entry point is exactly `0x80000`;
   - the disassembly contains no floating-point/SIMD instruction
     (`CPACR_EL1` is never configured to permit them in this Release,
     so any such instruction would trap on real hardware);
   - `kernel8.img` is non-empty and under a sane size ceiling (guards
     against `.bss` accidentally not being marked `NOLOAD`, which would
     silently bloat the image with explicit zero bytes).

QEMU's own `raspi3b`/`raspi4b` machine support was considered as an
additional pre-hardware development aid, explicitly sanctioned by
ADR-0002 for exactly this purpose ("a legitimate development aid during
Implementation, ahead of Bare-Metal Target Validation on real
hardware"), but `qemu-system-aarch64` was not available in this
environment and mainline QEMU's own Pi 4/BCM2711 machine support is
incomplete, so it was not pursued for this Release. This is stated
explicitly rather than silently omitted: the real functional proof for
R0123 is Target-Side validation, not a host-side emulation layer.

`tests/check_no_dynamic_allocation.sh` is extended to also scan
`src/hal/`, re-run as part of the *host-side* `verify` target (a
freestanding target has no heap at all, so this rule applies there even
more strictly than in the host-side emulation core).

## Bare-Metal Target Validation

Performed by Francesco directly, per Roadmap Sec 6 ("Bare-Metal Target
Validation is necessarily performed by the human directly, since only
the human has physical access to the Raspberry Pi 4"). Full hands-on
procedure and pass/fail criteria in `target/validation_report_template.md`.
