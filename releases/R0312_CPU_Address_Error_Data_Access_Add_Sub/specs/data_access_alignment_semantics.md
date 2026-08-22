# R0312 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0312 introduces no new primitives. It applies R0311's own four
wrapper functions (`data_read16`, `data_read32`, `data_write16`,
`data_write32`) and the uniform three-line conversion pattern to 92
more call sites, across ADD's and SUB's own entire memory-form
family. See R0311's own `specs/data_access_alignment_semantics.md`
for the wrapper functions' full signatures and behavior - unchanged
here.

## The conversion script

A Python script located each `status = am_memory_read{16,32}/
write{16,32}(memory, ADDR, ...)` call followed by its `if (status !=
AM_OK) { return status; ... }` guard, inside every `handle_add_*` and
`handle_sub_*` function. Any call whose `ADDR` argument textually
begins with `cpu->pc` was excluded (extension-word reads - always
even, per R0310's own instruction-fetch guarantee that `pc` itself is
even at handler entry, and R0311's own established reasoning that
`pc + literal-even-offset` can never be odd). Every remaining call was
rewritten to the wrapper form, with a `if (trapped) { return AM_OK;
}` follow-up inserted, and one `int trapped;` local declared per
touched function (inserted immediately after that function's own
existing `am_status_t status;` declaration).

## Two distinct shapes proven

**Plain Address Register Indirect** (e.g. `ADD.W (An),Dn`,
`AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`): a single read at
`read_address_register(cpu, reg_src_an)` - the same shape R0311's own
MOVE slice already proved, now confirmed to generalize to ADD's/SUB's
own read-modify-write destination form too (`ADD.L Dn,(An)`,
`0xD190`: read at `address`, then write at the SAME `address` after
computing the sum - both calls independently wrapped, both correctly
trap on the identical odd address without double-processing).

**Displacement and PC-relative forms** (e.g. `ADD.W (d16,An),Dn`,
`0xD068`; `ADD.W (d16,PC),Dn`, `0xD07A`): TWO reads in the same
handler with different treatment. The extension-word read happens
first, at `cpu->pc + 2u` - excluded by the script's own rule, stays a
plain `am_memory_read16` call, always succeeds for a well-formed
opcode stream. The displacement value is then added to a base
(`read_address_register(cpu, reg_src_an)` for DI, or `cpu->pc + 2u`
itself - the address of the extension word - for PCDI) to produce the
COMPUTED operand address, which is what gets wrapped. This address CAN
be odd even though the extension-word read that produced the
displacement value never is - proving the exclusion rule correctly
distinguishes "the address literally IS `cpu->pc + constant`" (never
odd, excluded) from "the address is DERIVED FROM `cpu->pc` via
arithmetic with a runtime value" (can be odd, wrapped).

## Fault-address precision confirmed

For both DI and PCDI forms, the pushed frame's own fault-address field
was confirmed to equal the COMPUTED operand address, not the extension
word's own (always-even) address - directly verifying the wrapper
captures the actual faulting access, not merely "some address near
this instruction."
