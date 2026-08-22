# R0319 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0319 introduces no new primitives. It applies R0311's own
`data_read16` wrapper and the uniform conversion pattern to 45 more
call sites, across MULU's, MULS's, DIVU's, DIVS's, and CHK's own
entire memory-form family.

## Word-only, read-only: the same shape as R0317, now with heavier
## downstream arithmetic

Like R0317's own CMP/MOVEA/ADDA/SUBA/CMPA slice, none of these five
handlers writes to Memory, and each has exactly one `am_memory_
read16` call (no `.L` source form exists on real hardware for any of
them - MULU/MULS/DIVU/DIVS read a 16-bit multiplicand/divisor
regardless of their own wider result; CHK's own bound is always
16-bit). What differs from R0317 is the amount of arithmetic that
happens AFTER the read succeeds: a 16x16->32 widening multiply, a
32/16 division with its own separate zero-divide trap (an existing,
unrelated mechanism, untouched by this Release), or a signed bounds
comparison that can itself raise CHK's own exception (vector 6). None
of this downstream complexity affects the wrapper conversion, which
only ever sees the single `data_read16` call site.

## CHK's own two-trap ordering

CHK is the first handler in the campaign whose own non-alignment-
related logic can ALSO raise a CPU exception (vector 6, via the
existing `chk_check_bounds` helper, R0298/R0299, untouched by this
Release). The wrapper's own `if (trapped) return AM_OK;` early return
means that when the source read itself faults (an odd address), the
handler returns immediately - `chk_check_bounds` is never called, so
the bounds comparison is never even reached. A dedicated test
confirms this directly: an odd-address CHK with a value that WOULD
have been a genuine bounds violation (had the read succeeded) still
raises Address Error (vector 3), not a CHK bounds trap (vector 6) -
the pushed frame's own `pc` is loaded from vector 3's handler address,
not vector 6's.
