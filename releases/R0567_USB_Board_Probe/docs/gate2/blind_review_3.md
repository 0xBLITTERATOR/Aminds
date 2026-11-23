# R0567: blind Gate 2 Architecture Review, attempt 3 (narrow delta)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Scope:** read-only, at `31ff5a35`, compared with `64b274ac`.
- **Sources read at their pins:**
  - xHCI 1.2c, p.360 and p.365;
  - rpi-6.12.y `xhci-pci.c`, blob `0757c969`;
  - Linux `pcie-brcmstb.c` (`9321280f`) and `reset-raspberrypi.c` (`fa23db55`);
  - U-Boot `1b03b0a7`;
  - the rpi-eeprom notes (`rn2711.md`) and `boot-eeprom.adoc`;
  - R0535's DDI 0487 extract.
- **Recorded by:** the coordinating session, from the reviewer's final message.

## Recommendation: BLOCKED

The only blocker is one new §6.4 wording defect, B-5. B-3 and B-4 are resolved in substance. Once B-5 and the conditions are applied, a mechanical check of those lines is enough: no design question remains.

## Attempt-2 findings

**B-3 is resolved,** with conditions C-16 and C-17.

- **The guard.** The MMIO half of the procedure now runs only when the link is up, caplen is valid, CNR = 0 has been observed, and USBCMD is neither all-ones nor shows HCRST.
- **CNR stuck:** no write, logged as `why=cnr`, as p.365 requires.
- **HCRST stuck:** no write, logged as `why=hcrst`, as p.360 requires.
- **All-ones reads:** reported as `unreadable`, never treated as halted.
- **Config-space half:** safe. p.365 names only Doorbell and Operational registers, and p.360 says PCI configuration "not affected".
- **Consistency:** the spec, the fake's rules, the end checks and ADR D8.4 agree.
- **Mutants:** K26 and K28 can both be killed.

**B-4 is resolved,** with conditions C-18 to C-20.

- **H9a is carried by its sources:**
  - `xhci-pci.c:257-265` reads config 0x50;
  - `:30` defines 0x0138C0;
  - `:471-472` compares against it;
  - `rn2711.md:632, :642` and `boot-eeprom.adoc:89` add `CURRENT: 000138c0`.
- **H9b** is honestly labelled INF/CONV, with no source, and a board check (L8 against L9/L10).
- **Overclaims:** removed from D6.2, the spec, `ratifica` and the state file. One remains in the sitting plan (C-19).

**The spot-checked findings are resolved:** C-7, C-8, C-11, C-12, C-13, C-14, C-15 and N-1 to N-8. Two exceptions:

- C-9 is applied, but its citation becomes B-5.
- C-10 is resolved, but its rework introduces C-21.

## New findings

### B-5 (BLOCKING, §6.4)

**Where:** spec `:387-390` and ADR `:521`.

**The defect:** both say that DDI 0487 M.d B2.8.2 *makes* an unaligned Device access an alignment fault. The extract says the fault always occurs if the location cannot support unaligned accesses, and is IMPLEMENTATION DEFINED otherwise. No source says which case applies to the outbound window.

**Fix:** reword to "may be an Alignment fault … which applies to the outbound window is not stated by any source read: a possible FATAL where a FAIL is designed". The design itself is unchanged.

## Conditions

### C-16: the CNR clause relies on a past observation

**Where:** spec `:243-244`, ADR `:433`.

**The defect:** S10 itself polls CNR after HCRST. If HCRST clears while CNR stays at 1, the guard passes on S8's old observation.

**Fix:**
- Require "USBSTS, read now, not all-ones and CNR = 0".
- Add the T-SEQ scenario "CNR re-asserted after HCRST and stuck".

### C-17: the guard's evaluation order is not stated

**Where:** spec `:242-244`.

**The defect:** without a stated order, the guard could read USBCMD at an invalid caplen, or with the link down.

**Fix:**
- State that the clauses are evaluated in order, the first failing clause names `why=`, and no later access is made.
- Add a T-SEQ scenario for "link lost after S8".

### C-18: an all-ones `w50` after the notify counts as evidence

**Where:** spec `:362`, ADR `:319-320`.

**The defect:** an all-ones `w50` satisfies the difference clause.

**Fix:**
- Require `w50` and `id`, after the notify, not to be 0xFFFFFFFF.
- Pin T-ENC `(0, 0xFFFFFFFF)` → 0.
- Add a T-SEQ scenario with an all-ones read after notify A.

### C-19: overclaim in the sitting plan

**Where:** `sitting_plan.md:40-42`.

**The defect:** it says that PASS means the firmware was loaded.

**Fix:** "la configurazione del VL805 ha dato il segno previsto (w50; un'ipotesi e una nostra regola)".

### C-20: the reader's H9b rule

**Where:** spec `:536`, `:633-634`; ADR D6.2 (3) `:340`.

**The defect:**
- REFUTED on "no change" is wrong: that outcome cannot be told apart from H8 failing.
- CONFIRMED does not require the controller to be alive.

**Fix:**
- CONFIRMED only if pre=0, `w50` differs, and L11 `alive=1`.
- pre=0 with no change is reported as "H8/H9b NOT SEPARABLE".
- Everything else is NOT-REACHED.
- Reword D6.2 (3) and the sitting plan's `:81`, `:111-112` to match.

### C-21: K9d's named killer

**Where:** spec `:806`, `:735-738`.

**The defect:** after the C-10 rework, M9 (b) no longer covers K9d. Only M9 (e) kills it.

**Fix:** name M9 (e) in all three places.

## Notes

| Note | Where | Change |
|---|---|---|
| N-9 | T-SEQ `:779` | Merge the duplicated "CNR stuck" and "HCRST stuck" scenarios. |
| N-10 | M9 (e) | Extend to `*.h`, except the declaration in `usb_probe_hw.h`. |
| N-11 | Reader | Add an H9a REFUTED or INFO rule. |
| N-12 | ADR `:324` | `:30` defines the threshold; `:471-472` compare against it. |
| N-13 | T-STRUCT (f) | Add `usb_probe.h`. |

## Not verified

- **The board itself:** H1-H17, XB reads with the link down, and whether CNR re-asserts after HCRST.
- **A72 unaligned Device faults:** the TRM was not read.
- **Linux `xhci.c`:** not in the sparse clone.
- **How `CURRENT: 000138c0` is obtained.**
- **Pins and checks not re-read:** the `rn2711.md` pin, `dcc3a57b` itself, and `check_cck_structure.sh :35`, `:220-221`.
