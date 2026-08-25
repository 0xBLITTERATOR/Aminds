# R0383 — The Odd-Target Fault Is a Prefetch Question. Handing It Over.

**Status:** FROZEN — **Date:** 2026-08-25
**CPU behaviour changed:** **none.** `git diff` on `src/` and
`include/` is empty.

## 1. The instruction this release was given

Campaign brief §4.5, verbatim:

> *"**This is the one release in the campaign that may touch S-1's
> boundary.** If Gate 0 concludes that resolving it requires a prefetch
> model, R0383 stops, records that conclusion with its evidence, and
> hands the question to Francesco. **It does not proceed.**"*

**Gate 0 concludes exactly that. R0383 stops.**

## 2. First, the scope this release did NOT inherit

R0378 refuted §4.5's premise. There is **no RTR-specific inconsistency**:
RTR contributes 1,215 cases to *"only the corpus raises one"* and zero to
*"both raise"*, behaving identically to RTS, JMP, JSR, BSR, Bcc, DBcc and
RTE. What is different about RTR is that it publishes a CONVENTION cell
in all 2,500 cases — numbered convention **X-C5**, a *timing* matter,
because Table 8-12's printed `20(2/0)` is semantically impossible.

So the real subject is **one uniform question across eight families**:

| BSR | RTS | JMP | RTR | JSR | Bcc | DBcc | RTE | total |
|---|---|---|---|---|---|---|---|---|
| 1,271 | 1,237 | 1,228 | 1,215 | 1,159 | 670 | 632 | 614 | **8,026** |

## 3. Gate 0's architectural question, and the manual's answer

*At what point does a 68000 detect an odd instruction address?*

**MC68000 User's Manual, §6.3.10 Address Error, verbatim:**

> *"An address error exception occurs **when the processor attempts to
> access a word or long-word operand or an instruction at an odd
> address**. An address error is similar to an internally generated bus
> error. **The bus cycle is aborted**, and the processor ceases current
> processing and begins exception processing."*

The fault belongs to the **attempted access**, not to the instruction
that computed the address. A `JMP` to an odd address does not fault
*during* the `JMP`; the fault arises when the processor **attempts to
fetch an instruction** there.

**This model already implements exactly that.** Executed directly —
`JMP $00001001` at `$1000`, Address Error vector at `$2000`:

```
  before                 pc=00001000 ssp=00008000 sr=2700
  step 1 (the JMP)       status=0
  after the JMP          pc=00001001 ssp=00008000 sr=2700
  step 2 (the fetch)     status=0
  after the fetch        pc=00002000 ssp=00007FF2 sr=2700
  frame: 00 1E | 00 00 10 01 | 00 00 | 27 00 | 00 00 10 01
```

SSW `$001E` — read, **instruction**, FC 6 supervisor **program**. Fault
address `$00001001`. Vector 3 taken, fourteen bytes stacked.

**The same exception, the same status word, the same fault address, the
same vector.** One step later.

## 4. Why it is one step later, and why that is S-1

The 68000 **prefetches the next instruction word while completing the
current one**. The corpus's single-instruction step therefore sees the
fault inside the transferring instruction. This model has no prefetch
pipeline — disclosed simplification **S-1** — so the attempted fetch,
and with it the fault, falls at the start of the next step.

**Nothing about the exception differs. Only where the step boundary
falls.** Over any program the sequence of exceptions is identical;
the two models disagree about which `am_machine_step` call contains it.

Closing that requires modelling the prefetch. There is no smaller
change: the difference *is* the pipeline.

## 5. The proposal, for Francesco (§6.3)

**Question:** should Aminds model the MC68000's prefetch pipeline?

**What it would buy.** The 8,026 cases above; the instruction-register
word of every group-0 frame, which currently diverges in 100% of cases
because it carries whatever the pipeline holds; and instruction-boundary
fidelity for anything that later inspects a frame.

**What it would cost, and this is the honest part.** A pipeline is CPU
state that every instruction touches. It is not a contained change like
R0379's or R0382's — it would reach `am_cpu_execute_instruction` itself
and would need its own ADR, its own Gate 2 review, and very likely its
own milestone. R0378's Gate 0 also established that the stacked **program
counter** would still diverge, because the manual calls it
**"unpredictable"** — so a pipeline would close the IR word but not the
PC words.

**What it is not needed for.** No historical Amiga software depends on
which step boundary contains an address error; the exception, its
vector, its fault address and its status word are already right. This is
fidelity of *attribution*, not of behaviour.

**My recommendation:** not now. The Custom Chipset milestone is the
larger and less specified work, and it does not depend on this. But the
question is genuinely open and genuinely architectural, and it is
recorded here so it can be decided rather than forgotten.

## 6. Verification

- `git diff` on `src/` and `include/`: **empty**.
- `verify`: 25,446 PASS, zero FAIL. MCL68: `ALL_DONE` at 1,611,724.
