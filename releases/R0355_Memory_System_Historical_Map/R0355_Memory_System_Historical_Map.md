# Release R0355
## Memory System — The Historical Address Map

**Release ID:** R0355 · **Status:** FROZEN (Gate 5, 2026-08-24)
(ADR-0016 D1/D2/D6, first of the three-release split; Accepted subject
to ratification)
**Milestone:** Memory System · **Manifest** 1.3 · **Roadmap** 1.3
**Gate 3 model:** recorded recommendation Opus via
`gate-new-mechanism-implementation`; executed as MAIN-SESSION
implementation on the session model (claude-fable-5, effort max) after
three consecutive 529 Overloaded responses confirmed the subagent
unavailable for the window — the release plan's own recorded fallback,
noted per rule 14 (docs/README.md carries the full record).

# 1. One concept

The historical address map: per-cycle region decode over the 24-bit
space, chip/ROM storage, 24-bit masking with wrap, conventions
H-M1/H-M3/H-M5, `am_memory_load_rom`, retirement of the interim store —
and the disclosed migration of the test tree's fault-injection
mechanism to the `-Wl,--wrap` harness (ADR-0016 D8).

# 2. Interim posture, disclosed

Until R0356 delivers the access class, every window times as
ARBITRATED through the unchanged R0352 bus engine. No overlay yet
(R0357): composed reset still fetches zeros from chip — today's
behaviour, unchanged.

# 3. Gate trail — executed

Gate 0/1: this document + specs/, and the migration enumeration
produced EMPIRICALLY (build the new core, run everything: 59 failing
suites / 700 functions / 1,410 assertions — docs/migration_catalog.md).
Gate 2: ADR-0016's two-pass review (this release implements reviewed
decisions). Gate 3: main session under the recorded fallback (header
note; rule 14). Gate 4: full `verify` PASS — 118/118 suites, zero
warnings, zero-diff on every protected file (spec Sec 8), stale-text
audit clean. Gate 5: frozen 2026-08-24. Target: N/A (host-side; the
16 KiB target-stack design constraint is recorded in
target/NOT_APPLICABLE.md, no target code changes).

# 4. Disclosures beyond the spec (No Magic)

1. **Per-byte word transfers.** Within one word transfer each byte
   resolves its own masked address — U1 extended one step, so a word
   access at a window's last byte ($FFFFFF) composes across the seam
   instead of indexing one past a storage array. Interior accesses are
   byte-identical to the plain composition; the suite pins the seam.
   Real hardware cannot issue an odd-address word cycle at all (the
   R0003 deferred Address Error gap), so nothing historical is
   invented.
2. **Harness persistence.** `memfault_fail_address` stays armed until
   reset/re-arm: the range check it replaces failed on EVERY call, and
   the migrated tests keep the closest semantics (memfault.h states
   the contract; the spec left persistence open).
3. **The even-EA re-expression.** 69 word/long failure tests used odd
   failing addresses and were in fact passing through the
   Address-Error frame push hitting the range check — not through the
   operand access their names claim. Re-expressed at even EAs, fault
   armed there (docs/README.md tells the story; the address-error
   suites keep their own coverage).
4. **Interim timing posture** (Sec 2) is asserted by the new suite's
   two odd-slot parity checks, each commented as the assertion R0356
   will legitimately update — a scheduled expiry in the R0326 style.
