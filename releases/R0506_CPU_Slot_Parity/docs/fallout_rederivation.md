# R0506 — the re-derived assertions, mechanically

`git diff -U0` of every test the arbiter change touched, taken at Gate 4 (2026-09-30), so each old number and its replacement stand side by side. The Denise goldens (5 files) are binary-like frozen outputs and are listed by name only; they were regenerated with `test_denise_trace --generate` / `test_denise_quiescence --generate` from the R0506 engine.

```diff
diff --git a/releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c b/releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c
index 7feee24b..07ef8aba 100644
--- a/releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c
+++ b/releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c
@@ -172,3 +172,4 @@ int main(void)
-        CHECK(tr.count == 1u && rec[0].steal_wait == 2u && rec[0].waits == 1u,
-              "...two thefts and one mis-phase in the trace record - the instrument's "
-              "fields keep their meanings (A2.2's `waits`/`steal_wait` clause)");
+        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
+              "...three thefts in the trace record - R0506: the blit holds $41 too "
+              "(C-BL1, every step a slot), so the odd clock is a theft, not H-3's "
+              "mis-phase; `waits` is retired to 0");
@@ -192,2 +193,2 @@ int main(void)
-        CHECK(tr.count == 1u && rec[0].steal_wait == 1u && rec[0].waits == 2u,
-              "...one theft and two mis-phases");
+        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
+              "...three thefts (R0506: $41 and $43 are the blit's, not mis-phases)");
@@ -226,2 +227,3 @@ int main(void)
-            CHECK(tr.count == 1u && rec[0].steal_wait == 2u && rec[0].waits == 2u,
-                  "...two thefts ($12, $14) and two mis-phases ($13, $15)");
+            CHECK(tr.count == 1u && rec[0].steal_wait == 4u && rec[0].waits == 0u,
+                  "...four thefts ($12, $14 the blit's; $13 the blit's idle slot; $15 the "
+                  "sprite's) - R0506: every denial is a held slot");
@@ -251,2 +253,2 @@ int main(void)
-        CHECK(tr.count == 1u && rec[0].steal_wait == 1u && rec[0].waits == 2u,
-              "...one theft and two mis-phases in the second record");
+        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
+              "...three thefts in the second record (R0506)");
@@ -275,5 +277,5 @@ int main(void)
-            CHECK(spent == 1u && g_m.timing.hpos == 0x0042u && g_m.chipset.blt_released == 0u,
-                  "*** 6. no blit, request at the odd $41: one mis-phase, granted the even "
-                  "$42 - F-6 unchanged for the uncontended machine; nothing released");
-            CHECK(tr.count == 1u && rec[0].steal_wait == 0u && rec[0].waits == 1u,
-                  "...no theft, one mis-phase");
+            CHECK(spent == 0u && g_m.timing.hpos == 0x0041u && g_m.chipset.blt_released == 0u,
+                  "*** 6. no blit, request at the odd $41: granted at once on $41 - R0506: "
+                  "the first open slot of either parity; nothing released, nothing waited");
+            CHECK(tr.count == 1u && rec[0].steal_wait == 0u && rec[0].waits == 0u,
+                  "...no theft, no wait");
diff --git a/tests/machine/test_agnus_skeleton.c b/tests/machine/test_agnus_skeleton.c
index f6f774b3..bb9c4107 100644
--- a/tests/machine/test_agnus_skeleton.c
+++ b/tests/machine/test_agnus_skeleton.c
@@ -571,2 +571 @@ static void test_the_beam_registers(void)
-        if ((m.timing.hpos & 1u) != 0u
-                || w != expected_vhposr(m.timing.vpos, m.timing.hpos)) {
+        if (w != expected_vhposr(m.timing.vpos, m.timing.hpos)) {
@@ -578,2 +577,3 @@ static void test_the_beam_registers(void)
-          "ALL landed on an even hpos and ALL composed correctly - hpos 227 is "
-          "unreachable through the bus by construction (F-AG3)");
+          "ALL composed correctly at the slot of their grant - R0506: the grant lands "
+          "on the first open slot of either parity, so the read sees the beam where "
+          "it was issued (the even-landing rule of F-AG3 retired with H-3)");
@@ -619,4 +619,4 @@ static void test_the_beam_registers(void)
-            CHECK(bus_read16(&ntsc, REG_VHPOSR) != unreachable
-                      && (ntsc.timing.hpos & 1u) == 0u,
-                  "...and the same read THROUGH THE BUS cannot see it: the grant moved "
-                  "the beam off slot 227 to an even one before the transfer");
+            CHECK(bus_read16(&ntsc, REG_VHPOSR) == unreachable,
+                  "...and the same read THROUGH THE BUS now sees it too - R0506: slot 227 "
+                  "is open (no fixed channel, no claimant), so the grant lands on it and "
+                  "the transfer reads 227 (F-AG3's 'unreachable' was H-3's parity)");
diff --git a/tests/machine/test_bitplane_dma.c b/tests/machine/test_bitplane_dma.c
index eefb2bca..283d2d97 100644
--- a/tests/machine/test_bitplane_dma.c
+++ b/tests/machine/test_bitplane_dma.c
@@ -714,7 +714,8 @@ static void test_group2_the_theft(void)
-                  "*** a CPU chip-RAM access standing on a STOLEN even slot waits: one "
-                  "colour clock for the theft, one more for the odd slot that follows, "
-                  "and is granted on the next free even slot");
-            CHECK(tr.count == 1u && rec[0].steal_wait == 1u && rec[0].waits == 1u,
-                  "*** and the trace DISCRIMINATES: steal_wait 1 (the denial Agnus "
-                  "caused), waits 1 (the mis-phase denial) - H-3's observable is not "
-                  "overloaded, it gets a sibling field");
+                  "*** a CPU chip-RAM access standing on a STOLEN even slot (cell 2, plane "
+                  "6) waits TWO colour clocks - cell 3 is plane 2's, the next open slot is "
+                  "cell 4 - R0506: the first open slot of either parity, and with BPU=6 the "
+                  "odd cell that follows is a bitplane cell too");
+            CHECK(tr.count == 1u && rec[0].steal_wait == 2u && rec[0].waits == 0u,
+                  "*** and the trace records both as theft: steal_wait 2, waits 0 - "
+                  "R0506 retired H-3's mis-phase wait, so `waits` is structurally 0 "
+                  "and every denial is a slot another owner held");
@@ -727 +728,6 @@ static void test_group2_the_theft(void)
-    /* The control: a mis-phase with nothing stolen records waits only. */
+    /* The control: an odd slot NOBODY holds records no wait at all. Before
+     * R0506 this control stood inside the fetch window at start + 9 (cell 1)
+     * and expected one parity CCK; under R0506 cell 1 is plane 4's slot in a
+     * BPU=4 line - a theft, not a mis-phase - so the open odd slot has to be
+     * taken OUTSIDE the window, three CCK before DDFSTRT's first fetch, where
+     * no plane, sprite or refresh owner stands. */
@@ -735 +741 @@ static void test_group2_the_theft(void)
-        if (drive_to_hpos(&m, (uint16_t)(start + 9u))) {   /* an odd slot */
+        if (drive_to_hpos(&m, (uint16_t)(start - 3u))) {   /* an open ODD slot */
@@ -739,4 +745,4 @@ static void test_group2_the_theft(void)
-            CHECK(tr.count == 1u && rec[0].waits == 1u && rec[0].steal_wait == 0u,
-                  "*** the control: a mis-phased access with NOTHING stolen records "
-                  "waits 1 and steal_wait 0 - the two counters mean two different "
-                  "things and are not a re-spelling of each other");
+            CHECK(tr.count == 1u && rec[0].waits == 0u && rec[0].steal_wait == 0u,
+                  "*** the control: an access from an odd slot with NOTHING stolen "
+                  "records no wait at all - R0506: the odd slot is open, the grant is "
+                  "immediate (H-3's one-CCK mis-phase is gone)");
diff --git a/tests/machine/test_blitter.c b/tests/machine/test_blitter.c
index 14a0ab91..1d88b5eb 100644
--- a/tests/machine/test_blitter.c
+++ b/tests/machine/test_blitter.c
@@ -1437 +1437 @@ static void test_group6_contention(void)
-        CHECK(spent == 8u && g_m.chipset.blt_busy == 0u,
+        CHECK(spent == 7u && g_m.chipset.blt_busy == 0u,
@@ -1439,7 +1439,7 @@ static void test_group6_contention(void)
-              "and granted the moment it ends - 8 colour clocks, the blit's own seven "
-              "slots plus the odd clock after them. node002F, verbatim: BLTPRI is "
-              "\"preventing micro from stealing any bus cycles while blitter DMA is "
-              "running\"");
-        CHECK(tr.count == 1u && rec[0].steal_wait == 4u && rec[0].waits == 4u,
-              "...and the trace still DISCRIMINATES: four thefts (the blitter's four "
-              "claimed EVEN slots) and four mis-phases. `steal_wait` was widened BY "
+              "and granted the moment it ends - 7 colour clocks, the blit's own seven "
+              "slots (R0506: the odd clock after them is open and taken at once). "
+              "node002F, verbatim: BLTPRI is \"preventing micro from stealing any bus "
+              "cycles while blitter DMA is running\"");
+        CHECK(tr.count == 1u && rec[0].steal_wait == 7u && rec[0].waits == 0u,
+              "...and the trace records seven thefts and no mis-phase - R0506: every "
+              "one of the blit's seven slots, idle included (C-BL1), is a held slot. `steal_wait` was widened BY "
@@ -1494,2 +1494,2 @@ static void test_group6_contention(void)
-        CHECK(tr.count == 1u && rec[0].steal_wait == 2u && rec[0].waits == 1u,
-              "...two thefts and one mis-phase, and the blit is NOT over - the "
+        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
+              "...three thefts (R0506: $41 is the blit's idle slot, held) and the blit is NOT over - the "
diff --git a/tests/machine/test_bus_trace.c b/tests/machine/test_bus_trace.c
index 1b3ee752..67c1880b 100644
--- a/tests/machine/test_bus_trace.c
+++ b/tests/machine/test_bus_trace.c
@@ -160,4 +160,5 @@ static void test_the_wait_count_is_recorded(void)
-    CHECK(saw_a_wait == 1,
-          "*** and a MIS-PHASED one records the CCK it waited - which is precisely "
-          "the quantity hypothesis H-3 adopts a convention for, and the reason this "
-          "instrument exists at all");
+    CHECK(saw_a_wait == 0,
+          "*** and an access issued from an odd slot records zero waits too - R0506 "
+          "retired H-3's mis-phase: the 68000 takes the first open slot of either "
+          "parity, and `waits` stays 0 on an uncontended bus (the field remains, as "
+          "the instrument's history and for a future owner)");
diff --git a/tests/machine/test_copper.c b/tests/machine/test_copper.c
index f4fef7fb..8b439ec8 100644
--- a/tests/machine/test_copper.c
+++ b/tests/machine/test_copper.c
@@ -1660,8 +1660,8 @@ static void test_group9_priority_and_determinism(void)
-        CHECK(st == AM_OK && spent == 21u,
-              "*** THE 68000 IS TOTALLY STARVED FOR THE MOVE RUN'S DURATION and is "
-              "granted the moment the list reaches its WAIT: 21 colour clocks denied, "
-              "not one of them an even slot the Copper left free. R0410's bounded-"
-              "denial guarantee is RETIRED by this release and this is what replaces "
-              "it - F-CP8's \"steals memory cycles from ... the 680x0\", modelled");
-        CHECK(tr.count == 1u && rec[0].steal_wait == 10u && rec[0].waits == 11u,
-              "*** and the trace still DISCRIMINATES: ten thefts (the Copper's ten "
+        CHECK(st == AM_OK && spent == 0u,
+              "*** R0506: THE 68000 IS NOT STARVED BY A MOVE RUN - the Copper takes the "
+              "even slots (F-CP8's theft, still modelled) and the 68000 is granted the "
+              "odd slot it stands on, at once. Under the retired even-only rule this "
+              "access waited 21 colour clocks; State of the Art's dancers were drawn at "
+              "half speed by exactly that difference");
+        CHECK(tr.count == 1u && rec[0].steal_wait == 0u && rec[0].waits == 0u,
+              "*** and the trace records neither theft nor wait (R0506). Before it: ten thefts (the Copper's ten "
diff --git a/tests/machine/test_esync_access.c b/tests/machine/test_esync_access.c
index da30f621..e6ff0b89 100644
--- a/tests/machine/test_esync_access.c
+++ b/tests/machine/test_esync_access.c
@@ -641,3 +641,3 @@ static void test_the_other_classes_are_unchanged(void)
-    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 3u,
-          "chip RAM from an odd slot still costs 3 CCK - one H-3 parity denial plus "
-          "its own 2. The E clock does not reach the arbitrated world at all");
+    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
+          "chip RAM from an odd slot costs 2 CCK - R0506: no parity denial, the odd "
+          "slot is open. The E clock does not reach the arbitrated world at all");
@@ -772,2 +772,2 @@ static void test_the_trace_exposes_the_e_wait(void)
-          "an ARBITRATED cycle from an odd slot is granted after one denial");
-    CHECK(tr.count == 2u && tr.records[1].waits == 1u
+          "an ARBITRATED cycle from an odd slot is granted at once (R0506)");
+    CHECK(tr.count == 2u && tr.records[1].waits == 0u
@@ -775,2 +775,3 @@ static void test_the_trace_exposes_the_e_wait(void)
-          "*** its record carries waits == 1 and e_wait == 0 - two different waits, "
-          "two different fields, neither borrowing the other's meaning");
+          "*** its record carries waits == 0 and e_wait == 0 - two different fields, "
+          "neither borrowing the other's meaning; R0506 retired the parity wait the "
+          "first used to show");
diff --git a/tests/machine/test_iack_esync.c b/tests/machine/test_iack_esync.c
index e73f94d7..f0921083 100644
--- a/tests/machine/test_iack_esync.c
+++ b/tests/machine/test_iack_esync.c
@@ -16 +16 @@
- *    2. both anchor parities (one H-3 parity CCK after an odd anchor)
+ *    2. both anchor parities (no parity CCK after either anchor since R0506)
@@ -135 +135,5 @@ static uint64_t slot_wait_after_anchor(const am_timing_t *t, uint64_t dur)
-    return (anchor_hpos(t, dur) & 1u) != 0u ? 1u : 0u;
+    /* R0506 (ratified 2026-09-30): the 68000 takes the first open slot of
+     * either parity; on an uncontended bus the vector read waits nothing
+     * after either anchor. H-3's term is retired, the derivation's shape kept. */
+    (void)t; (void)dur;
+    return 0u;
@@ -283 +287 @@ static void test_1_the_entry_total_at_all_five_boundary_phases(void)
-                 (anchor & 1u) != 0u ? "ODD (one H-3 parity CCK)"
+                 (anchor & 1u) != 0u ? "ODD (no parity CCK since R0506)"
@@ -325,2 +329,2 @@ static void test_2_both_anchor_parities(void)
-        expected_waits = slot_wait_after_anchor(&m->timing, dur);
-        if (expected_waits != 0u) {
+        expected_waits = slot_wait_after_anchor(&m->timing, dur);   /* 0 at either parity since R0506 */
+        if ((anchor & 1u) != 0u) {
@@ -346 +350 @@ static void test_2_both_anchor_parities(void)
-                 expected_waits != 0u ? "odd" : "even", (unsigned)expected_waits);
+                 (anchor & 1u) != 0u ? "odd" : "even", (unsigned)expected_waits);
@@ -387,3 +391,4 @@ static void test_3_an_unconditioned_vector_read_pays_no_parity_cck(void)
-    CHECK(slot_wait_after_anchor(&m->timing, dur) == 1u,
-          "premise: the anchor falls at an ODD hpos (20 + 5 = 25), the case where a "
-          "chip-RAM vector read WOULD pay one parity CCK");
+    CHECK((anchor_hpos(&m->timing, dur) & 1u) == 1u,
+          "premise: the anchor falls at an ODD hpos (20 + 5 = 25) - the case where, before "
+          "R0506, a chip-RAM vector read paid one parity CCK; an UNCONDITIONED read paid "
+          "none then and none now");
@@ -477,5 +482,5 @@ static void test_4_the_acknowledge_never_contends(void)
-              && twin_tr.count == 1u && g_twin_rec[0].steal_wait > 0u
-              && g_twin_rec[0].cck > boundary + dur,
-          "premise, measured on the twin: an ARBITRATED chip-RAM read issued at this "
-          "boundary is denied by the Copper and granted only AFTER the acknowledge's whole "
-          "window would have ended - the chip bus is saturated for all of it");
+              && twin_tr.count == 1u && g_twin_rec[0].steal_wait <= 1u
+              && g_twin_rec[0].cck <= boundary + 1u,
+          "premise, measured on the twin (R0506): the Copper's MOVE run holds the EVEN "
+          "slots, so an ARBITRATED chip-RAM read issued at this boundary is granted within "
+          "one colour clock on an odd slot - the run no longer saturates the bus for the 68000");
@@ -495,2 +500,3 @@ static void test_4_the_acknowledge_never_contends(void)
-              && g_rec[1].steal_wait > 0u,
-          "*** ONLY the vector read waits: its record carries the Copper's thefts");
+              && g_rec[1].steal_wait <= 1u && g_rec[1].waits == 0u,
+          "*** the vector read is the only cycle that can be denied, and by at most one "
+          "theft (the Copper's even slot; the odd one is the 68000's - R0506)");
diff --git a/tests/machine/test_machine_boundary_poll.c b/tests/machine/test_machine_boundary_poll.c
index eaf785a6..6e045334 100644
--- a/tests/machine/test_machine_boundary_poll.c
+++ b/tests/machine/test_machine_boundary_poll.c
@@ -190,3 +190,6 @@ static uint64_t a1_slot_wait(uint16_t boundary_hpos, uint64_t dur)
-    uint64_t anchor_hpos = ((uint64_t)boundary_hpos + dur) % AM_TIMING_LINE_CCK_SHORT;
-
-    return (anchor_hpos & 1u) != 0u ? 1u : 0u;
+    /* R0506 (ratified 2026-09-30): the 68000 takes the first open slot of
+     * either parity, so an uncontended vector read after an odd anchor
+     * waits nothing. H-3's one-CCK term is retired; the rule's shape is
+     * kept so the derivation reads as ADR-0024 A1.2.3 wrote it. */
+    (void)boundary_hpos; (void)dur;
+    return 0u;
@@ -582 +585 @@ static void test_a_taken_interrupt_is_the_whole_step(void)
-          "by the rule (ADR-0024 A1.2.3; here 20 + 7 + 1 = 28): the documented 22 CCK - 44 "
+          "by the rule (ADR-0024 A1.2.3; here 20 + 7 + 0 = 27, R0506 having retired the slot wait): the documented 22 CCK - 44 "
@@ -618 +621 @@ static void test_a_taken_interrupt_is_the_whole_step(void)
-          "acknowledge's E wait (dur - 2) plus the vector read's parity CCK - computed from the "
+          "acknowledge's E wait (dur - 2) and no parity CCK (R0506) - computed from the "
@@ -893 +896 @@ static void test_level_7_is_edge_triggered_and_does_not_retrigger(void)
-          "here 20 + 5 + 1 = 26, where R0353 charged X-C7's 22)");
+          "here 20 + 5 + 0 = 25 under R0506, where R0353 charged X-C7's 22)");
@@ -950 +953 @@ static void test_levels_one_to_six_are_level_sensitive(void)
-          "20 + dur + slot wait from the rule (R0451, ADR-0024 A1; here 20 + 7 + 1 = 28)");
+          "20 + dur + slot wait from the rule (R0451, ADR-0024 A1; here 20 + 7 + 0 = 27, R0506)");
diff --git a/tests/machine/test_machine_timed_bus.c b/tests/machine/test_machine_timed_bus.c
index 18181ba6..769b787b 100644
--- a/tests/machine/test_machine_timed_bus.c
+++ b/tests/machine/test_machine_timed_bus.c
@@ -425,5 +425,5 @@ static void test_bsr_charges_nine_and_the_next_step_pays_the_parity_wait(void)
-    CHECK(m.timing.cck == RESET_END_CCK + 9u + 3u,
-          "the NOP after a mis-phased boundary charges 3 CCK - one parity-denial CCK plus "
-          "its own 2 - which is H-3's wait, and NOT part of any documented figure");
-    CHECK((m.timing.hpos & 1u) == 0u,
-          "the denial re-phased the machine: the boundary is even again");
+    CHECK(m.timing.cck == RESET_END_CCK + 9u + 2u,
+          "the NOP after an odd-slot boundary charges its documented 2 CCK - R0506: no "
+          "parity denial, the 68000 is granted the odd slot it stands on");
+    CHECK((m.timing.hpos & 1u) != 0u,
+          "no denial, no re-phasing: the boundary stays odd (R0506)");
@@ -472,3 +472,3 @@ static void test_a_32_bit_access_is_two_word_cycles_low_address_first(void)
-    CHECK(m.timing.cck == before + 5u,
-          "a mis-phased 32-bit access costs 5 CCK - ONE denial plus two 2-CCK cycles: the "
-          "second cycle inherits the corrected phase and waits for nothing");
+    CHECK(m.timing.cck == before + 4u,
+          "a 32-bit access from an odd slot costs 4 CCK - two 2-CCK cycles and no denial "
+          "(R0506); each cycle is still tested for eligibility separately");
diff --git a/tests/machine/test_memory_map.c b/tests/machine/test_memory_map.c
index e440dc5f..90381981 100644
--- a/tests/machine/test_memory_map.c
+++ b/tests/machine/test_memory_map.c
@@ -622,3 +622,3 @@ static void test_interim_timing_every_window_arbitrated(void)
-    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 3u,
-          "chip from an odd slot still costs 3 CCK - ARBITRATED waits for "
-          "the even slot (H-3), unchanged by R0356 and by R0408");
+    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
+          "chip from an odd slot costs 2 CCK - R0506: ARBITRATED takes the first open "
+          "slot of either parity; H-3's even-slot wait is retired");
@@ -643 +643,2 @@ static void test_interim_timing_every_window_arbitrated(void)
-    CHECK(am_timing_tick(&m.timing) == AM_OK && m.timing.hpos % 2u == 1u,
+    while (m.timing.hpos % 2u == 0u) { (void)am_timing_tick(&m.timing); }   /* R0506: the chip probe now costs 2, so one tick is not always enough */
+    CHECK(m.timing.hpos % 2u == 1u,
@@ -649,3 +650,3 @@ static void test_interim_timing_every_window_arbitrated(void)
-    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 3u,
-          "the custom-register window from an odd slot costs 3 CCK - "
-          "ARBITRATED by inference H-M7 (R0356, ADR-0016 C8)");
+    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
+          "the custom-register window from an odd slot costs 2 CCK - "
+          "ARBITRATED by inference H-M7 (R0356, ADR-0016 C8), granted where it stands (R0506)");
@@ -893,3 +894,3 @@ static void test_machine_reset_performs_the_historical_sequence(void)
-    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 3u,
-          "...and costs 3 CCK from the odd slot - chip is ARBITRATED (H-3): the "
-          "class followed the DECODE, not the address");
+    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
+          "...and costs 2 CCK from the odd slot too (R0506) - chip is ARBITRATED: the "
+          "class followed the DECODE, not the address, and both classes now cost the same on an open bus");
```

Goldens regenerated:
     tests/machine/frozen/denise_state_hires0.golden   |    36 +-
     tests/machine/frozen/denise_state_hires1.golden   |    48 +-
     tests/machine/frozen/denise_trace_busy.golden     | 61623 ++++++++++----------
     tests/machine/frozen/denise_trace_busyreal.golden | 61623 ++++++++++----------
     tests/machine/frozen/denise_trace_rulez.golden    | 61471 +++++++++----------
     5 files changed, 87565 insertions(+), 97236 deletions(-)
