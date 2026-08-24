/*
 * R0359 - guest layout for host-side 68000 execution.
 * Chip RAM only: hoststub at $FFC (one RTE, reached ONLY through
 * vector 47), text from $1000 with the entry section first, data/bss
 * following. The stack top ($78000) and entry pc ($1000) live in the
 * 8-byte ROM vector image the runner boots through (R0357 sequence).
 */
OUTPUT_ARCH(m68k)
ENTRY(_start)
SECTIONS
{
    . = 0x00000FFC;
    .hoststub : { KEEP(*(.hoststub)) }
    . = 0x00001000;
    .text : { KEEP(*(.text.start)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.*) }
    .bss : { *(.bss .bss.*) *(COMMON) }
    /DISCARD/ : { *(.comment .note* .eh_frame*) }
}
