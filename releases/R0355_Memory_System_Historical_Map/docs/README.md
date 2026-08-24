# R0355 — Release-Specific Documentation

R0355 replaces the 1 KB interim store (R0003) with the historical
address map of the reference A500 (ADR-0016), and migrates the test
tree's fault-injection mechanism from "an address the range check
rejects" to the test-local `-Wl,--wrap` memfault harness. Three things
in it are worth keeping.

## Sixty-nine tests were passing for a reason their names never stated

The migration's one genuine discovery. Every word- and long-size
failure-atomicity test that used an ODD address (0x3FF at the interim
edge, or an odd wrapped predecrement/push target) was, since R0272
introduced Address Error, never reaching the operand access its name
describes. The odd EA raised Address Error first; the exception's own
frame push, aimed at a wrapped supervisor stack, hit the range check;
and THAT failure propagated out as the AM_ERROR_INVALID_ARGUMENT the
test expected. Name, message, and mechanism disagreed — and the whole-
cpu memcmp still held, because am_cpu_raise_address_error rolls back,
so nothing visible ever contradicted the story.

The map exposed it: the frame push now lands in a silently-ignoring
window, the exception completes, and 69 tests failed not because their
property broke but because their hidden mechanism vanished. Each was
re-expressed at an EVEN effective address with the fault injected
there — the arming comment says why — so each now fails in exactly the
access its name claims. The address-error path itself lost nothing:
its frame-push failure atomicity has its own dedicated suites, which
were migrated on their own terms (armed at the wrapped frame
addresses).

The lesson, recorded for future migrations: a test that "proves A via
directed failure" proves only that SOME failure propagated. When the
failure mechanism is retired, re-run the test against the new core and
watch WHERE it fails before assuming the migration is mechanical.

## A word transfer resolves each of its bytes

ADR-0016 U1 made resolution per 16-bit cycle. Implementation pushed it
one honest step further: within one word transfer, EACH BYTE resolves
its own masked address. For every access interior to a window this is
byte-identical to the obvious `p[0]/p[1]` composition; at a window's
last byte it is the difference between defined behaviour and indexing
one past a storage array (a word read at $FFFFFF would otherwise read
`rom[0x40000]`, which does not exist). Real hardware cannot issue a
word cycle at an odd address at all — Address Error, the R0003
deferred gap — so no historical behaviour is invented; an
out-of-bounds index is simply kept impossible, and the suite pins the
seam ($FFFFFF composes ROM's last byte with chip's first).

## The catalog was measured, not derived

Gate 0's enumeration was produced by building the new core against the
unmigrated tree and letting the failures enumerate themselves — 59
suites, 700 functions, 1,410 assertions — then migrating in verified
passes (a parser per addressing-mode family, each armed address
derived from the function's own seeds and register values, every edit
count-asserted). The full per-function table is in
`migration_catalog.md`. The ADR's Gate-2 figure of 421 functions was
not wrong; it measured grep-coupling to the range check alone, and the
delta (sign-extension and size-bit proofs, API-contract tests) is
exactly the set that failed for the map's OTHER reasons.

## Gate 3 model deviation (rule 14)

The recorded recommendation was Opus via
`gate-new-mechanism-implementation`. Three consecutive 529 Overloaded
responses on that subagent invocation confirmed unavailability for the
window; the release fell back — as its plan recorded in advance — to
main-session implementation on the session's configured model
(claude-fable-5, effort max, per the user-level settings), with this
note as the rule-14 record. The tree was verified clean after each
failed invocation; the subagent wrote nothing.
