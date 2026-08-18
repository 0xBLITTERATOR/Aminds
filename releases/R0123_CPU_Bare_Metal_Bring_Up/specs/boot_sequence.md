# Boot Sequence — R0123

## Load address and entry

The Raspberry Pi 4 firmware, with `arm_64bit=1` in `config.txt`, loads
`kernel8.img` at fixed physical address `0x80000` and starts core 0
there directly, in AArch64 state. This is confirmed by multiple
independent sources (Raspberry Pi's own `config.txt` documentation, the
`rpi4-osdev` tutorial series, and the OSDev wiki's Raspberry Pi
bare-metal coverage) and re-verified via this Release's own build: the
linked ELF's entry point is confirmed at `0x80000` (see
`host/validation_report_template.md`).

## Core parking

The firmware's own stub already parks cores 1-3 in a spin-table wait
loop when `arm_64bit=1` is set — only core 0 reaches `0x80000`. This
Release does not rely on that alone: `boot.S` independently reads
`MPIDR_EL1`, masks the low 2 bits (the affinity-0 core number on a
single-cluster quad-core Cortex-A72 part), and parks any non-zero core
in its own `wfe` loop. This is correct standalone regardless of the
firmware's own undocumented parking behavior (Manifest Sec 4.6, "No
Magic") — a future Release that wants to use cores 1-3 would replace
this parking loop with real spin-table wakeup logic, not remove it.

## Stack and BSS

`link.ld` reserves a 16 KiB stack for core 0 immediately after `.bss`,
exposed as the `_stack_top` symbol. `.bss` is zeroed by a loop in
`boot.S` itself, in assembly rather than C, because no C static or
global variable can be trusted to hold its initialized value until
that loop has run — no C function may execute before it, which is why
`bl kernel_main` is the very last thing `boot.S` does.

## Exception level and floating point

The Pi 4 firmware hands control to kernel8.img at EL2 (non-secure).
This Release does not drop to EL1, configure the MMU, or configure
`CPACR_EL1` to permit floating-point/SIMD instruction execution — none
of that is needed for a boot-and-talk-over-UART bring-up, and adding it
now would be exactly the kind of premature machinery the "Incremental
Progress" policy (Roadmap Sec 10) warns against. The entire build is
compiled with `-mgeneral-regs-only` so the compiler structurally cannot
emit a floating-point/SIMD instruction that would trap; `tools/check_rpi4_boot_image.sh`
independently re-confirms their absence from the disassembly rather
than trusting the compiler flag alone.

## What this Release does NOT do

No connection of any kind to `aminds_machine` / the emulation core.
`kernel_main` calls only `uart0_init`/`uart0_puts`/`uart0_getc`/
`uart0_putc` directly — there is no `am_cpu_t`, no `am_memory_t`, no
`am_machine_t` involved anywhere in `src/hal/rpi4/`. Connecting the
emulation core to real hardware is explicitly a later Release's own
concern, once there is a real reason to do so.
