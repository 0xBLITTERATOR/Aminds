# R0060 — Release-Specific Documentation

R0060 introduces **no new ADR** — the 55th consecutive Release
reaching this determination (after R0006 through R0059), reasoned
fresh against Manifest §7.5's actual bar despite introducing this
project's own FIRST read-modify-write instruction.

## Why a read-modify-write still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32` and `am_memory_write32`, both
   already existing since R0004, each called exactly as prior
   handlers already call them individually. ADR-0005's own contract
   governs HOW the CPU talks to Memory (through these primitives),
   never how MANY times, or in what read/write COMBINATION, a single
   handler may call them.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

Reading the destination's own current value before writing the sum
back is instruction semantics — it is what real MC68000 hardware's
own `<ea> = <ea> + Dn` genuinely requires — not a new subsystem
relationship or dispatch shape.

## Why this genuinely is a "first," worth stating plainly rather than
minimizing

Every one of MOVE's own ten write-direction mechanisms (R0026, R0030,
R0034, R0038, R0042, R0046, R0050) performed a PURE WRITE — the
source value completely replaced whatever was at the destination, no
read needed first. This Release's own Gate 0 explicitly checked
(rather than assumed) whether ADD's own write direction would follow
the same pattern, and found — via Musashi's own C decode logic, not
just its opcode table — that it does NOT: `<ea> = <ea> + Dn` requires
reading the destination's own current value first. This is recorded
as a genuine "first," not glossed over as "just another mirror
release" the way MOVE's own write-direction Releases always were.

## The key methodological point this Release reinforces

When a future mnemonic's own write direction is assumed to "mirror"
its read direction, VERIFY the actual semantic via the opcode table
(and, where the table's own row can't answer a genuinely semantic
question, Musashi's own C decode logic) before assuming a plain write
suffices. Not every instruction's own write form is a pure overwrite —
this Release is the concrete proof, worth remembering for SUB, AND,
OR (all of which have their own `<ea>` destination forms on real
hardware) when their own turn comes.

See `specs/add_dn_ai_semantics.md` for the full instruction-semantics
treatment, including the Musashi source excerpt that resolved the
read-modify-write question.
