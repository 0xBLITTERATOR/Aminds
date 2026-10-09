.section ".text.boot"
.global _start
_start:
    mrs x0, mpidr_el1
    and x0, x0, #3
    cbz x0, primary_core
park_loop:
    wfe
    b park_loop
primary_core:
    mrs x19, CurrentEL
    lsr x19, x19, #2
    cmp x19, #2
    b.ne at_el1
    mrs x0, hcr_el2
    orr x0, x0, #(1 << 31)
    msr hcr_el2, x0
    mrs x0, cnthctl_el2
    orr x0, x0, #3
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    mrs x0, mdcr_el2
    bic x0, x0, #(3 << 5)
    msr mdcr_el2, x0
    ldr x0, =0x30D00800
    msr sctlr_el1, x0
    mov x0, #0x3C5
    msr spsr_el2, x0
    adr x0, at_el1
    msr elr_el2, x0
    eret
at_el1:
    ldr x0, =_stack_top
    mov sp, x0
    ldr x0, =__bss_start
    ldr x1, =__bss_end
bss_clear_loop:
    cmp x0, x1
    b.ge bss_clear_done
    str xzr, [x0], #8
    b bss_clear_loop
bss_clear_done:
    mov x0, x19
    bl kernel_main
hang:
    wfe
    b hang
