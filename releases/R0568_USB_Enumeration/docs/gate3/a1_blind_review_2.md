# R0568: blind Gate 2 of ADR-0090 A1 draft 2 and ADR-0088 A2 draft 1, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5); `~/.claude/settings.json` effortLevel "high".
- **Input:** `r0568-gate0` at `1d9e82b7`. The change read is `b451879d..1d9e82b7`.
- **What was read:**
  - `a1_response_1.md`, `adr_0088_a2_draft.txt`, `adr_0090_a1_draft.txt` (draft 2), `usb_host_rev5_delta.txt` (draft 2);
  - `ratifica_a1.txt` and `sitting_plan_a1.txt` (draft 2);
  - the tail of `risposte_a1_impact.md`;
  - the diffs of the Release Document and the state file;
  - ADR-0090 at `:1037`.
- **Nothing written, built or run.**
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: BLOCKED** on one purely textual item. A mechanical check of the fix is recommended, not a third blind attempt. The design changes are sound. This is a recommendation for Francesco's approval.

## BLOCKING

**B-3. A1 says every question and option is recorded verbatim, and four are not (§6.4).**
- **The claim:** `adr_0090_a1_draft.txt:16-17` says the questions and their options are recorded verbatim, and his sheet (`ratifica_a1.txt:16-17`) says "con le domande e le opzioni parola per parola".
- **What is verbatim:** only X-1/X-2, F-1, X-3 and B-2's question text.
- **What is not:** B-2's options, and C-4, N-9 and C-1's questions and options, are English renderings.
- **Why it matters:** the N-9 deviation rests on option words that were not on disk.
- **Fix:** record the Italian as put, or correct the two sentences.
- **Done by the coordinating session at `80c8f687`:** the four questions and their options are recorded verbatim in Italian, with the N-9 question's defects noted. The coordinating session holds them in its own record of the questions.

## CONDITIONS

- **C-1. Grade the p.597 removal the same way everywhere.**
  - The fact that the text existed is [PRIMARY].
  - The fact that it is marked removed is [INF], because it is read from the PDF's geometry.
  - Places that need the fix: A1 Context 4 (`:87-91`), A1.3.5 (`:182-183`), 88A2 (`:34-38`), the sitting plan's H31 paragraph, and `ratifica_a1.txt:24-25`.
- **C-2. 88A2 says S2's terms are "unchanged" but alters one** (`adr_0088_a2_draft.txt:52-55`).
  - It adds "beyond the sitting that reads it" to S2's term "every fact is confirmed on the board before anything is built on it".
  - **Fix:** quote S2's term verbatim and state the reading as its established application, citing the precedent: R0567's probe image was built on [HYP] PCIe facts it read, and ADR-0090's H27 TT quirk was in the S2 image at [HYP]. Otherwise, make the reading part of A2's ruling, explicitly for him.
- **C-3. N33 (a) and (f) have no literals, so S-1's defect can recur** (`delta:219-226`).
  - K57 is killed only by (a). If (a)'s dwords carried PSIV 1 or 2, or a rate of 1.5 or 12 Mb/s, guard (ii) or (iii) would fire first and K57 would survive.
  - **Fix:** fix literals with PSIVs outside {1, 2} and rates outside {1.5, 12} Mb/s, for example:
    - (a): `0x00050034`, `0x000A0035`;
    - (f): `0x01E00023`, `0x01E00024`.
- **C-4. His sheet does not disclose the N-9 deviation.**
  - The witness appears in the core-3 `[USBH] psi` record line, printed by core 0's drain, not on "the boot line".
  - **Fix:** add one line to `ratifica_a1.txt` point 2.
- **C-5. Spec 14.0's preconditions (A33, `delta:251-254`) omit ADR-0088 A2.**
  - AT-1b (`:239-240`) and A1 both require it.
  - **Fix:** add it to A33.

## NOTES

- **N-1. Stale references after A19 was withdrawn:**
  - B3 (`delta:289`) should say "the psi and addr records";
  - B6 (a) (`:322`) should say "A14-A18b";
  - N35 (`:233`) should say "the NOT SEPARABLE signature";
  - A1's Consequences (`:390`) should say "N33 (a)-(j)".
- **N-2.** The sitting plan's outcome row ("tutti i dispositivi lenti lasciati al passo E6") should match the reader's rule: none addressed, and at least one abandoned at E6.
- **N-3.** The example "H30 smentita da un campo che non serve" is wrong: an unjudged field cannot refute H30. H30 can be refuted beside a PASS when the HS PSIV is not 3, or when psic is not 1.
- **N-4.** `ratifica_a1.txt:39` grades "1.2c non definisce questi valori quando PSIC non e' zero" as [PRIMARIA]. It is a reading over the parts that were read: grade it [DEDOTTO], or say "nelle parti lette".
- **N-5.** Record the accepted cost of C-4's guard in A1.3.3: a controller whose PSIs state exactly Table 7-13's values (FS PSIV 1 at 12 Mb/s, LS PSIV 2 at 1.5 Mb/s) is DEAD under guards (ii) and (iii). This board is not such a controller.
- **N-6.** T-BOOT has two ways to make form A unrecognised: R0568's mailbox-fake field and R0567's `S.unrecognised_a`. Name which one each scenario uses.
- **N-7.** Figure 7-1's last-row label "(PSIC*4)+10H" agrees with p.481's 14h reading; only its first row agrees with 10h. So "[PRIMARY, two statements]" for 10h overstates. The choice of 10h rests on contested text plus his N-9 a, and the witness covers the other reading.

## Checks that passed

- **B-1** is on disk (`1e110ee9`), with both defects of X-3's question recorded.
- **B-2**, the 88A2 addendum:
  - it adds exactly one subject, at S2's pins, hypothesis grade, counted as one witness;
  - its alternatives are given, in ADR-0088 A1's form;
  - Circle's comment is dropped from H30, "Not amended" is gone, and Amends row 12a is added.
- **C-1:** "H20/H31 NOT SEPARABLE" appears on both rows, and R-USB-LSFS-SPEED's trigger is updated.
- **C-2:** the addr record is written at E7, after the Slot State check. This is stronger than the fix proposed in attempt 1; N2's Competition Pro reads CONFIRMED, and K70 is killed by T-READ2 (j).
- **C-3:** H30 and H31 are expectations, not verdict terms.
- **C-4:** guard (ii) is in place. The literals (h) `0x01E00021` and (i) `0x00050032` decode as stated, and K68 is killed by both.
- **C-5:** the flip scan keeps "passes".
- **C-6:**
  - the scenario where both forms are unrecognised is present, and K69 is killed;
  - the binding is sound, with R0567's `fake_xhc.c` included unedited;
  - the "not a mutant" claim is narrowed correctly.
- **C-7:** the bar0 line is printed once the pre-sizing write is made, with `-` for every value not reached. It is absent on a "link lost" before that write. G1 and T-BOOT follow this.
- **N-1 to N-12** are applied as disposed.
- **S-1** is correct: `0x05DC0015` and `0x000C0026` are decided only by guard (iii), so K60 can be killed.
- **His sheet:** the register changes and the AT changes are listed, and the single question is neutral.

## Not verified

- The Italian texts (B-3; since recorded).
- The state file's P3 cell beyond its diff.
- Any code, since none exists.
- The board.
