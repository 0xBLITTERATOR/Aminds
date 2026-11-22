R0565 - GATE 2, ATTEMPT 2: THE RESPONSE (CONDITIONS C-1..C-7, NOTES N-1..N-4)
2026-11-22. Opus 5.5. The review is docs/gate2/blind_review_2.md (targeted, blind, Opus; at 8d237aba): PASS WITH
CONDITIONS C-1..C-7, "no further blind attempt is needed". Every condition and note is applied below.

NO RULE A-G CHANGES. C-1 annotates and names grounds; C-2..C-7 correct tests, mutants and one ADR test line;
N-1..N-4 are labels and statements. Nothing goes back to Francesco under docs/gate0/risposte.md's bounds.
Status lines read "text at commit 242f8c21" for the coordinator to stamp.

Paths are relative to releases/R0565_Games_Corrections/; line numbers are those of the files as committed with
this response.

C-1. A1's surviving grounds named; A3.5's list completed; one DA SAPERE line. RESOLVED.
     - docs/gate1/adr_0026_a3.md:77. "On A1's other grounds" is replaced by the grounds point 5 names:
       - A1.1 and A1.3.7, the unsheared Workbench and the 40 words a line consumes (+78 against +80);
       - A1.3.1, the pair is never printed;
       - A1.3.4, node02CD's 80-byte arithmetic;
       - A1.3.6, the emulators (hypothesis grade);
       - §7.2's rejection of a special case.
       It also states what falls: the self-correction leg of A1.8's ratified trade. The position that remains
       is coherent, but it is a different justification from the one ratified.
     - docs/gate1/adr_0026_a3.md:90. New annotations, each with its argument:
       - A1.3.5 :689, NF-1's first argument now answered by the surviving grounds;
       - A1.6 alternative C :884, which A3 adopts at $D8 and which stays rejected elsewhere on the shear at
         $3C/$D0;
       - the two "falsified" sentences, :809 and :915, explicitly;
       - A1.8's trade :966-969, "the self-correction leg is gone; the rule is unchanged".
     - docs/gate1/ratifica.md:34: a DA SAPERE line in Italian. It is information, not a question: the A1 trade
       he ratified loses its self-correction leg at $D8, the other grounds remain, and the rule does not change.
C-2. The rewritten T-F6 could not kill F-M1. RESOLVED as the reviewer specified.
     - specs/spec.md:394, T-F6. SR $A300, with level 3 pending and masked (INTENA $C020, INTREQ $8020); at X,
       MOVE #$A000,SR ($46FC $A000), an SR write, so CC-41 hides nothing. Expected:
       - step 1's poll does not take it (3 is not above mask 3);
       - step 2 is the trace entry (frame SR $A000, PC $1004);
       - step 3 is the interrupt (frame SR $2000, PC $00002000, above the trace frame);
       - the RTE at $5000 returns into the trace handler.
       F-M1 takes the interrupt at step 2.
     - specs/spec.md:395, T-F6b. The register-write form is kept as a guard for D5's composition with CC-41,
       explicitly not F-M1's killer.
     - specs/spec.md:407 (F-M1), and the T-F11 row, which now follows T-F6b.
     - docs/gate1/adr_0087.md:110, the acceptance list: the same two cases.
C-3. T-F3's stacked SR $A000 could not occur. RESOLVED.
     - specs/spec.md:391: stacked SR $2000 (UM 6.3.8 copies the SR after the instruction; am_cpu_raise_exception
       pushes the current SR, am_cpu.c:1896/1905), PC $1004. F-M4 is still killed.
C-4. E-M3 was unkillable. RESOLVED.
     - specs/spec.md:334: E-M3 is retargeted to the immediates row, `(ss == 10 ? 4 : 2)` -> `2`. Gate 1's E-M3
       is withdrawn as equivalent, with the reason: static bit operations on memory are byte-only and on Dn
       register-only, so that row is never reached at a data fault, nor the MOVEP or dynamic-bit-op rows.
     - specs/spec.md:305: new T-E16, ADDI.L #1,(A0) ($0690 $0000 $0001), A0 = $1001, gives $001006; the mutant
       gives $001004.
     - specs/spec.md:309: T-E-LEN's exclusions now name the byte-only forms and MOVEP explicitly.
     - Note: docs/gate2/response_1.md:137 said E-M3 was "killed only by T-E-LEN". That record is left as
       written; this item supersedes it.
C-5. T-E-PREMISE inverted the R/W sense. RESOLVED.
     - specs/spec.md:320 and docs/gate1/adr_0011_a1.md:99:
       - `is_write = ((SSW & $0010) == 0)` (R/W = 1 is a read, am_cpu.c:1949);
       - MOVE is tested with an odd source and an odd destination;
       - LEA, JMP and the <ea> of PEA and JSR (computed only) get no odd-<ea> case, while PEA's and JSR's push
         keeps the odd-USP case; MOVEP (byte accesses) is excluded;
       - the oracle for "SSW and access address as today" is stated: the same case run on the base tree,
         compared field by field, all but the PC.
C-6. The new B-M4's killer was undefined. RESOLVED.
     - specs/spec.md:128: new T-B12. SP is raised at 16, ICR is left unread, CRA = $17 is written, then ICR is
       read, and SP must be set.
     - specs/spec.md:134 (B-M4 now killed by T-B12, not T-B5) and :136 (each mutant mapped to its killer: B-M1
       T-B1, B-M2 T-B2, B-M3 T-B5, B-M4 T-B12).
C-7. ADR-0087 and the spec disagreed on T-F2. RESOLVED.
     - docs/gate1/adr_0087.md:106: "MOVE #$A000,SR" (was $8000, which would also clear S), matching
       specs/spec.md's T-F2.

N-1. T-E15 is a changed case. APPLIED.
     - specs/spec.md:285 and :304: the base stacks $001000 and A1 $001004, so it fails on base. The table header
       now names T-E14 alone as unchanged.
N-2. Labels. APPLIED.
     - specs/spec.md:399, T-F10: a regression guard that passes on base.
     - specs/spec.md:403-404, T-F14 and T-F15: fail on base.
N-3. APPLIED.
     - specs/spec.md:127, T-B11: machine-level. ESYNC places every CPU access to a CIA at an E anchor
       (src/machine/am_bus.c:755-785, read by the rework), so N5's ordering is the general case.
     - specs/spec.md:109: stated in rule 4.
     - specs/spec.md:402, T-F13: the failure is induced by clearing and restoring `memory.initialized`
       (am_memory_prefetch_read16 returns AM_ERROR_NOT_INITIALIZED, src/machine/am_memory.c:1303-1311).
N-4. APPLIED.
     - docs/gate1/adr_0040_a1_0025_a1.md:41: node004D fixes the 312/313 alternation, not which field comes first
       relative to the LACE write. The phase stays C-IL2's convention and follows the written flop under G2.

Also updated:
- the Release Document's status (Gate 2 passed with conditions, applied; Gate 3 next);
- every status line, set to 242f8c21. ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040/0025 A1 and the spec name
  attempt 2; the others are marked unchanged and restamped.
No src/ or reference/ change, nothing on the board, nothing run.
