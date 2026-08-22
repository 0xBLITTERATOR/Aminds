# R0310 — Address Error (Instruction-Fetch) Semantics

## Trigger

Real MC68000 hardware raises Address Error whenever a WORD or LONG-
sized access targets an ODD address — byte accesses have no alignment
constraint. This Release wires exactly ONE trigger: `am_cpu_execute_
instruction`'s own opcode fetch, checked at the very start, before
`am_memory_read16` is ever called.

```
am_cpu_execute_instruction(cpu, memory):
    if cpu->pc is odd:
        function_code = supervisor(cpu) ? 6 : 2   # program space
        return am_cpu_raise_address_error(cpu, memory, cpu->pc,
                                           function_code, is_write=0,
                                           is_instruction=1)
    # ...existing opcode fetch and dispatch, unchanged
```

## The Group-0 Exception Frame

Cross-checked directly against Musashi's own `m68ki_stack_frame_
buserr` — the real MC68000's own frame for a Group 0 (bus/address
error) exception is 7 words (14 bytes), NOT the 3-word (6-byte)
frame every other trigger in this codebase uses:

```
ssp+0  (2 bytes): status word
ssp+2  (4 bytes): faulting access address
ssp+6  (2 bytes): IR (instruction register)
ssp+8  (2 bytes): sr (the PRE-exception value)
ssp+10 (4 bytes): pc (the PRE-exception value)
```

Push order matches real hardware exactly: pc first, then sr, then
IR, then the fault address, then the status word — the LAST value
pushed ends up at the LOWEST address (the new top of stack).

## Status Word Encoding

```
bit 4: R/W    - 0 = write, 1 = read
bit 3: I/N    - 1 = instruction, 0 = not (data)
bits 2-0: FC  - 3-bit function code
```

For this Release's own instruction-fetch trigger: R/W is always 1
(a fetch is always a read), I/N is always 1 (always an instruction),
and FC is 6 (supervisor program) or 2 (user program) depending on the
current Supervisor bit.

## The IR Field — A Disclosed Placeholder

Real hardware's own IR field holds the CPU's own current instruction
register at the time of the fault. For an instruction-fetch address
error specifically, the fetch that would populate IR never
successfully completes — the very fetch IS the fault. This codebase's
own execution model (`am_cpu_execute_instruction`, ADR-0006) is a
single per-call decode-and-execute step with no persistent "current
instruction register" tracked as CPU state between calls. There is no
real value to report here, not merely an unimplemented one — this
Release pushes a fixed `0x0000` placeholder, disclosed explicitly
rather than fabricating a plausible-looking value.

## Function Code

Standard MC68000 function-code encoding: `1` = user data, `2` = user
program, `5` = supervisor data, `6` = supervisor program (`0`, `3`,
`4`, `7` are reserved or CPU-space uses, not applicable here). This
Release's own instruction-fetch trigger always uses the "program"
codes (`2`/`6`), derived directly from `cpu->sr`'s own Supervisor bit.

## Post-Trap State

Identical to `am_cpu_raise_exception`'s own established behavior:
Supervisor is set, Trace is cleared, `pc` is loaded from the vector-3
handler address (read via the same `vector_number * 4` pattern), and
`ssp` is decremented by the frame's own full size (14, not 6).

## Non-Atomic Failure Policy

Matching `am_cpu_raise_exception`'s own already-disclosed policy for
its two-write frame, now extended to a five-write one: on any Memory
access failure (the vector read, or any of the five frame writes),
the function returns the failing status immediately; frame writes
already committed earlier in the same call are NOT rolled back.

## Explicitly Deferred: Data-Access Alignment

This Release checks ONLY the instruction-fetch path. Word/long DATA
accesses — the reads and writes every individual instruction handler
performs against its own computed effective address — are NOT
checked for alignment by this Release. An odd effective address
computed by, say, a DI-form handler's own displacement addition will
still be accessed without any alignment error, exactly as it always
has been. This is the "materially larger" rollout ADR-0009 originally
anticipated, deliberately deferred to a future Release.
