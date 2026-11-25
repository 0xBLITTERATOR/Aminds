# R0568: blind Gate 2 of ADR-0090 A2 draft 2, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5).
- **Input:** `r0568-gate0` at `ec62b789` (`git diff 079af466 ec62b789`; archive in `/home/francesco/aminds-build/r0568-a2-review2/tree/`).
- **What was read:**
  - the response, draft 2, the delta, both sheets, and the spec anchors at `079af466`;
  - the code sites `usb_hub.c:237`, `:305-326`, `:464-475`; `usb_enum.c:304-326`, `:466-560`; `usb_xhci.c:745`, `:876`; `usb_worker.c:121-133`; `usb_boot.c:1171-1196`;
  - USB 2.0 PDF 76, 275, 280, 366-367, 392, 421, 456 and 459;
  - xHCI pp. 372 and 376;
  - HID 1.11 PDF 63, 64, 84 and 85;
  - rpi `xhci-ring.c:674-684` (blobs `dee30221…` and `0757c969…`).
- **Nothing built or run.**
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-25.

**Recommendation: PASS WITH CONDITIONS.** No blocking finding remains, and every citation checked carries its claim. C-1 to C-5 are text fixes and must be applied before his sheet goes to him. C-1 is a defect introduced by draft 2's own fix. This is a recommendation for his approval, not a gate pass.

## CONDITIONS

**C-1. The slot-free re-enumeration loops on an abandoned device.**
- **What the text says:** draft 2 `:171-175` and delta A9 `:72-73` queue a J_ENUM at any slot's free when the port reads connected, its debounce is over, it is not queued and it has no child.
- **Why it loops:** an abandon reaches exactly that state.
  - `usbh_abandon` leads to `usbh_enum_finish`, then `usbh_job_to_remove(ws, GONE_ABANDON)` (`usb_enum.c:520-555`);
  - `h->conn` stays 1 (`:311`, `:316`);
  - `queued` is cleared (`:509`).
- **The effect:** every abandoned device is re-enumerated and abandoned again, without end. This breaks T6 and the ratified meaning of "abandoned".
- **Fix:**
  - apply the rule only when the removal is H9r's (reason detach, set by rule 1);
  - add a scenario and a mutant.
- **Checked, sound:** a child of a hub being removed (`usb_worker.c:129`).

**C-2. F5 has no named consumer, and its reader-only status is unstated.**
- **The gap:** T-READ2 (p) expects "cc 36 recurring", which F5 cannot produce.
- **Fix:**
  - name the case F5 feeds, for example (p3), with both FS witnesses at EP State 1 and n = 0;
  - state that F5 only produces T-READ2 inputs: never in a T-ENUM golden, and never as a mutant's killer.

**C-3. T-READ2 (q) contradicts H34's own signature.**
- **What (q) expects:** "H34 REFUTED" on S2's records.
- **Why that cannot follow:**
  - W1 is not reached;
  - the joystick's cc 36 was followed by a port change about 147 ms later (#34 → #35);
  - W2 needs epst records, which a revision-5 capture has none of.
- **Fix:** expect NOT SEPARABLE, or INFO "revision 5 capture". The CONTEXT's [INF] "evidence against" stays.

**C-4. H34 REFUTED needs the joystick to have been used, and the reader cannot see that.**
- **Why it matters:** HID 1.11 §7.2.4 (PDF 63) gives joysticks an infinite default idle rate. An unmoved, correctly enumerated joystick therefore legitimately reads EP State 1 with n = 0.
- **Fix:** either
  - take REFUTED only from the cc 36 branch, with EP State 1 / n = 0 read as NOT SEPARABLE; or
  - ask "joystick mosso dopo il riattacco si/no".

  In either case, grade "both at zero" as [INF] in draft 2 and in S2b `:75-77`.

**C-5. Question 2's option b leaves out the mouse.**
- **The gap:** the mouse (3/1/2), the only device that delivered at S2, gets the new request too.
- **Fix:**
  - add that to b's cost;
  - state in A25 / A2.6 (b) whether the mouse is included, or why it is excluded.

## NOTES

- **N-1.** The epst example at A2.4 `:270` puts deq before enq; A13's grammar puts deq last. Align the example.
- **N-2.** A2-vii's cost is overstated. A replug by hand reads as a disconnect (H10). Only a replug inside one 256 ms status period reaches the dropped list.
- **N-3.** H32's two REFUTED branches can both apply. A folded change after 10 s satisfies both; give one of them a window, or a precedence.
- **N-4.** H33 CONFIRMED shows that rule 1 worked, not that the device left. Say that S2b reads the rule's effect. "Left and came back" rests on §11.24.2.7.1.2 and PORT_ENABLE 0.
- **N-5.** Quote F.3's opening sentence, "In order to be a USB Boot Keyboard, a keyboard should meet the following requirements", beside the "shall".
- **N-6.** In delta A3 `:26-27`, the late-drop bit belongs to the slot, not to the port.
- **N-7.** Question 3 should give the fact behind its consequences: under F.3, if0 should report whatever the keyboard is doing.
- **N-8.** The C-7 worst case leaves out the global and hub records. The total is about 187, still below 256.

## Checks that passed

- **B-1:** every USB 2.0 page is now a PDF page and was verified at that page, including §11.24.2.7.1.2 and §9.4 at 280. §11.12.4 is on 367. xHCI p.372 (PED) and p.376 (CSC) also check out.
- **B-2:** deq is information only everywhere, and neither sheet names a pointer.
- **B-3:** HID 1.11 is checked at PDF 63, 64, 84 and 85. The regrading of S2 is sound; candidate (c) is not excluded.
- **B-4:** all 36 anchors at `079af466` are correct. The rename of H9a to H9r is justified (`:816`, `:823`).
- **C-1 (attempt 1):** the enable condition is sound, the sites exist, idempotence is extended, and N43, N44, N47 and N48 are paired with K91, K92, K95 and K96.
- **C-2, C-3 and C-6:** A2-vii with N45 and K93; the hid cc with K97; H35's "capture short".
- **C-7:** 73 to 96 bytes per epst record, so 5 to 7 per status line.
- **N-11:** verbatim at `xhci-ring.c:678-680`, and the blob hashes match.
- **Attempt 1's notes:** all applied.
- **The sheets:** the joystick's drop is graded "dedotta, non osservata"; Q2 and Q3 are balanced; no option carries "(Recommended)"; the wording is unified; the S2b sheet has one boot, three questions after it, and the rollback.

## Not verified

- No build, tests or mutants.
- Whether the fake re-reports a port while a C_ bit is set (left to Gate 3).
- The PDFs were not rendered.
- `read_s2.py`.
