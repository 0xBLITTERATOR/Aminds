/*
 * link.ld -- linker script for the R0123 Raspberry Pi 4 bare-metal
 * bootstrap.
 *
 * Places _start at 0x80000, the fixed physical address the Pi 4
 * firmware loads kernel8.img at when arm_64bit=1 (see
 * releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md).
 * .bss is NOLOAD so `objcopy -O binary` does not bloat kernel8.img
 * with explicit zero bytes for it - boot.S's own bss_clear_loop does
 * the zeroing at runtime instead.
 */

ENTRY(_start)

SECTIONS
{
    . = 0x80000;

    .text.boot : { *(.text.boot) }
    .text      : { *(.text) *(.text.*) }
    .rodata    : { *(.rodata) *(.rodata.*) }
    .data      : { *(.data) *(.data.*) }

    . = ALIGN(8);
    __bss_start = .;
    .bss (NOLOAD) : { *(.bss) *(.bss.*) *(COMMON) }
    __bss_end = .;

    . = ALIGN(16);
    . = . + 0x4000; /* 16 KiB stack, core 0 only - no other core reaches C code */
    _stack_top = .;

    /DISCARD/ : { *(.comment) *(.note.*) *(.eh_frame) }
}
