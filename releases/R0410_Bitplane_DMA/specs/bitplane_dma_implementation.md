# R0410 — Bitplane DMA Implementation Specification (binding)

Authority (§11.1): ADR-0026 rev 4 + the design rev 4. Where this
names a decision, do not re-decide it.

## S-1 Chipset state and registers
Per design §1's table — every field with its explicit reset line in
`am_chipset_reset` (memset covers init). The 25 selects join
`am_chipset_custom_write` as the DIRECT-REGISTER class (stores,
sign-loads, composing pointer halves — PTH bits 18:16, PTL 15:1, bit
0 forced; class returns before the SET/CLR derive-tail). Reads: none
(all W registers; direction mismatches → placeholder).

## S-2 The fetch engine (in `am_chipset_tick`)
Design §3 verbatim: the five-step gate (dmacon mask; BPU 0/7 gate;
vertical window; clamped-masked horizontal window; cell/plane
lookup); fetch via `am_memory_storage_read16` (out-param), pointer
+2 masked to bits 18:1, `bpl_dat` write, `bpl_fetched` and
`bpl_claimed` set. The modulo boundary per-CCK, enable-independent,
may fire >1×/line, mode-aware gate (pattern-cell AND ≤BPU; CC-16:
hires BPU=5/6 = planes 1-4 only), each add re-masked; the wrap
backstop defensive-and-unreachable (both-mode proof in the comment).
Overlay-blindness and re-entrancy comments in the R0406 style
(design §3's own text). `bpl_claimed` cleared each CCK before the
gate; set only on a claim.

## S-3 The DDF window rule
Design §4 verbatim: hardware mask ($F8/$FC), hardware clamp
($18/$D8), units 8/4 CCK anchored at masked-clamped start, last unit
at stop, +1 hires unit suppressed past $D8. The even-anchor and
no-truncation properties as comments at the computation.

## S-4 The arbiter and the trace
`am_chipset_bitplane_claims(chipset)` static-inline in the header
reading `bpl_claimed`; `cpu_slot_is_eligible` consults it for even
slots. `steal_wait` uint16 consumes the record's remaining reserved
half (24 bytes; `test_bus_trace.c`'s reserved assertion updates —
the ONE semantic test change); trace written with theft denials in
`steal_wait`, mis-phase in `waits`.

## S-5 The threaded storage path
All four public bus signatures + `enter_one_cck` +
`am_chipset_tick` gain `struct am_memory *storage` (real signature
order: `am_bus_cpu_cycle(bus, address, is_write, width, cls,
storage)`). `am_chipset.h` gains `struct am_memory;` forward decl,
NEVER includes `am_memory.h`. Callers: memory's accessors (pass
self); `am_machine.c`'s EIGHT sites (settle 303/362/442/464,
boundary 168/322/477, **elapse 340** — the stopped-CPU clause);
tests (their memory or NULL). The three header sentences amended
per the ADR's Amends (call-level "terminates"; `am_memory.h:127`'s
type-level half PRESERVED).

## S-6 The structural guard
`check_bus_discipline.sh` third check: participant TUs
(`am_chipset.c`, `am_cia.c`), comments stripped before grep, no
timed accessors, no `am_bus_*`, only `am_memory_storage_*`.

## S-7 Scheduled corrections (contracted here)
The stale I-6 discharge sentence in `am_chipset.c` (~line 458) →
"at the interlace-timing release". Design §7's ten groups are the
acceptance suite (`tests/machine/test_bitplane_dma.c`), including
group 4's both-ways gate, group 5's seven-case table, group 8's
CC-14/CC-16/clamp/bounded-loop cases, and the third check.

## S-8 Acceptance
Pristine baseline first (expect 26,151/0); after: full `verify`
green; the casualty sweep re-run against THIS implementation with
attribution (the R0408 discipline); standalone CIA core 88/88;
frozen files untouched; zero diffs outside named files; validation
report with §Target Validation naming-not-performing (Francesco's
alone).
