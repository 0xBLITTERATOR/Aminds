# R0323 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0323 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 21 more call
sites, across PEA's, JSR's, BSR's, RTS's, RTR's, RTE's, and LINK's own
implicit stack accesses.

## The current-mode A7 alias, and RTE's own explicit ssp

PEA, JSR, BSR, RTS, RTR, and LINK all derive their own push/pop
address via `am_cpu_get_a7`/`am_cpu_set_a7` - the SAME mechanism that
already resolves to `usp` in User mode or `ssp` in Supervisor mode
(established long before this Release). The wrapper's own function-
code derivation (`data_access_function_code`, R0311) uses the
identical Supervisor-bit check, so it naturally agrees with whichever
stack is actually active - no new logic needed. RTE is the one
exception: it is privileged (gated by `enforce_supervisor_or_raise_
privilege_violation`, R0281, checked FIRST), and always pops from
`cpu->ssp` directly, never through the current-mode alias - this was
already RTE's own established behavior (distinct from RTR's own
unprivileged current-mode-alias behavior, confirmed by R0296's own
original design), unaffected by this Release beyond gaining the same
alignment check.

## The reentrancy question, resolved by inspection

`am_cpu_raise_exception` and `am_cpu_raise_address_error` (R0279/
R0310) push their own exception frame via plain `am_memory_read16`/
`read32`/`write16`/`write32` calls - NOT the CPU-level wrapper
functions this campaign has been converting handlers to use. This is
not an oversight; it is the deliberate original design (the trap
machinery cannot recursively call itself to raise a SECOND Address
Error while raising the first one, without a real design for
reentrant/nested exception handling this codebase does not have).
Consequence: if `cpu->ssp` happens to be odd at the moment ANY trap
fires - whether from one of the 871 already-converted sites, or from
one of THIS Release's own 21 SP-relative sites - the frame push
proceeds at that odd address without complaint, exactly as it already
did before this Release. Converting the 21 SP-relative sites does not
change this in any way; it only adds the SAME kind of check these 21
sites' own faulting stack pointer (not the trap machinery's own
target `ssp`) already needed, matching every other converted family.

## The `handle_bsr` false positive

`handle_bsr`'s own optional 16-bit displacement extension word is
read via:

```c
base = cpu->pc + 2u;
...
status = am_memory_read16(memory, base, &ext_word);
```

The conversion script's own exclusion rule checks whether a call
site's address argument TEXTUALLY begins with `cpu->pc` - `base` does
not, even though its VALUE always does (assigned two lines earlier
and never reassigned before this read). The script therefore wrapped
this call, converting a read that can never be odd (since `cpu->pc`
is guaranteed even at handler entry, R0310, and `+2u` preserves
evenness) into a `data_read16` call whose own `trapped` branch could
never actually be taken - functionally harmless (the check would
always pass), but semantically wrong: it implies this read CAN fault,
contradicting the very reasoning this campaign's own exclusion rule
is built on. A post-conversion scan (checking every touched
function's own call count against the pre-computed inventory) caught
the discrepancy (`handle_bsr` showed 2 conversions where 1 was
expected) before the file was built or tested. Reverted to a plain
`am_memory_read16` call; `handle_bsr`'s own push (`data_write32` at
`new_a7`, the genuinely computed address) remains correctly wrapped.

This is the fourth instance of this exact shape in the codebase
(after `handle_bra`, `resolve_dbcc`, `resolve_conditional_branch`,
all identified and excluded by the R0312 Gate 0 inventory before ANY
script ran against them) - `handle_bsr` was the first of the four to
actually be run through the mechanical script, since it happened to
share a name prefix with an in-scope family this Release converts.
