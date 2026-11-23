# R0568: blind Gate 2 Architecture Review, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Input:** `r0568-gate0` at `3b4bb7fa`, read-only. The rework is `92a5a6f3`, diffed against `0282ed8e`.
- **Sources checked:**
  - DDI 0487 M.d, p.11282-11285, re-extracted (sha256 `80d589a4…`).
  - xHCI 1.2c: p.93-94, p.116-118, p.372, p.408.
  - USB 2.0: p.271, p.274, p.400, p.435, p.447, p.451-452.
  - USB 3.2 §8.9.2.
  - R0567 on `r0567-gate0`: spec §7-8 and the ADR-0089 register.
  - ADR-0074 D6, ADR-0075 D5, ADR-0079 D2.3, ADR-0084 row 3a, Roadmap v2.3 §9B.
- **Experiments:** the project's `aarch64-none-elf` GCC 15.2, used to assemble the CNTKCTL sequence and to compile -O2 probes for C-7.
- **Recorded by:** the coordinating session, from the reviewer's final message.

## Recommendation: BLOCKED

The design is unchanged. Two text corrections under §6.4 (B2-1, B2-2) and seven conditions remain. Next step: apply them, then run a third narrow re-review limited to those lines, then send to Francesco for ratification.

## Attempt-1 findings

| Finding | Disposition |
|---|---|
| B-1 (a) EVNTIS | **Resolved.** The extract is verbatim. The field layout is EVNTEN [2], EVNTDIR [3], EVNTI [7:4], EVNTIS [17], and `~0x200FC` / `0xB4` are correct: 0xFFFFFFFF gives 0xFFFDFFB7 and 0x00020000 gives 0xB4. Both immediates assemble. |
| B-1 (b) | **Partly resolved.** The quote is verbatim, but the derivation is B2-2. |
| B-1 (c) | **Resolved.** Footnote 106 and §8.9.2 are verbatim. Wording note: N2-1. |
| B-1 (d) | **Resolved.** The ADR-0075 quotes are accurate, and row 11 is an amendment naming ctl, stat, logw and logr, in ratifica line 17. Note N2-2. |
| C-1, C-3, C-5, C-6, C-8, C-12 to C-15, N-1 to N-13 | **Resolved.** C-8: `ldar w0, [x19]` assembles as `88dffe60`, and the offset form is rejected. C-14: Roadmap v2.3:400 has "interrupt IN" in P4's row, and the disclosure is accurate. |
| C-2 | **Resolved, with a gap:** C2-5. |
| C-4 | **Resolved, with a spec disagreement:** C2-7. |
| C-7 | **Not resolved:** C2-3. |
| C-9 | **Resolved for MU9 and MU11.** New problem for MU5b and MU5c: C2-4. |
| C-10 | **Resolved in intent,** with one false trigger and some gaps: C2-1. |
| C-11 | **Resolved in intent,** with a false claim (B2-1), missing outcomes and an over-broad VOID (C2-2). |

## BLOCKING

### B2-1: D15.5 (a)'s "a refutation there stops boot 2 by the RESULT gate" is false

**Where:** `adr:747-748`.

**Why it is false:** R0567's own L24 makes RESULT PASS depend on S3, S6, S7 (evidence), S8 and S12 only. R0567 §8 says "the hypotheses do not enter the verdict" (ADR-0089 D8.6). R0568's T-READ2 (e) itself builds a boot-1 capture that has RESULT PASS with H11 REFUTED.

**Fix:**
- Delete the parenthetical.
- State that the hypotheses do not gate RESULT, so the case is covered by (c)'s VOID.
- Correct `ratifica.md:72-75` and `sitting_plan.md:122ff` to match.

### B2-2: the hub request bound with a data stage

**Where:** `adr:669`, `spec:417`, both tagged [PRIMARY].

**Why it is wrong:**
- p.447 gives "setup to first data stage 50 ms" and "between each subsequent data stage 50 ms". §9.2.6.4 (p.274) uses the same structure with "data packet". So one Data TRB of n packets is allowed 50·n ms.
- This matters in practice: a full-speed hub with an 8-byte EP0 needs about 4 packets for its configuration descriptor.
- The standard-request data stage of 500 ms (`adr:665`, `spec:415`) is similarly shorter than §9.2.6.4 allows.

**Fix:** bound the hub Data TRB at 50 ms × ceil(wLength / MPS), then 50 ms to the Status TRB, citing p.447 and §9.2.6.4. Alternatively, mark the bound [CONV] and set it at or above the source's figure. Treat the 500 ms bound the same way, or say plainly that it is shorter than §9.2.6.4.

## CONDITIONS

### C2-1: core 0's disable (C-10)

**What is sound:**
- The stalled-counter window. Core 3 polls about 13,184 times a second. The longest legitimate step is START, about 4.2 s (W2 2,000 ms + W3 2,100 ms + W11 100 ms). The CRR 5 s wait is timer-driven. The 10 s window is therefore safe, and load makes it safer.
- Link-up-only writing.

**What fires falsely:** with start = 2 after a FAIL in B1-B6, core 3 never polls, so trigger (d) fires "stalled".
- Link down: "pending" is printed forever.
- Link up with no device: core 0 makes a config write to a device that may be absent.

This contradicts T-BOOT's "Command = 0 written exactly once".

**Fix:**
- Make (d) apply only when ctl.start == 1.
- A torn status read counts as neither equal nor different.
- State how often core 3 publishes stat.polls (at least once a second).
- Write the 4.2 s versus 10 s comparison into D13.7 (d).
- Make 6.12 (b) consistent with the pending rule.
- Print the pending line on the state change only.

### C2-2: the stacked case (C-11)

**Missing outcomes.** R0567's reader also produces:
- H17 as INFO or NOT-REACHED only;
- H9a as INFO;
- H8/H9b as NOT SEPARABLE;
- H9b as NOT-REACHED when pre = 1.

D15.4 and D15.5 cannot be satisfied for H17, and pre = 1 forbids building B6.

**Mislabel.** H17 is link speed and width (Link Status at RC cap 0xAC + 0x12), not "the inbound window" (`spec:238`, `adr:804`).

**Masking.** VOID works on whole hypotheses, and H11 bundles MaxPorts, MaxSlots, CSZ, spb and PAGESIZE, most of which P3 copes with. A real P3 bug in C1 could become VOID because MaxPorts = 4 refutes H11.

**Fix:**
- Drop H17 from P3's dependencies: P3 only prints it.
- Define how INFO, NOT SEPARABLE and NOT-REACHED-by-pre=1 count. P3's B steps rest on "S1 RESULT PASS with P2's code unchanged".
- Apply VOID only when the failing row uses the refuted value. Gate 3 records the dependent part.
- Have the VOID line print the P3 failure detail.
- In D15.5 (a), carry D15.4's split: a text change goes back to him; a value change inside a declared convention belongs to Gate 3.

### C2-3: C-7 does not empty .rodata (GCC 15.2 probe)

With `-O2 -mgeneral-regs-only -mno-outline-atomics -fno-jump-tables`:
- A value-returning switch produces **`CSWTCH.1`** in .rodata, because switch conversion is not covered by `-fno-jump-tables`.
- A local `uint32_t t[12] = {…}` produces an anonymous **`.LC`** blob, 0x30 bytes even with `-fno-tree-switch-conversion`.
- `struct ctx z = {0}` produces a **`memset`** call.

U10 and U3 would catch these, but D1.1's claim (`adr:170`) is false, and U4's nm-based ELF clause (`spec:280`) misses the `.LC` blobs.

**Fix:**
- Add `-fno-tree-switch-conversion`.
- Forbid automatic aggregates with non-zero constant initialisers, and large zero-initialised aggregates.
- U4 checks that the `.rodata*` section sizes are 0 (`objdump -h`).
- Correct D1.1.

### C2-4: U5, MU5c and U2

**U5 and MU5c.** `bic x0, x0, #0xfc` disassembles as `and x0, x0, #0xffffffffffffff03`, and `bic #0x20000` as `and x0, x0, #0xfffffffffffdffff`. So U5 fails correct code, and MU5c has no text to plant.

**U2.** ADR U2 (`adr:251`) says "one bic" while the spec has two; under §11.1 the ADR wins. Spec U2's whole-sequence match (`spec:272`) makes MU5b and MU5c fail {U2, U5}.

**Fix:**
- Write U5 and MU5c against the `and` forms.
- ADR U2: two masking instructions.
- Expected sets {U2, U5}, or narrow U2's match.

### C2-5: the default-address token when a device is abandoned (C-2)

**Problem:** E4 (slot full), E6 after its retry, and E7 leave a device at address 0 on an enabled port (`spec:461`).
- If the token is released, two devices can sit at address 0, and the fake's violation (`spec:805`) fires.
- If the token is kept, enumeration deadlocks.

**Fix:** disable the port first, then release the token.
- Root port: PED = 1 (xHCI p.372, "A port may be disabled by software writing a '1' to this flag").
- Hub port: ClearPortFeature(PORT_ENABLE) (USB 2.0 p.451, "causes the port to be placed in the Disabled state").
- The fake stops counting a disabled port as being at address 0.
- Add a scenario and a mutant.

### C2-6: `ratifica.md` understates the changes to his rules

Lines 6, 9 and 17 are described accurately. But line 13 (`:60`) calls the rest "note datate", and `:83` says only three lines change his rules. ADR-0090's Amends table itself classes these rows as AMENDMENTS of ratified rules:
- row 1 (ADR-0079 D1.3);
- row 2 (ADR-0084 D1.1);
- row 4 (ADR-0074 D8.1-D8.2, "No C … on a secondary");
- row 4a (step 9, that is line 6);
- row 5 (ADR-0084 D3.5);
- rows 7 and 9 (ADR-0089 D3, D6.3).

Also:
- Line 14 and Release Document `:56` say 27 scenarios; there are now 32 (N1-N32).
- The header (`:8`) should say that the two *new* rows are the ones touching his rules, since line 6 already did.

**Fix:** correct those lines and the count at `:83`.

### C2-7: ClearTTBuffer after a control STALL

**Problem:** the ADR (`adr:647`, quoting p.116) and D9.7 say ClearTTBuffer is sent "after a halted control pipe", but spec 6.11's code-6 path (`spec:526-527`) sends none.

**Fix:** send it on code 6 as well, or state why not: [INF] §11.17.5 concerns a failed split, and a STALL completes the split. Sending it is harmless (p.452, "a functional no-operation").

## NOTES

| Note | Point | Change |
|---|---|---|
| N2-1 | `adr:489` | Footnote 106 says "more than 14 ports"; say that the 15-port case matches it only under the reading "ports ≥ 15 get 15". |
| N2-2 | `spec:199`, row 11 | Remove "as extended by ADR-0084"; row 11 also names ADR-0079 D2.3. |
| N2-3 | `adr:62-65` | The Amends header lists annotations as amendments (this predates the rework). |
| N2-4 | K45 | The CNTKCTL value is only in the `.S` file, so T-ENC-U cannot kill K45. Share it through `usb_cells.h` under `__ASSEMBLER__`, or drop T-ENC-U from K45. |
| N2-5 | `spec:338` | B9 must also include B7a's "cmd readback" FAIL. |
| N2-6 | `spec:399-402` | Abort race: resolve the waiter from its own completion event (§4.6.1.2). |
| N2-7 | D13.7 | Disclose the up-to-one-window exposure if the link recovers. |
| N2-8 | 6.12 | Add a marker before the status-line config access (ADR-0089 D8.1's form). |

## Could not verify

- Silicon: FEAT_ECV on the A72, and BCM2711 config writes to an absent device or across a link drop.
- R0567's merged text and final reader.
- Corrective release C's reader, which does not exist yet.
- xHCI p.181-183.
- The actual worker units' constants.
- No build or verify was run.
