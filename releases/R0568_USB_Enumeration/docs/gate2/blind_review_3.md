# R0568: blind Gate 2 Architecture Review, attempt 3 (narrow)

## Review setup

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Input:** `c901e657`. The rework under review is `94f175b5`, diffed against `43de6ca5`. Read-only.
- **Sources re-read:**
  - USB 2.0 p.274 (§9.2.6.1-§9.2.6.4), p.447 and p.451-452.
  - xHCI 1.2c p.93-94 and p.372.
  - R0567's reader, `specs/usb_probe.md:640-669`.
- **Probes:** GCC 15.2 with the units' real flags: `-O3 -mcpu=cortex-a72 -ffreestanding -fno-builtin -mgeneral-regs-only -mno-outline-atomics -fno-lto -fno-jump-tables -fno-tree-switch-conversion`. The image builds at -O3 (`src/hal/rpi4/CMakeLists.txt:76`).
- **Recorded by:** the coordinating session, from the reviewer's final message.

## Recommendation: BLOCKED on B3-1, with conditions C3-1 to C3-6

The remaining findings are not wording only: B3-1, C3-2 and C3-5 change rules. Each fix is fully specified.

- If the fixes are applied as written, a mechanical check of exactly those lines is enough.
- If a different fix is chosen for B3-1, a fourth narrow blind check of spec §8 V, ADR D15.5 and T-READ2 (e) is warranted.

## Attempt-2 findings

| Finding | Disposition |
|---|---|
| B2-1 | Resolved as asked. The replacement sentence ("caught by (c)'s VOID", `adr:828-829`) is false for its main case: see B3-1. |
| B2-2 | Resolved for the figures. The p.447 and §9.2.6.4 quotes are verbatim, and the 50·n and 500·n values are correct. Dropping the 5 s bound is only partly justified: see C3-1. |
| C2-1 | Resolved. K48 and K49 can be killed. Wording issue: N3-2. |
| C2-2 | Not resolved: B3-1 and C3-4 remain. R0567's reader prints "REFUTED (with the value read)", so voiding by part is workable. |
| C2-3 | Resolved, and fail-safe. At -O3, `CSWTCH.1` is reproduced without `-fno-tree-switch-conversion` and absent with it. A 16-byte local array produces no `.rodata`. `= {0}` calls memset from 64 bytes up. Two more `.rodata` sources exist (N3-1), and U4's objdump check and U10 catch both. |
| C2-4 | Resolved for the instruction forms. The assembled sequence disassembles to the `and` forms, then `mov x1, #0xb4 // #180`, then `orr`, and MU5c can be planted. The narrowing opened a gap (C3-2), and K45 does not die (C3-3). |
| C2-5 | Resolved in principle. The p.372 PED and p.451 PORT_ENABLE quotes are verbatim, and (23h, 1, 1, port, 0) is correct. One outcome is missing: C3-5. |
| C2-6 | Resolved. Rows 1, 2, 4, 4a, 5, 7, 9 and 11 match the table, and the count of 32 is correct. Note: N3-3. |
| C2-7 | Resolved. The p.452 quote is verbatim. Note: N3-4. |
| N2-1 to N2-8 | Resolved. Exceptions: N2-4 (see C3-3) and N2-8, where the ADR and the spec disagree (C3-6). |

## BLOCKING

### B3-1: the stacked-case VOID cannot fire when a P2 fact makes the controller DEAD

**Where:**
- `adr:828-829` and `:832-838`;
- `ratifica.md:90-93`;
- the VOID paragraph of the sitting plan;
- `spec:643` (C2) and `:675-678`;
- T-READ2 (e) at `spec:887`.

**Why it fails:** take the ADR's own example, MaxSlots = 4.

1. Boot 2 goes DEAD with `why=slots`, and the worker step then returns 1 for ever (`spec:564`, `:401`), so `polls` stops.
2. C2 ("polls grows in every window") fails. It rests on "none", so it cannot be VOID.
3. T1 to T6 fail because nothing is enumerated. Their parts (H12.USB2, H14, H15) still stand, so they cannot be VOID either.
4. The verdict is therefore FAIL for a P2 fact. The protection that D15.5 (a) and his sheet promise does not exist for any DEAD-class refutation: slots, spb, pagesize, psic or usb2.
5. T-READ2 (e) passes only because its capture is synthetic, with C1 alone failing.

**Fix:** close the table over consequences.

- C2 counts only while `st=run`, or uses C1's parts.
- T1 uses C1's parts plus its own.
- T2 to T6 use T1's parts plus their own.
- State the closure as a rule: a row that needs the controller running uses C1's parts, and a row that needs the hub uses T1's.
- Rebuild T-READ2 (e) from T-ENUM N23's MaxSlots-4 transcript.
- Add mutant K53, "table not closed".

## CONDITIONS

**C3-1. Dropping the 5 s bound** (`adr:713-716`, `spec:440`, `ratifica.md:102-104`).

- **Problem:** §9.2.6.1, also on p.274, reads: "USB sets an upper limit of 5 seconds as the upper limit for any command to be processed. This limit is not applicable in all instances. The limitations are described in the following sections." Reading §9.2.6.4 as overriding it for IN data is a defensible reading, but not marked as one. The worst case is also undisclosed: 2,048 bytes at MPS 8 gives n = 256, so about 128 s, doubled by the retry, with D8.1's queue served in order.
- **Fix:**
  - Quote §9.2.6.1 and mark the reading [INF].
  - Disclose the worst case, or add a [CONV] cap.
  - State when the clock starts (the doorbell) and that host scheduling falls inside the bound.
  - Add one clause to sheet line 18.

**C3-2. The U2/U5 narrowing leaves part of the assembly unread by any rule** (`adr:281-282`, `spec:280-283`, `:293-296`; `spec:297` against `adr:301`).

- **Problem:** three things escape every rule:
  - deleting the `isb`;
  - inserting something before the `mrs` or after the `msr`, such as a `bl uart0_putc` or a branch out;
  - a `wfe` in that block. The spec's U6 lacks the ADR's assembly-wfe clause.
- **Fix:**
  - U5 reads the whole block as exactly seven instructions: mrs, and, and, mov, orr, msr, isb. It is empty under the D5.5 fallback.
  - U2's file-wide counts (one `bl`, branch targets are labels) apply to the whole file.
  - The spec's U6 gains the ADR's assembly-wfe clause.
  - Add MU5d, "isb removed", which fails U5 only.

**C3-3. K45 cannot be killed by U5** (`spec:1000`).

- **Problem:** setting `USB_CNTKCTL_CLR_EVNTIS` to 0 makes the `.S` fail to assemble ("immediate out of range … `bic x0,x0,#0`"), so U5 has nothing to check.
- **Fix:**
  - Mutate to 0x10000 instead. It assembles as `and x0, x0, #0xfffffffffffeffff`, so both T-ENC-U and U5 kill it.
  - State that U5 compares against fixed literals, not against the header.

**C3-4. NOT SEPARABLE contradiction; H9a's second use** (`adr:891` against `:810-812`; `adr:472`, `:880` (H27) against `spec:675-678`).

- **Problem:**
  - Row 891 still says "P3 waits for it", but D15.4 now says NOT SEPARABLE does not block.
  - H9a also selects the TT quirk. With H9a reading INFO, an FS T-row that fails because of the quirk counts as P3's FAIL, although the cause is a P2 fact.
- **Fix:**
  - Align row 891 with D15.4.
  - Give T2, T3 and T5 an "H9a.w50-is-version" part, or state [INF] why it is not a dependency.

**C3-5. No outcome when the port disable itself fails** (`adr:490-496`, `spec:485-489`).

- **Problem:** if ClearPortFeature(PORT_ENABLE) fails after its retry, or a hub is abandoned while a child holds the token, nothing is specified. Releasing the token risks two devices at address 0; keeping it deadlocks the queue.
- **Fix:**
  - For a hub port: if the disable fails, abandon the hub and its subtree and disable the hub's upstream port, recursively up to a root port's PED write, then release the token.
  - For a root port: read PED back, and go DEAD if it stays 1.
  - Add an N13 variant and a mutant.

**C3-6. The N2-8 marker: the ADR and the spec disagree** (`adr:760` against `spec:573`).

- **Problem:** the spec places the marker and the synchronous flush at every pending status line, before the link read. That brings back the per-line print C2-1 removed, and adds a flush every 5 s while the link is down.
- **Fix:** follow the ADR. Place the marker after the link reads up, immediately before the Command write.

## NOTES

| Note | Where | Detail |
|---|---|---|
| N3-1 | `adr:190-198`, `spec:291` | At -O3 a never-written `static uint8_t tab[8] = {…}` (non-const) is promoted to `.rodata`, and so is a `*p = (struct ctx){1..8}` blob; `(struct s){0}` of 64 bytes calls memset. All are caught. Name them, or call the source clause a guard rather than the proof, and record the units' -O3 -mcpu=cortex-a72 build. |
| N3-2 | `adr:744-745`, `:921` | "At least once a second" is untrue during START: W0 to W14 run in one step of up to 4.2 s. Reword. |
| N3-3 | `ratifica.md:74`; row 4b | Row 4a also amends ADR-0074 D8.3's wake-source list. Row 4b: ADR-0081 D2.2's "only wfe outside…" becomes untrue in USB images. Classify it as an amendment, or name it. |
| N3-4 | `spec:939` | N29's STALL variant is not reachable as written. Use the GET_DESCRIPTOR(report) STALL to the LS keyboard instead (N11's case). |
| N3-5 | `R0568_USB_Enumeration.md:60`, `spec:691`, `:628`, `:931` | "K1-K37" is stale; the reader's mutants list omits K42, K51 and K53; the VOID header names parts; there is a ".;" typo. |
| N3-6 | `spec:293-296` | U5's matcher must tolerate objdump's trailing `// #180` comment. |

## Could not verify

- R0567's final reader rows and its value formats.
- Corrective release C.
- Silicon behaviour: PED writes on the VL805, config access across a link drop, and the 50 ms no-data bound on real devices.
- The real units' constants.
- No build or verify was run.
