# R0387 — Line 1010 and Line 1111 Emulator Traps

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

The brief called this *"the one that matters most and the one that
looks least like a feature."* That is the right description. It adds no
instruction. It removes the last 8,192 opcodes for which this machine
answered a guest with an error status instead of doing what a 68000
does.

## 1. Gate 0, question one: the vectors and the entry cost

### The architecture specifies these traps — they are not a decode gap

**MC68000 User's Manual §6.3.6, verbatim:**

> *"Word patterns with bits 15–12 equaling 1010 or 1111 are
> distinguished as unimplemented instructions, and separate exception
> vectors are assigned to these patterns to permit efficient
> emulation. […] These separate vectors allow the operating system to
> emulate unimplemented instructions in software."*

This is the distinction the release exists to draw. An **illegal**
instruction is a bit pattern that matches nothing; an **unimplemented**
one is an architecturally reserved line that the hardware deliberately
routes somewhere the OS can pick it up. A 68000 with a hole here has
not merely failed to decode something — it has broken the contract the
era's emulation libraries were written against.

### Vector numbers — Table 6-2, verbatim rows

> `A 10 40 028 S D Line 1010 Emulator`
> `B 11 44 02C S D Line 1111 Emulator`

Vector **10** at **$028** for line A; vector **11** at **$02C** for
line F.

### Entry cost — a derivation, disclosed, not a table lookup

The brief said *"confirm the entry cost cell."* **The cell does not
exist.** Table 8-14 has rows for Address Error, Bus Error, CHK, Divide
by Zero, Illegal Instruction, Interrupt, Privilege Violation, RESET,
Trace, TRAP and TRAPV — and none for either emulator vector. Reporting
a confirmation would have been fabricating one.

What is published is **34 (4/3)** — Illegal Instruction's own tabulated
cell — on the manual's own statement that the processing is the same
shape:

> *"Exception processing for illegal instructions is similar to that
> for traps. After the instruction is fetched and decoding is
> attempted, the processor determines that execution of an illegal
> instruction is being attempted and starts exception processing."*

It is **corroborated, not established** — R0367's S-6 forbids an oracle
outranking the manual — by the reference corpus agreeing at 34 clock
periods, 4 reads and 3 writes in **5,000 of 5,000** cases across both
lines. The cell is recorded in the source as a derived convention: if a
primary source is ever found that tabulates these rows differently,
that source wins and the cell changes.

## 2. Gate 0, question two: does Kickstart 1.3 install handlers?

The brief asked this separately and said to **state the answer rather
than assume either way**. The honest answer is that **this session
cannot close it from the Authorized sources**, and here is exactly why
and what would close it.

- The ROM Kernel Reference Manuals are an Authorized source (§4.3.1)
  but no copy of the relevant Exec material is present in this
  repository or on this host.
- No Kickstart 1.3 ROM image exists on this machine, so the question
  could not be settled by direct inspection either. And it could not
  have been settled by *static* inspection in any case: the Amiga's
  vector table lives in RAM at $000000–$0000FF, and Exec populates it
  at run time — a ROM image alone does not answer the question, a
  booted system does.

**Recorded as an open Gate 0 item, deliberately not guessed.** What
closes it: the RKM *Exec* material on exception and trap handling, or
observing a real 1.3 boot once the Historical Boot milestone provides
one. Naming a behaviour from recollection would be exactly the
fabrication §6.4 forbids, and the temptation to do so was real because
the plausible answer is easy to state.

**Why it changes nothing here.** What the CPU does is fully determined
by the manual and is the same either way: read the longword at $028 or
$02C, push the group-2 frame, jump there. Whether the address found
there belongs to a real emulation handler, an Exec default that raises
an alert, or uninitialised memory is the **guest's** business, and
modelling it faithfully means jumping to whatever is there. The
consequence statement in §5 below is therefore written to be true under
either answer.

## 3. What changed

Two dispatch rows, two three-line handlers, two entry-cost cells.

Mask `0xF000` is total and deliberate: every one of the 4,096 opcodes
in each line is unimplemented on a 68000, so there is no sub-pattern to
carve out and carving one out would be the defect. Confirmed by direct
enumeration that the 1,512 pre-R0387 rows claimed **zero** opcodes in
`$A000–$AFFF` and **zero** in `$F000–$FFFF`, so the rows introduce no
adjacency hazard and their table position cannot matter.

The pushed PC is the **faulting instruction's own unadvanced address**
— the shape ILLEGAL (R0279) and Privilege Violation (R0281) already
use, not TRAP's advanced address, because the instruction never begins
executing its own effect. Corroborated at 5,000/5,000.

## 4. Two tests this release correctly broke, and the lesson

Two tests used a hard-coded A-line opcode as their *"an opcode the
dispatcher rejects"* sentinel. Both failed, and both were **right to
fail**: `0xA000` stopped being undecoded.

One of the two carried a comment describing `0xA000` as *"a real
MC68000 instruction word this project has simply not decoded."* Both
halves of that were wrong, and the manual quoted in §1 says so.

The fix is not a better constant. **Every fixed sentinel of this kind
rots**, because every opcode this model does not decode today is one it
is supposed to decode in the end. Both tests now **derive** the
sentinel by asking the dispatcher, and both state what should happen
the day none is found: the test has outlived its subject and should be
deleted, not repaired.

## 5. The consequence

Before this release, guest code reaching an A-line or F-line word got
an error status out of the machine — a host-level event with no
counterpart in the hardware. From this release it takes an exception
through vector 10 or 11 and **the guest's own handler runs**, which is
what the silicon does.

## 6. A defect this release found in its own instrument

The headline claim is corpus-wide, so the denominator had to be
trustworthy — and it was not.

`am68k_vectors.c` carried `MAX_RAM 64` while MOVEM.l reaches **70**
initial RAM entries, so five cases hit the guard and were skipped
**silently**. R0378 raised exactly this constant in the *frame*
instrument and did not raise it in the *runner*. Every MOVEM.l
percentage this runner has ever printed was therefore computed over
2,495 cases while claiming the family.

Fixed two ways, because the constant was the smaller half of the
problem: `MAX_RAM` is now 256, and **every** parse-failure path
increments a counter that is printed unconditionally, including when it
is zero. A dropped case is a lie in every percentage under it.

## 7. Result

| | before | after |
|---|---|---|
| corpus refusals | 5,000 | **0** |
| corpus cases read | 317,495 | **317,500** |
| silently dropped | 5 | **0** |

**Every one of the 127 families in the reference corpus is now
decoded.** Both new families agree with the corpus at **2,500/2,500 on
all five dimensions** — registers, sr, pc, memory and cycles — on the
first measurement.

Dispatch arithmetic, predicted from the masks before being observed:
1,512 → **1,514** rows, 45,832 → **54,024** covered, 19,704 →
**11,512** uncovered. Measured exactly.

`verify`: **25,447 PASS, zero FAIL.** MCL68: `ALL_DONE`.
