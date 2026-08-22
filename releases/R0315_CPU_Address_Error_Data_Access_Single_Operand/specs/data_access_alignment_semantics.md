# R0315 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0315 introduces no new primitives. It applies R0311's own four
wrapper functions and the uniform conversion pattern to 112 more call
sites, across CLR's, NOT's, NEG's, and NEGX's own entire memory-form
family.

## The discarded-read shape

CLR's own memory-form handlers perform a genuine `am_memory_read16`/
`read32` call whose RESULT is never used (`(void)discarded;` follows
immediately) - this is not a bug or dead code, but a deliberate
reproduction of real MC68000 bus behavior: even though CLR's own
destination value is always zero regardless of what was there before,
the real hardware still performs a read cycle before the write cycle
for a memory destination (documented in the handler's own doc
comment, referencing `AM_CPU_OPCODE_CLR_B_AI_MASK`'s own derivation
notes in `am_cpu.h`). Because this read is a genuine bus access, it is
just as subject to Address Error as any other - the wrapper correctly
traps on it, before the write is ever attempted, exactly matching what
real hardware would do.

## The conversion script's own comment-matching fix

The original script's `read_pat`/`write_pat` regexes captured a
SINGLE line of text after `return status;` before expecting the
closing `}`. CLR's own doc comment on the discarded-read failure path
spans three lines:

```c
status = am_memory_read16(memory, address, &discarded);
if (status != AM_OK) {
    return status; /* cpu completely untouched: the (discarded) read failed - real hardware
                    * performs this read before the write for a memory destination, see
                    * AM_CPU_OPCODE_CLR_B_AI_MASK's own doc comment in am_cpu.h */
}
```

The single-line regex's own final line (`(?P=indent)\}\n` immediately
after the comment) never matched this shape, so the call site was
silently left unconverted - no crash, no visible symptom, simply
invisible to the transform. Fixed by widening the comment capture
group to `(?P<comment>.*?)` under `re.DOTALL`, non-greedy, so it
correctly spans however many lines the trailing comment occupies
before the closing brace.

## Confirming no earlier Release was affected

A dedicated re-scan (a small Python script, not committed - it walks
every `handle_*` function matching R0311-R0314's own converted
prefixes and flags any remaining `am_memory_read16/read32/write16/
write32` call whose address argument does not start with `cpu->pc`)
found ZERO missed call sites in MOVE, ADD, SUB, AND, OR, ADDI, SUBI,
ANDI, ORI, or EORI's own handlers. CLR is the only mnemonic family in
this codebase using a multi-line trailing comment on this specific
code path. R0311-R0314 remain fully complete and correct as frozen -
this Release's own fix affects only CLR's own four call sites that
would otherwise have been converted in this same Release anyway (NOT/
NEG/NEGX use single-line comments and would have converted correctly
even under the old regex).
