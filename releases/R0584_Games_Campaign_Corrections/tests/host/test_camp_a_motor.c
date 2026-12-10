/*
 * test_camp_a_motor.c - R0584 A (Crazy Cars II): the motor latch takes the motor ON if MTR* (PB7) was LOW in the pin state of the PREVIOUS event
 * OR is LOW in the new one; OFF only if HIGH in both (ADR-0061 Amendment A4, C-DM11', RATIFIED 2026-12-10, his Q1 "a: ratifico A4
 * (Recommended)"; releases/R0584_Games_Campaign_Corrections/specs/spec.md section A).
 *
 * A real machine through am_machine_init (am_machine_init_with_profile for T-A10), CIA-B DDRB := $FF, PRB written through am_memory_write8 at
 * $BFD100, 8 CCK between writes so each write is its own event; DF0's motor is read from m->drive.motor (DF1's, T-A10, from m->ext[0]).
 * Each case starts from a fresh machine in the power-up posture (prev $8F, motor 0), unless it says otherwise.
 *
 * Expected values are written from A4.2-A4.3's text, never read back from the implementation. T-A1, T-A9, T-A10 and T-A11 are the new
 * behaviour (they FAIL on the base); T-A2..T-A8 are regression guards (they pass on the base and on the new tree; T-A7 and T-A8 exist to kill
 * mutants). T-A10 is built only with AM_EXT_DRIVES (aminds_machine_xd) and never against the Reference.
 */
#include "r0584_common.h"

static void on_via(am_machine_t *m)      /* the standard motor-on: $7F, $77 (low in both) */
{
    prb(m, 0x7Fu);
    prb(m, 0x77u);
}

static void t_a(void)
{
    am_machine_t *m;

    printf("T-A: the motor latch, the OR of the previous and the new MTR*\n");

    m = drive_machine();
    CHECK(m->drive.motor == 0u && m->drive.prev_pins == 0x8Fu, "power-up posture: motor %u, prev_pins $%02X (want 0, $8F)", m->drive.motor, m->drive.prev_pins);
    free(m);

    m = drive_machine(); prb(m, 0x7Fu); prb(m, 0xF3u);
    CHECK(m->drive.motor == 1u, "*** T-A1: $7F then $F3 (Crazy Cars II's pair: MTR* low, then MTR* high with SEL0* low): motor %u, want 1", m->drive.motor);
    free(m);

    m = drive_machine(); on_via(m);
    CHECK(m->drive.motor == 1u, "*** T-A2: $7F, $77 (the standard motor-on): motor %u, want 1", m->drive.motor);
    free(m);

    m = drive_machine(); on_via(m); prb(m, 0xFFu); prb(m, 0xF7u);
    CHECK(m->drive.motor == 0u, "*** T-A3: motor on, then $FF, $F7 (high in both: the standard motor-off): motor %u, want 0", m->drive.motor);
    free(m);

    m = drive_machine(); prb(m, 0xFFu); prb(m, 0xF7u);
    CHECK(m->drive.motor == 0u, "*** T-A4: $FF, $F7 from power-up: motor %u, want 0", m->drive.motor);
    free(m);

    m = drive_machine(); prb(m, 0xFFu); prb(m, 0x77u);
    CHECK(m->drive.motor == 1u, "*** T-A5: $FF, $77 (high before, low after: the existing C-DM11 case): motor %u, want 1", m->drive.motor);
    free(m);

    m = drive_machine(); on_via(m); prb(m, 0xF7u);
    CHECK(m->drive.motor == 1u, "*** T-A6: motor on, then $F7 (MTR* rises, SEL0* unchanged: no falling edge): motor %u, want 1 (the latch is clocked by SEL0*'s falling edge alone)", m->drive.motor);
    free(m);

    m = drive_machine(); prb(m, 0x7Fu); prb(m, 0xFFu); prb(m, 0xF3u);
    CHECK(m->drive.motor == 0u, "*** T-A7: $7F, $FF, $F3 (MTR* low two events ago, high in the event just before): motor %u, want 0 (\"previous\" is ONE event back)", m->drive.motor);
    free(m);

    m = drive_machine(); on_via(m); prb(m, 0xFFu); prb(m, 0xF3u);
    CHECK(m->drive.motor == 0u, "*** T-A8: motor on, $FF (SEL0* rises, no latch), then $F3 (SEL0* falls, MTR* high before and after): motor %u, want 0 (the OR does not hold the motor on)", m->drive.motor);
    free(m);

    m = drive_machine(); prb(m, 0x7Fu); prb(m, 0x7Fu); prb(m, 0xF3u);
    CHECK(m->drive.motor == 1u, "*** T-A9: $7F, $7F, $F3 (a no-edge repeat, then the edge): motor %u, want 1 (prev is the repeated $7F's level)", m->drive.motor);
    free(m);

    m = drive_machine(); prb(m, 0x7Fu);
    wr8(m, CIAB_DDRB_ADDR, 0xFFu); (void)elapse(m, 8u);   /* an event that changes no driven pin: prev_pins is re-stored as it was */
    prb(m, 0xF3u);
    CHECK(m->drive.motor == 1u, "*** T-A11: $7F, DDRB := $FF again (an event, same pins), $F3: motor %u, want 1 (\"previous\" is the level the last event left)", m->drive.motor);
    free(m);

#ifdef AM_EXT_DRIVES
    m = drive_machine_with(&am_machine_profile_a500_pal_df1);
    prb(m, 0x7Fu); prb(m, 0xEFu);   /* MTR* low, then MTR* high with SEL1* (PB4) low */
    CHECK(m->ext[0].motor == 1u && m->drive.motor == 0u, "*** T-A10: DF1 attached, $7F then $EF: DF1 motor %u (want 1), DF0 motor %u (want 0: SEL0* never fell)", m->ext[0].motor, m->drive.motor);
    free(m);
#endif
}

int main(void)
{
    t_a();
    return r0584_finish("test_camp_a_motor");
}
