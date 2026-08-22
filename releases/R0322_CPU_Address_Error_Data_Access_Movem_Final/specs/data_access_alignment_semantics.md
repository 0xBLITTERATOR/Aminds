# R0322 — Data-Access Alignment Semantics

## The `out_trapped` propagation design

Each of the 6 helpers gains a new final parameter, `int *out_trapped`.
Its own contract: the helper sets `*out_trapped = 0` at entry (before
the loop begins), and sets it to `1` only immediately before an early
`return AM_OK;` triggered by a wrapped call's own `trapped` flag. The
helper's own return value (`am_status_t`) retains its EXISTING
meaning unchanged - `AM_OK` still means "the helper completed without
an unrecoverable Memory-subsystem failure," which is now ambiguous
between "the transfer genuinely finished" and "an Address Error trap
consumed the instruction" without also consulting `*out_trapped`. This
mirrors the SAME two-signal shape (`status` plus `trapped`) the
`data_read16`/`data_read32`/`data_write16`/`data_write32` wrappers
themselves already use - the helpers simply propagate that same shape
one level up.

## The caller-side check, and why it must come first

Every one of the 28 calling handlers already has this shape:

```c
status = movem_X_YY_transfer(cpu, memory, register_list, ea, &final_ea);
if (status != AM_OK) {
    return status;
}

cpu->pc += N;
return AM_OK;
```

This Release changes it to:

```c
status = movem_X_YY_transfer(cpu, memory, register_list, ea, &final_ea, &trapped);
if (status != AM_OK) {
    return status;
}
if (trapped) {
    return AM_OK; /* the Address Error trap consumed this instruction */
}

cpu->pc += N;
return AM_OK;
```

The `if (trapped)` check MUST come before `cpu->pc += N;` - this is
the entire point of the propagation. Without it, a trap deep inside
the helper's own loop would still leave `status == AM_OK` (since the
helper's own `am_status_t` return channel only reports genuine Memory-
subsystem failures, not "a trap already handled this"), and the
caller would blindly advance `cpu->pc` by its own opcode-plus-
extension-word width - overwriting the exception vector address
`am_cpu_raise_address_error` had already written into `cpu->pc`, with
whatever `cpu->pc + N` happens to compute. This would not crash; it
would silently corrupt the CPU's own execution flow after a fault,
the worst kind of bug for an emulator whose entire purpose is
behavioral fidelity.

## `movem_l_re_pd_transfer`'s own two independent writes

This helper's own per-register body performs two SEPARATE
`data_write16` calls (low word at `ea+2`, high word at `ea`,
preserving Musashi's own real write order from R0308). Each is
independently wrapped, with its own `trapped` check immediately
following. An odd address can only ever affect BOTH writes identically
(they target `address` and `address+2`, which share the same
parity), so in practice either both trap or neither does for a given
register - but the code checks both independently rather than relying
on this parity argument, matching the uniform pattern used everywhere
else in the campaign and avoiding a subtle dependency on an unstated
invariant.

## The script fix specific to this Release

The caller-side conversion script (distinct from the general wrapper
script used in R0311-R0321) initially matched 27 of the 28 call sites;
`handle_movem_w_er_pcdi`'s own call to `movem_w_er_transfer` is
followed by `if (status != AM_OK) { return status; /* pc is NOT
advanced even though both extension words were already read */ }` - a
trailing comment the script's own single-line-comment assumption
missed, the SAME class of issue R0315 already fixed once for the
GENERAL wrapper script (a separate piece of code, sharing no
implementation with this Release's own caller-side script). Caught by
comparing the touched-handler count (27) against the expected count
(28, from the earlier direct `grep` enumeration) before trusting the
output; fixed by widening the trailing-text capture, then re-verified
to find exactly 28.
