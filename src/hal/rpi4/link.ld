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

/*
 * R0448: the program headers spelled out. Without PHDRS, ld builds the
 * segments from the section addresses alone, and whether .bss shares a
 * segment with .text depends on where .rodata happens to END relative to
 * a 64 KiB page: when it ended 664 bytes short of 0x100000 (R0446's
 * pre-amendment image) .bss got its own RW segment; 2 KiB later (R0447,
 * R0446 as shipped) the linker merged everything into ONE segment with
 * RWX permissions and said so on every build. Nothing on the target reads
 * the program headers - the firmware loads the flat objcopy image and
 * mmu.c sets the memory attributes - so the segments carry no behaviour;
 * they carry the linker's diagnostic. Three segments with their real
 * permissions make the layout a decision rather than a coincidence of
 * image size. The flat image is byte-identical (R0448 Gate 4 asserts it).
 */
PHDRS
{
    text   PT_LOAD FLAGS(5);   /* R X */
    rodata PT_LOAD FLAGS(4);   /* R   */
    data   PT_LOAD FLAGS(6);   /* RW  */
}

SECTIONS
{
    . = 0x80000;

    .text.boot : { *(.text.boot) } :text
    .text      : { *(.text) *(.text.*) } :text
    .rodata    : { *(.rodata) *(.rodata.*) } :rodata
    .data      : { *(.data) *(.data.*) } :data

    . = ALIGN(8);
    __bss_start = .;
    .bss (NOLOAD) : { *(.bss) *(.bss.*) *(COMMON) } :data
    /* R0374: boot.S's bss_clear_loop stores 8 bytes at a time and stops
     * on `x0 >= x1`. Without this alignment __bss_end could sit mid-word
     * and the loop would write up to 7 bytes past it. It landed in the
     * unused deep end of the stack, so it was harmless - but harmless by
     * accident, and .bss is now 1.375 MiB rather than nothing. */
    . = ALIGN(8);
    __bss_end = .;

    . = ALIGN(16);
    . = . + 0x4000; /* 16 KiB stack, core 0 only - no other core reaches C code */
    _stack_top = .;

    /DISCARD/ : { *(.comment) *(.note.*) *(.eh_frame) }
}
