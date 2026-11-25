R0572 - Gate 2 attempt 1: dispositions (revision 4 of the drafts), 2026-11-25
Review: docs/gate2/blind_review_1.md at 3c902b9d (Sonnet, blind): PASS WITH CONDITIONS, C-1..C-9, N-1..N-8, no blocking item.
Model: Sonnet 5.5. Rulings of the coordinating session are marked [RULING]. Spec = specs/external_drives_menu.txt; A3 = docs/adr_0086_a3_draft.txt; A1 = docs/adr_0091_a1_draft.txt;
sheet = docs/gate1/ratifica.txt; plan = docs/gate1/sitting_plan.txt; RD = R0572_External_Drives_Menu.md. The spec's edits are in docs/gate2/apply_spec_rev4.py.txt.

C-1  APPLIED [RULING]. The computed default is as narrow as its rationale: SMP_CORES's own research and bench deny terms (CMakeLists.txt:281-286: SMP_BARRIER, SMP_FAULT_TEST,
     SUBSTRATE_PROBE, ENGINE_PROFILE, VSYNC_ALIGN, CORES_K, CORES_FORCE_WAIT, NO_MUSIC, BRINGUP_STAGES, VSYNC_PROBE, FLIP_CAL, a non-default layout) plus AMINDS_USB_HOST. AMINDS_SMP is not
     required; BOARD_HASH is not a deny term (boot 4 needs H with the drives). A1.2 rewritten with the spelled condition; A1 Alternatives corrected (the wide rule is "superseded", the
     unconditional ON rejected); A3.11, spec 9.1, 14.7, RD, sheet (A1-i) with "if refused". USB_PROBE ANALYSED: NOT a deny term. DEPARTURE FROM MY FIRST DRAFT of this fix (I had written it as a
     deny term): R0567-1's own refusal text says "the probe image is the shipped configuration plus the probe ... the same boot shows the machine undisturbed" (CMakeLists.txt:817-818), the
     same ground on which SMP_CORES leaves CORE0_PROBE out (:316); a deny term would stop the probe image being the shipped configuration plus the probe. A recipe wanting the historical
     S1/S1b image passes -DAMINDS_EXT_DRIVES=OFF (spec 9.3 sweep). The untested combination (USB_PROBE with the drives; both add an init-time mailbox caller) is a [HYPOTHESIS] read by
     check_flip_mbox.sh on such an image at Gate 3. Mutant M36 (each deny term dropped in turn).
C-2  APPLIED [RULING]; THE REVIEWER'S PREMISE WAS WRONG. D7 a is delivered literally: the R0569 recipe (releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh) plus
     -DAMINDS_EXT_DRIVES=OFF must give an F kernel8.img cmp-identical to kernel8-r0569-shipped.img (sha256 daf1645b...8c0a), read in place. Evidence [REPO]: R0568's identity record on
     origin/r0568-gate0, docs/gate3_a2/identity_record_ef6613bc.txt:8, :21 (I1), :38-39, shows the same recipe cmp-identical to the file. A1.3, A3.12, spec 10.1 rewritten; the [CONV] weakening
     withdrawn; failure returns the release to Gate 3/1, not weakened. The flag cannot be passed to that script, so a NEW script tests/target/build_shipped_r0572_off.sh derived from it
     (the original untouched; (A1-vii)); H, the boot kernel and the host binaries stay on the differential method against B. The sheet's sentence (item 5) is kept and now cites the
     recipe by path. I did NOT add the reviewer's "cmp -l limited to build-identity offsets" proof: the cmp is whole-file identical, so it is not needed.
C-3  APPLIED [RULING]. Half-period 4 fields (79.9 ms) = 12.5 changes/s; a full LIT-WRITE-LIT cycle 8 fields = about 6.3 blinks/s: A3.10, spec 6.4, sheet item 3, plan step c2. His D2 a "circa 6
     volte al secondo" is read as blinks (full cycles) and stated as such on the sheet (and under (A3-iii)); his answer is not reworded.
C-4  APPLIED. RD lines 23, 37 (three glyphs) corrected with the dated supersession; A3 line 3 status "revision 1" -> revision 4; the sheet asks to ratify "REVISIONE 4" (title, Testi, D1);
     A1's headers revision 4. The three documents now agree with spec rev 4.
C-5  APPLIED, option "hoist" (my choice, stated). Spec 7.4 / A3.5: the colour choice is hoisted out of the per-glyph-row loop: the row's 80 ink and paper indices are computed once before the
     loop and the loop reads them; `#else` keeps today's loop text byte for byte (D7 a). Cost restated: 80 compares a row replacing today's 640 attribute tests; "no measurable change" is
     a [HYPOTHESIS] with boot 1's rule L as its test; the cite corrected to the loops at am_fb_rpi4.c:1263-1267 (the fg/bg lines are :1265-1266). Mutant M37 (arrays not recomputed on a span change).
C-6  APPLIED (a)-(f). (a) M34: set_row ignores the span in its diff. (b) M35: now < last_write counted as written. (c) M36: each deny term dropped in turn (USB_HOST named). (d) spec 14.3: the
     name-byte mapping to 0x7F is a declared difference of T-XD-IDENT (cells differ, pixels do not, 14.6 (c)); M39. (e) the form function lives in the menu unit's [pure] group
     (am_dm_light_form; (A3-xviii)), tested directly in 14.5 (b); 14.5 (d) says "fields where state is CLOSED and `want` is clear" (the closing field reads once). (f) 13.1 lists the host
     group's new view reads (u[k].conn, u[k].place, pend_unit) beside `tab` in drv_poll, and the pure group's pinned set gains am_dm_light_form.
C-7  APPLIED. (a) [RULING] sitting plan step e: a change of DF0's or NAME's sha256 after boot 3 is INFORMATION, not a FAIL and not an invalid boot; if DF0 was written R-XD-PERSIST is NOT read
     from it (his D6 a); also on the sheet item 7. (b) "riletto" -> "RIPETUTO". (c) the plan names which banner: the SD lines come before the Kickstart banner line "[R0449 KS]" (ADR-0092 D3.1);
     the image-identity banner is named separately. (d) the plan names refexport_xd (ADR-0092 D8.4) for boots 2 and 4, its build directory (like build-r0564-cmp) and its --version, both in the
     run sheet. (e) stated as intentional (plan, spec 11.3, sheet item 6): rule L on the DF0 profile only; boot 3 has no rule-L criterion.
C-8  APPLIED [RULING]. A1.7 and the sheet carry (A1-i) the narrow default, (A1-ii) H with the drives (INF), (A1-iii) now_cck returned, (A1-iv) the hot loop OFF vs ON on one tree, (A1-v) the
     banner token's place and the declaration's move, (A1-vi) the status-line field, (A1-vii) the identity script; each with "if refused". The sheet's "hanno i drive acceso di serie" now
     carries its grade ([DEDOTTO] from the acceptance; (A1-ii)).
C-9  APPLIED [RULING]. A new script, tests/host/hotloop_r0572.sh (menu ON on both sides), named in spec 1.2, 11.1, 13.8 and A1.4; R0571's hotloop_r0571.sh (menu OFF both sides, ADR-0092
     D9.3) is not edited. Also named: build_shipped_r0572_off.sh, build_identity_r0572.sh, mutate_r0572.sh.
N-1  APPLIED. gen_menu_font.py COUNT cited at :38 (spec 8.1).
N-2  APPLIED. A3.15 row 5b: the Roadmap's "one cell" is corrected at its next revision (the Roadmap is non-normative).
N-3  APPLIED. Spec section 7 reordered: 7.1, 7.2, 7.3, 7.4.
N-4  APPLIED. Spec 5.2a and A3 (A3-xix): `[R0572] df<u> disk change NOT taken: <name> is in DF<j>` and `... - cannot identify`; mutant M38; on the sheet.
N-5  APPLIED [RULING]. Spec 9.3: the inventory and its dispositions are Gate 3's FIRST record, before any src/ change, naming the verify-enabled tests that build default images (for example
     r0563_cck_structure).
N-6  APPLIED. A1.1: the XD branch sets `now = bus->timing->cck` (am_bus.c:232) and the #else branch passes `bus->timing->cck` (:271-272): a [REPO] fact; the HYPOTHESIS is removed.
N-7  APPLIED. Sheet (A3-xvii) and plan row 6: boot 3's row 6 confirms that on the selected tab the shape alone separates WRITE from LIT.
N-8  APPLIED [RULING]. The model decision is recorded with Gate 1 in A3, A1, the spec header, RD and the sheet: Sonnet 5.5 for Gates 1-5 under rule 11 (attempt 1 ran on Sonnet, blind); one
     named escalation: an unexplained hot-loop, check_cck_structure.sh or rule-L finding goes, alone, to gate-deep-investigation.

DEPARTURES FROM THE REVIEWER'S FIXES: C-2 (not needed: whole-file cmp, premise wrong); C-1's USB_PROBE (not a deny term, reasons above); C-5 (hoist chosen over restating the cost).
