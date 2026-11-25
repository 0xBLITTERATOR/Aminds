R0568 - GATE 3 RECORD ON ADR-0090 AMENDMENT A2 (2026-11-25; Gate 3 DONE at the host layer; the S2b image built, NOT delivered, NOT sat)
====================================================================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (his Q10 a: Opus at Gates 2-3 of P1-P3).
Branch r0568-gate0, worktree /home/francesco/aminds-build/r0568-gate0-wt. Form: docs/gate3_record.md's (Gate 3 of revision 5), its verify
recipe and its identity method. New evidence is in docs/gate3_a2/ (.txt; the coordinator converts).

STATUS IN ONE LINE: ADR-0090 Amendment A2 placed (with his Q2 a and Q3 c) and spec revision 6 applied; Gate 3 on A2 done: tests first (the
fake's F1-F5, N36-N49 and N38u, T-ENC-U's records, the reader's grammar, --kbd, H32-H35), each shown failing on revision 5's code but two
declared guards; the code (rule 1 with its PORT_ENABLE condition, the slot-free J_ENUM after rule 1's removal only, idempotence, rule 2
behind a TT, the late drop, four HID interfaces in 197 pages, ifx and epst); T-ENUM 90 of 90; 106 mutants: 103 killed, 3 equivalent
argued (K4, K10, K96), 0 survived; the identity PASS (F = kernel8-r0569-shipped.img byte for byte; 10.8 (b) SAME); the full verify
VERIFY_EXIT=0 at the first attempt (35,107 PASS, 0 FAIL, on a clean clone of ef6613bc, alone under the timing lock); the S2b image built twice, cmp-identical, sha256 980692262de115446b43b8c519691e05a483642b7bcf0ffa19518dccc97dde3b, in /home/francesco/aminds-build/r0568-images/kernel8-r0568-s2b-usbhost/; its strict structure comparison SAME STRUCTURE at SC1 and SC2 (so S2b's rule-L row is INFORMATION, read_s2.py without --cck); the run sheet written. Nothing
touched the board; nothing was written to /home/francesco/aminds-target-images/.


1. COMMITS (all pushed to origin/r0568-gate0)
---------------------------------------------
a541b80f  Gate 1 placement of ADR-0090 Amendment A2 (texts only): A2 appended to docs/adr/0090-native-usb-host-stack.md as RATIFIED
          2026-11-25 with his words, its dated notes at D6.1, D8.2, D9.4, D11.2, D11.4, D12.3, D14.1, D15, the hypothesis register, the
          conventions table, the Register and A1.6 (docs/gate3_a2/place_a2_script.py.txt, every anchor checked); spec revision 6
          (docs/gate3_a2/apply_rev6_script.py.txt: the delta's A1-A24 and B5-B9 as dated notes where each stands, the text above not
          removed; A25 NOT applied, his Q2 "a: no, niente richiesta in P3 (Recommended)": no E15a, no N50, no K101); the Release
          Document (status; AT-1c) and the state file's P3 row.
7ea0719d  Tests first: the fake's models, N36-N49 with their own assertions and goldens, T-ENC-U's revision-6 cases, read_s2.py revision
          6, mutate_usbh.sh K77-K100, F5's input pinned, the failing-on-base record. T-ENUM and T-ENC-U FAIL at this commit, by design.
ef6613bc  THE CODE COMMIT: the seven units (usb_host.h, usb_cells.h, usb_worker.c, usb_xhci.c, usb_enum.c, usb_hub.c, usb_boot.c), the
          worker-scan fixture re-cut from U, the identity row usbh_dma 806,912. The identity, the mutants, the verify and the S2b image
          are read on it.
f7ae93dc  mutate_usbh.sh only: K87 and K95 re-cut (a vacuous compile-failure kill at their first run), K96 argued equivalent.
(next)     The records: this file, docs/gate3_a2/*.txt, docs/gate4/run_sheet_s2b.txt, docs/gate4/sitting_plan_s2b.txt finalised,
          tests/target/build_s2b_r0568.sh.


2. GATE 1 PLACEMENT (step 1 of the brief)
-----------------------------------------
- ADR-0090: the section "AMENDMENT A2" at the end of the file, from docs/adr_0090_a2_draft.txt (draft 3 at e8ff0e39; 3ea36988 renamed two
  references only), its Status paragraph rewritten to RATIFIED 2026-11-25 with his three answers verbatim (Domanda 1 "a: ratifico
  (Recommended)", Domanda 2 "a: no, niente richiesta in P3 (Recommended)", Domanda 3 "c: T3 sempre sui tre (Recommended)"), the
  PROPOSED status kept below it as "Before it:"; the ADR's own Status gains A2's paragraph. Thirteen dated notes, in A1's form
  ("> [Amendment A2 (R0568), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.] ... The text above is
  not removed."), at the rows of A2's "RATIFIED TEXT THAT CHANGES" and "AMENDS / ANNOTATES": status, D6.1, D8.2 (with E1), D9.4, D11.2,
  D11.4 (rule 2, and F.3 beside the idle rates), D12.3, D14.1, D15, the hypothesis register, the conventions table (with the "two HID
  interfaces" row), the Register, A1.6 (H30, H31 CONFIRMED at S2). The "AT" row has no text in the ADR to annotate (the AT list is the
  spec's 13 and the Release Document's): carried by A2 itself, spec 13 (A20's note) and the Release Document's AT-1c.
- usb_host.md revision 6: 24 anchored insertions; the new 6.13 THE EPST SNAPSHOTS, 11.1b (B9), 11.2b (A15, B5, B7); the revision log entry.
  RECORDED, his Q2 a: the delta's A25 (E15a, SET_PROTOCOL to the boot-subclass interfaces), N50 and K101 are not applied; a dated note
  under E15 says so. Q3 c: the text as written (T3 on the three devices; --kbd changes only how H35 reads a zero count).


3. RE-READS AT GATE 3 ON A2
---------------------------
- fake_hub_u.c, for B9's last sentence ("whether it already does"): fu_hub_bitmap already set a port's bit whenever ANY of its C_ bits
  (c_conn, c_en, c_rst, c_oc) was set (USB 2.0 §11.12.4, PDF p.367); nothing changed for it, N47 relies on it.
- The cited lines of A2 (usb_enum.c:284-326, :466-555; usb_hub.c:129-137, :237, :305-326, :464-475; usb_xhci.c:745, :876; usb_boot.c's
  drain) re-read at the code base 386c38fa before editing: every one as A2 cites it.
- xHCI Table 6-8 (EP State in dword 0 bits 2:0) and Table 6-10 (TR Dequeue "undefined when the endpoint is not in the Halted or Stopped
  states") as A2.4 quotes them: the epst record follows them; deq is printed and never read by the reader.


4. WHAT IS BUILT (the code commit ef6613bc; AMINDS_USB_HOST only - with the option off no unit below is compiled)
------------------------------------------------------------------------------------------------------------
- usb_host.h: USBH_SLOT_PAGES 8 (Output, Input, EP0, rings A-D, the buffer page), 197 pages, 806,912 bytes, scratchpad from page 69;
  USBH_BUF_RING(k) = 2048 + 512k, USBH_BUF_AREA 512; USBH_PIPES 4; per pipe n (completions since its configuration) and its last cc; per
  slot rule1 (its removal queued by rule 1), rdstall ("rd=stall seen"), the ifx entries (USBH_IFX 8); the job's rdcc; epst_k.
- usb_enum.c: usbh_port_change(pref, connected, ENABLED, st, ch): with a live child, enabled -> note cconn, the child kept, no debounce;
  not enabled -> RULE 1, the detach (an enumeration in progress on the port aborted, else its J_REMOVE, flagged rule1) then the attach
  (E1's debounce); usbh_rm_pending (IDEMPOTENCE: queued or running); usbh_ws_free: ONLY for a rule-1 removal (reason detach), the late
  drop (rdstall and zero reports) and the slot-free J_ENUM (conn 1, debounce over, not queued, no child); E15: a STALL from a device not
  behind a TT -> rd=stall cc=6 at once; behind a TT (tt_id != 0) -> RULE 2's wait (usbh_e15_wait_end at the bound: rd=stall cc=6, the
  device kept; a timeout or transaction error: revision 5's abandon); rd=dropped cc=<the request's code>; the walk arms four HID
  interfaces, refuses an endpoint above 512 bytes (note mpsmax), notes ifmax, keeps every alternate-0 interface not armed for its ifx
  record at E16 (non-hub devices only, after the if records); usbh_epst_snapshot (6.13).
- usb_hub.c: H9r on the change path (PORT_ENABLE passed) and at HB_W_CLR (a C_PORT_CONNECTION reading connected: rule 1, or cconn and the
  wait goes on); EN_E15W's bound through usbh_e15_wait_end.
- usb_xhci.c: the root ports' PSC path and W12 pass PED (rule 1 at root ports).
- usb_worker.c: the snapshot at core 3's 60 s, 120 s, ... 600 s (the first poll after each).
- usb_cells.h: USBH_REC_IFX, USBH_REC_EPST; USBH_NOTE_IFMAX, MPSMAX, CCONN (appended: earlier values unchanged). usb_boot.c: their lines,
  hid's cc, rings C and D (7.2 as revision 6 gives them).
- U on ef6613bc (build_identity_r0568.sh): usbh_dma 0xb50000, 806,912 B; usbh_state 0xb45500, 9,472 B (was 7,680; a multiple of 128);
  .bss 11,162,968 B (A2.3's [INF] estimate was 11,165,176; below the bound 11,963,248); check_usb_worker.sh U1-U12 PASS (75 functions in
  the range, the deepest frame chain 720 bytes, was 608).


5. THE HOST TESTS (spec 11 as revision 6 gives them; AT-5, AT-6, AT-8)
----------------------------------------------------------------------
Tests first: docs/gate3_a2/tests_fail_on_base.txt (the working tree's tests against a541b80f's src, = 386c38fa's): every new T-ENUM
scenario fails by its own assertions and its golden, but the guards N39 and N49 (declared: N39 pins F3 and the purge of a queued pipe
reset, which revision 5 already did; N49 exists for K100); T-ENC-U does not build; revision 5's reader reads revision 6's records as
"malformed" and accepts a capture without --kbd.
- The fake (11.1b, B9): F1 (an LS/FS control TD behind a TT left unanswered completes STALL on its Data or Status TRB; root ports keep
  the Transaction Error); F2 (fold_at_ms/fold_ms[/fold_us]: the device away, the hub's port state unchanged, then conn 1, en 0, c_conn
  1; the Competition Pro's drop folded; drop_every; the root-port form root_fold_at_ms/root_fold_ms and N48's root_fold2_on_stop); F3
  (cc 36 for an interrupt IN to an absent device behind a TT); F4 (DK_RECV 3151:4011, 84-byte configuration, if0 every 1 ms, the keys'
  interface every 250 ms, the others and the NAK variant NAK); F5 (fs_periodic_dead, F5p3's input only, pinned in golden_read/, never
  a T-ENUM golden or a killer); the Output Endpoint Context write-back for interrupt endpoints (EP State on every change; TR Dequeue on
  entering Halted or Stopped, else 0x0D000000 | counter << 4 [CONV]); DK_HID5, DK_HIDBIG; cconn_reset_kind (N47); fu_rd_requests.
- T-ENUM: 90 scenarios, every transcript equal to its pinned golden (golden/SHA256SUMS, 90 rows), no violation, and each new one's own
  assertions (check6). Goldens re-cut and reviewed one by one (section 7): N2 (F1, rule 2, cc), N3, N19, N20, N26 (F3), N11rd,
  N29stall (rule 2's wait, cc), N15 (A18: DK_HID5 for the third-interface keyboard, ifmax); N1 unchanged (no ifx: its devices' every
  interface armed).
- T-ENC-U: 141 checks, 0 failures (the DMA block's arithmetic, the report areas, the epst/ifx/hid/if/note lines against hand literals,
  through usb_boot.c's formatter included as T-ENUM includes it).
- T-READ2 (read_s2.py --selftest): 43 cases, every one as expected: (a)-(l) as before (H22 now INFO in (b) and (c): the ratified rule
  changed, the assertions amended where they live) and (m), (m') without the re-enumeration, (n), (o) --kbd si, (o) --kbd no, (o) cut to
  150 s, (o2), (p), (p2), (p3) with its pin, (q), (r), (s).
- T-INTV, T-CELLS, T-BOOT, T-MMU-U, T-REF2, T-STRUCT-U, T-WORKER (with its self-test on the re-cut fixture): unchanged, PASS (ctest
  r0568_*: 11 of 11).
TEST-AUTHORING BUGS FOUND AND FIXED (recorded, not silently corrected):
- the fake's root-port reset did not re-initialise the device's toggles (the hub model's did); found by N44 (a toggle-mismatch
  violation after F2's root fold);
- revision 5's reader, U7: its "answers its report descriptor" took the first ORPHAN hid record (a hid record always precedes its
  device's dev record), so at S2 it printed the MOUSE's rdlen=52 for the joystick (docs/gate4/s2_reader_output.txt, the U7 line); the
  joystick had STALLed (#28). U7 is an INFO row: S2's verdict is unchanged. Now read from the joystick's own enumerations on its port;
  (q) asserts "U7 INFO STALLs its report descriptor on the VL805 (rd=stall)";
- my own while writing: the N36 and N43 assertions' first regexes matched the first connect on the port, not the folded one, and the LS
  port's st (0x0301); N48's trigger placed after Disable Slot's early return; the devspec literals padded for -Wmissing-field-initializers.


6. THE MUTANTS (spec 12 as revision 6 gives them; AT-8)
-------------------------------------------------------
mutate_usbh.sh on ef6613bc (docs/gate3_a2/mutants_ef6613bc.txt): every killer passed on the unmutated clone first; 106 mutants (K1-K100,
the twins K42b, K54b, K45b, K46b-K46d): 103 KILLED, 3 EQUIVALENT argued, 0 survived. K87 and K95's first plants did not compile
(-Werror: -Wtype-limits, an unused parameter): a vacuous kill, re-cut in forms that compile and re-run on f7ae93dc: both KILLED by their
named scenarios (N40, N47). EQUIVALENT:
- K4 and K10: as argued at Gate 3 (docs/gate3_record.md section 8), unchanged.
- K96 (NEW; the spec's row expects "two gone records" in N48): a J_REMOVE queued for a slot whose removal is running ends at once with no
  record when it runs (usbh_remove_run's first test); it could act only on the slot re-allocated before it runs, i.e. behind a J_ENUM
  queued between the running removal's start and the second change's read; a change is read during a running J_REMOVE only on a ROOT
  port (a hub port's change is read by a J_HUBCHG, which cannot run then: one job at a time); the VL805 and the fake have ONE USB 2 root
  port (P2:H12, usb2=1-1), whose child is the removal's own target, and any J_ENUM queued meanwhile names a port of that child's subtree
  and is purged at its free (usbh_job_purge, G3-F7). So K96 is unobservable in this machine; the guard stays as A2.1 orders it. N48
  still pins the second change read during the removal (two port records, one gone record).


7. THE GOLDENS, REVIEWED (each against A2 and spec 6-7 as revision 6 gives them)
--------------------------------------------------------------------------------
N36: the Pro on hub port 4, its report request unanswered -> STALL (F1) ~2 ms after it -> rule 2's wait -> the folded change read 237 ms
  after the STALL (S2's #28 -> #35) at HB_W_CLR -> "hid rd=dropped cc=6", gone reason=detach, a reset of port 4 at +115 ms (the
  debounce), the re-enumeration with rd=skip, reports counted; no cc 36. N37: the LS mouse away 100 ms (cc 36 four times, three resets
  and a disarm within 2 ms: F3 on a configured pipe), then the folded change: gone detach, reset, new addr and dev. N38: the receiver's
  three interfaces armed (A-C), no ifx; epst at 60 000 and 120 000 ms: DCI 3 n = 59 572 / 119 572 (1 ms), DCI 5 n = 0 enq 1, DCI 7 n =
  238 / 478 (250 ms); the hub's status pipe n = 4. N38u (190 s): DCI 3, 5, 7 st=1 enq=1 n=0 cc=0 at 60, 120, 180 s. N39: the disconnect
  first (the fake reports at once), one cc 36 and its reset, gone, the queued pipe reset purged, the re-attach 600 ms later. N40: rings
  A-D, note ifmax n=5, ifx if=4. N41: root-port FS (PSIC 0), rd=stall cc=6 at once. N42: rd=stall cc=6 at +1,001 ms, kept, reports.
  N43: port 4's J_ENUM (a genuine STALL's 1 s wait) queued ahead of port 3's rule-1 J_REMOVE; gone at +1,028 ms; port 3 re-enumerated 15
  ms after it (the slot-free J_ENUM). N44: root fold: four cc 4 (root port: no TT), the PSC (st 0x0601 ch 0x4002), gone, reset, new addr
  and dev. N45: rd=stall cc=6 at +1,001 ms, armed, cc 36 x4, the fold read at +1,199 ms, gone (late drop), rd=skip; one request in all.
  N46: HS device, note mpsmax n=1024, ifx if=0 mps=1024, if1 armed (ring A). N47: after the enumeration, the port record (st 0x0303 ch
  0x0001) and note cconn n=2, no gone. N48: two root port records 0 ms apart (the second read during the removal), one gone. N49: the
  E6 abandon (one gone reason=abandon), nothing on port 3 until the fold at 3,050 ms, then one enumeration.


8. THE IDENTITY (spec 9, T-ID2; AT-2, AT-4) AND RULE L ON CORE 0 (10.8; AT-3)
-----------------------------------------------------------------------------
build_identity_r0568.sh 74e5a65c ef6613bc (docs/gate3_a2/identity_record_ef6613bc.txt): R0568 IDENTITY: PASS, every row: P-1 (a) F, H,
the bootstrap and P cmp-identical at B and R (kernel8.img and ELF); I1 F = daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a,
cmp-identical to /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only); I2 no USB-host symbol
in F, H, boot, P; I3 U builds (1,040,292 B, sha256 1b29645807eaa3b514478edb201e6ebebb7aae1a965d5d6567a8f710df304566), its banner, its
witness, usbh_dma 806,912 B 64 KiB-aligned, g_usb_cells 8,960 B, usbh_state 9,472 B, U4 on the real objects, check_rpi4_boot_image.sh 41
PASS, check_usb_worker.sh U1-U12, the den scan's rows equal F's (W9-4, F-1, carried), the flip scan, check_cores_board_structure.sh,
T-STRUCT-U (g); 10.8 (b) check_cck_structure.sh strict, B's F ELF against U's ELF: SAME STRUCTURE at SC1 and SC2 (11 functions).
10.8 (a): check_cck_structure.sh --verify inside the full verify against BASE_COMMIT 836a7801 / BASE_IMG 8d83b210, unmoved (section 9).


9. THE FULL VERIFY (AT-9)
-------------------------
docs/gate3_a2/verify_record.txt. ONE attempt, ef6613bc (the code commit), a clean clone /home/francesco/aminds-build/r0568-a2-verify1,
alone under flock -x /home/francesco/aminds-build/.timing.lock (free at the queue, 09:09:45), TMPDIR=/home/francesco/aminds-build/tmp,
nice -n 19, -j3; 09:09:45 to 10:46:40: VERIFY_EXIT=0; 0 lines beginning [FAIL]; 35,107 [PASS] = 35,055 (Gate 3's verify) + 52 (T-ENC-U
+23, T-ENUM +15, T-READ2 +14); 4 [SKIP] by design (the same four); R0536 T10/T11 and R0541 T-WAKE-LAT (p90 166 ns) passed at the first
run, no re-run; check_cck_structure --verify "check_cck_structure: PASS" against BASE_COMMIT 836a7801 / BASE_IMG 8d83b210, UNMOVED (AT-3).
A2 added no verify echo string (no CMakeLists.txt change). The clone was removed by its literal path; the log stays at
/home/francesco/aminds-build/r0568-a2-verify1.log (51,170 lines, sha256 c4f348572af54261a8e3f8fb4b34c7a29a1f767a26dbb5d57c196bf7231004e9).


10. THE S2b IMAGE, RULE L, THE RUN SHEET
----------------------------------------
releases/R0568_USB_Enumeration/tests/target/build_s2b_r0568.sh (new: build_s2_r0568.sh with only its names changed) ef6613bc, after the
verify (docs/gate3_a2/s2b_image.txt): the F configuration plus -DAMINDS_USB_HOST=ON, name r0568-s2b-usbhost, disk spooky_town_fixed.adf,
built twice from a git archive into two build directories: kernel8.img 1,040,332 B, sha256
980692262de115446b43b8c519691e05a483642b7bcf0ffa19518dccc97dde3b, both cmp-identical; ELF
5deca8879935a90c66c3f1a40a756eb642c729df62680f31cc8e3eeef86ae84e, both cmp-identical; the banner "... flip-core=on flip-cut=on
disk-menu=on usb-host=on disk=spooky_town_fixed.adf"; the configure witnesses; check_rpi4_boot_image.sh 41 PASS; check_usb_worker.sh
U1-U12 12 PASS on its ELF. The folder /home/francesco/aminds-build/r0568-images/kernel8-r0568-s2b-usbhost/: kernel8-r0568-s2b-usbhost.img,
config.txt (src/hal/rpi4/config.txt with only kernel= changed, an Italian first comment line naming the image and the log
r0568_s2b_usbhost.log; sha256 5534cb24e917895c738422aa5ae6f5a72f49c05b340f0206a9181456567cdca7), SHA256SUMS (sha256sum -c: OK). NOT
delivered to /home/francesco/aminds-target-images/ (the coordinator's).
RULE L, settled by the strict comparison the sheet left open: check_cck_structure.sh strict, B's F ELF (the identity's, 74e5a65c)
against the S2b ELF: SAME STRUCTURE at SC1 (enter_one_cck.part.0, 2,800 instructions, all 539 internal branch targets equal) and SC2 (10
functions), exit 0 (docs/gate3_a2/cck_strict_s2b.txt). So S2b's rule-L row is INFORMATION (read_s2.py without --cck), as at S2; the
placeholder of docs/gate4/sitting_plan_s2b.txt is replaced by this reading (and its "BOZZA ... NON E' DA AVVIARE" line by the ratification
and the image's sha256, a dated replacement).
The run sheet: docs/gate4/run_sheet_s2b.txt (Italian): the kernel / nome log / esito da verificare table; the same three devices in the
same sockets as S2 (receiver upper black, mouse upper blue, joystick lower black, lower blue free); the wireless keyboard switched on and
paired BEFORE power-on; the steps of the plan; the three after-questions ("demo come sempre si/no", "tastiera accesa, associata e usata
si/no", the replug socket); INVALID repeated once; the rollback kernel8-r0569-shipped; the reading command with --demo and --kbd.


11. FINDINGS AND READINGS (each also where it is made; for him or Gate 4 to correct)
------------------------------------------------------------------------------------
G3A2-F1 N45's "exactly one report-descriptor request per attach, two in all" (B6) cannot hold as written: the late drop makes the folded
  re-attach skip the request (rd=skip, as the same item says), so the Competition Pro is asked ONCE in all. N45 asserts one; K93's
  killer ("a third report-descriptor request") holds with a joystick that drops at EVERY attach (the fake's drop_every, S2's #39-#48
  repeating #28-#35): without the entry each re-attach asks again and drops again. A test text, no rule changed. For Gate 4 to confirm.
G3A2-F2 K96 equivalent (section 6): the spec's killer cannot fire in this design.
G3A2-F3 The ifx entries are kept per slot up to USBH_IFX = 8 [CONV, Gate 3], A2.4's own worst-case figure ("at most 8 interfaces each");
  a ninth alternate-0 interface not armed would have no ifx record and no note (A2 defines none). For him to confirm, or a note to add.
G3A2-F4 The epst snapshot reads the used slots that are CONFIGURED (a slot mid-enumeration has no configured endpoint context): my reading of
  A12's "every armed interrupt pipe of every used slot".
G3A2-F5 The reader's readings where A2.7 leaves a choice (read_s2.py's docstring): the report request's time is not logged, so H32's "within
  1 s of its request" and both 10 s windows are read from the joystick's addr record; the joystick's first enumeration is the first addr
  record on the port of its dev records (a dropped enumeration has no dev record); W1's "correct enumeration" also counts a rdlen; H33's
  "same VID:PID" is unchecked when the folded-out child had no dev record yet (N36's case); a snapshot = the epst records of one t=.
G3A2-F6 Test texts placed as the code required: N48 is a ROOT-port scenario (a hub port's change cannot be read during a running J_REMOVE);
  N43's folded return is placed by fold_us inside a 1 ms window (3,100 ms) so that port 4's J_ENUM is queued while the J_HUBCHG reads port
  3; N38u and F5p3 run 190 s (H35's "two snapshots at t >= 120 s", needed by (o) and (p3)); T-READ2 (o) gains the 150 s cut (K90's
  killer) and (m) the variant without the re-enumeration (K89's killer: (q) cannot kill K89, its H33 reads "not acted on" before the
  checks K89 removes); N15's third-interface keyboard is DK_HID5 (A18); N36's "variant T" is the fake's variant D with fold_ms.
G3A2-F7 The fake's Running TR Dequeue is written only at a state change, so it stays constant across snapshots while Running (still
  unrelated to progress, as B9 asks; (o2) edits it to differ).
G3A2-F8 Revision 5's U7 row misattributed the mouse's report descriptor at S2 (section 5): S2's recorded U7 INFO line is wrong; nothing else.


12. DEVIATIONS AND WHAT IS LEFT
-------------------------------
- Model: Opus 5.5 at Gate 1 placement (a Gate 1 step, the policy's Sonnet): a recorded deviation (rule 14), as at Gate 3 of revision 5.
- The identity and the mutant run overlapped each other (no verify running then); the verify ran alone under the lock.
- Not done here, as the brief leaves them: NATIVE_USB_INPUT_MILESTONE_STATE.md beyond the P3 row's placement line, CLAUDE.md item 1,
  Gate 4, the delivery to /home/francesco/aminds-target-images/ (the coordinator's), the sitting (his).
What is left before S2b: Gate 4, and the coordinator's delivery of the image folder.
