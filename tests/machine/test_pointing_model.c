/*
 * test_pointing_model.c - the host oracle for the controller-port
 * pointing/switch model (R0471).
 *
 * THIS SUITE IS THE STRUCTURAL DIFFERENCE BETWEEN THIS RELEASE AND THE TWO
 * BEFORE IT. R0469's Gate 1 named a host run that could not exist and its
 * Gate 3 halted; R0470 could offer nothing but structural evidence until
 * Francesco sat at the board, and three sittings were then spent on a
 * diagnostic that had never meant what it said. The model lives in
 * src/machine/ and links into aminds_machine, so everything below actually
 * EXECUTES: the counters, the buttons on all three surfaces, the coherence
 * calls, the reset behaviour and both caps. Only the wiring stays
 * cross-only, and only the wiring needs a structural guard.
 *
 * Read the model's effects off the chipset struct, the way test_ports.c
 * does - there are no const accessors for pot_pin, joy_cnt or joy_pins,
 * which is a fact about this tree that an earlier claim of mine got wrong.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_pointing_model.h"
#include <stdio.h>
#include <string.h>

static int g_fail;

#define CHECK(cond, msg)                                                  \
    do {                                                                  \
        if (cond) {                                                       \
            printf("  [PASS] %s\n", (msg));                               \
        } else {                                                          \
            printf("  [FAIL] %s\n", (msg));                               \
            g_fail = 1;                                                   \
        }                                                                 \
    } while (0)

static am_machine_t        g_m;
static am_pointing_model_t g_p;

static am_chipset_t *fresh(void)
{
    memset(&g_m, 0, sizeof(g_m));
    (void)am_machine_init(&g_m);
    am_pointing_model_init(&g_p);
    am_pointing_bind(&g_p, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    return &g_m.chipset;
}

static void post(am_pointing_ev_kind_t kind, uint8_t arg)
{
    am_pointing_event_t ev;
    ev.kind = kind;
    ev.arg  = arg;
    (void)am_pointing_post(&g_p, ev);
}

/* ------------------------------------------------------------------ */
/* 1. Binding, defaults and the NULL contract                          */
/* ------------------------------------------------------------------ */
static void test_binding(void)
{
    am_pointing_model_t m;
    am_pointing_event_t ev;

    printf("1. binding and the NULL contract:\n");

    am_pointing_model_init(&m);
    CHECK(m.chipset == NULL, "init leaves the model unbound");
    CHECK(m.ptr_port == AM_PTR_PORT && m.sw_port == AM_SW_PORT,
          "init takes the declared port convention: mouse 0 (J12), joystick 1 (J11)");

    ev.kind = AM_PTR_EV_DX;
    ev.arg  = 10u;
    CHECK(!am_pointing_post(&m, ev),
          "an unbound model REFUSES an event rather than dereferencing - the "
          "keyboard driver's own discipline, so a partially wired image loses "
          "input instead of faulting");

    am_pointing_model_init(NULL);
    am_pointing_bind(NULL, NULL, 0u, 0u);
    am_pointing_model_field(NULL);
    CHECK(1, "every entry survives a NULL model");
}

/* ------------------------------------------------------------------ */
/* 2. A still device injects nothing - the no-phase property, half one  */
/* ------------------------------------------------------------------ */
static void test_still_device(void)
{
    am_chipset_t *c = fresh();
    uint8_t before[4];
    int     f;

    printf("2. a still pointing device, presented every field:\n");

    memcpy(before, c->joy_cnt, sizeof(before));
    for (f = 0; f < 50; f++) {
        am_pointing_model_field(&g_p);
    }
    CHECK(memcmp(before, c->joy_cnt, sizeof(before)) == 0,
          "50 fields of re-assertion move NO counter - re-presenting the phase "
          "just read decodes d == 0, which is what makes the idle write safe");
    CHECK(am_pointing_fields(&g_p) == 50u, "and all 50 presentations happened");
    CHECK(am_pointing_steps(&g_p) == 0u, "with no phase steps emitted");
}

/* ------------------------------------------------------------------ */
/* 3. Motion: N counts in, N steps out, both directions, both axes      */
/* ------------------------------------------------------------------ */
static void test_motion(void)
{
    am_chipset_t *c;

    printf("3. motion expands into phase steps:\n");

    c = fresh();
    post(AM_PTR_EV_DX, 20u);
    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == 20u,
          "+20 counts on X advance the horizontal counter by exactly 20");
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 1u] == 0u,
          "and leave the vertical counter alone");
    CHECK(am_pointing_steps(&g_p) == 20u, "20 seam calls, one per phase step");

    c = fresh();
    post(AM_PTR_EV_DX, (uint8_t)(int8_t)-20);
    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == (uint8_t)(0u - 20u),
          "-20 counts step the counter DOWN by 20, wrapping as node0181 says");

    c = fresh();
    post(AM_PTR_EV_DY, 33u);
    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 1u] == 33u,
          "the vertical axis is reached through bits 9:8 of JOY0DAT, not 1:0");

    /* The diagonal: both axes advance, and they do it in ONE call each. */
    c = fresh();
    post(AM_PTR_EV_DX, 15u);
    post(AM_PTR_EV_DY, 15u);
    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == 15u
       && c->joy_cnt[AM_PTR_PORT * 2u + 1u] == 15u,
          "a diagonal advances both counters by 15");
    CHECK(am_pointing_steps(&g_p) == 15u,
          "in 15 seam calls, not 30 - am_chipset_joy_pins takes a PORT and "
          "steps both axes, which is why the budget is per field and not per axis");
}

/* ------------------------------------------------------------------ */
/* 4. The two caps, and the counts that are discarded rather than queued */
/* ------------------------------------------------------------------ */
static void test_caps(void)
{
    am_chipset_t *c = fresh();
    int i;

    printf("4. the per-field cap and the bounded carry:\n");

    /* Four reports of +127 = 508 counts offered; the carry admits 128. */
    for (i = 0; i < 4; i++) {
        post(AM_PTR_EV_DX, 127u);
    }
    CHECK(am_pointing_dropped(&g_p) == (uint32_t)(508 - AM_PTR_PEND_MAX),
          "counts beyond the carry bound are DISCARDED and counted, not queued "
          "- an unbounded accumulator is windup, the defect the sixth blind "
          "Gate 2 found in the firmware's residual");

    am_pointing_model_field(&g_p);
    CHECK(am_pointing_steps(&g_p) == (uint32_t)AM_PTR_STEPS_PER_FIELD,
          "one field emits at most 128 steps per axis - the PAL design point, "
          "128/200/0.019967 = 32.05 in/s, and also the most the guest's own "
          "8-bit counter can present unambiguously between two reads");
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == (uint8_t)AM_PTR_STEPS_PER_FIELD,
          "and the counter advanced by exactly that many");
}

/* ------------------------------------------------------------------ */
/* 5. The buttons, on all three surfaces, with their three polarities   */
/* ------------------------------------------------------------------ */
static void test_buttons(void)
{
    am_chipset_t *c = fresh();

    printf("5. the buttons reach three different surfaces:\n");

    post(AM_PTR_EV_BTN, 0x01u);                  /* left */
    am_pointing_model_field(&g_p);
    CHECK((c->cia_a.port_a_input & 0x40u) == 0u,
          "the LEFT button pulls CIA-A PA6 low - port 0 is bit 6, settled at "
          "Gate 0 on five witnesses against node010C's own prose");
    CHECK((c->cia_a.port_a_input & 0x80u) != 0u,
          "and PA7, the other port's button, stays high");

    post(AM_PTR_EV_BTN, 0x02u);                  /* right only */
    am_pointing_model_field(&g_p);
    CHECK((c->pot_pin & (1u << (AM_PTR_PORT * 2u + 1u))) == 0u,
          "the RIGHT button pulls POT Y (pin 9) low");
    CHECK((c->cia_a.port_a_input & 0x40u) != 0u,
          "and releasing the left button restores PA6 - the pins are a cache "
          "re-presented every field, so a release is never sticky");

    post(AM_PTR_EV_BTN, 0x04u);                  /* middle only */
    am_pointing_model_field(&g_p);
    CHECK((c->pot_pin & (1u << (AM_PTR_PORT * 2u + 0u))) == 0u,
          "the MIDDLE button pulls POT X (pin 5) low");

    post(AM_PTR_EV_BTN, 0xF8u);                  /* reserved bits only */
    am_pointing_model_field(&g_p);
    CHECK(c->pot_pin == 0x0Fu && (c->cia_a.port_a_input & 0xC0u) == 0xC0u,
          "the reserved bits 3-7 are IGNORED on receipt, exactly as the "
          "amendment's forward-compatibility rule requires");
}

/* ------------------------------------------------------------------ */
/* 6. D9's coherence obligation, ENFORCED at the ratification           */
/* ------------------------------------------------------------------ */
static void test_coherence(void)
{
    am_chipset_t *c = fresh();
    uint8_t i = (uint8_t)(AM_PTR_PORT * 2u + 1u);

    printf("6. POTGOR and the pot counters never disagree about a held button:\n");

    post(AM_PTR_EV_BTN, 0x02u);
    am_pointing_model_field(&g_p);
    CHECK((c->pot_pin & (1u << i)) == 0u, "the pin is low (pressed)");
    CHECK((c->pot_open & (1u << i)) == 0u,
          "and the channel is marked as CROSSING, not open - the incoherence "
          "ADR-0033 D9 described and left to the harness is enforced here");
    CHECK(c->pot_target[i] == 0u,
          "with crossing count 0, the convention the ratification adopted (C-PT1)");

    post(AM_PTR_EV_BTN, 0x00u);
    am_pointing_model_field(&g_p);
    CHECK((c->pot_pin & (1u << i)) != 0u && (c->pot_open & (1u << i)) != 0u,
          "releasing restores both views together");
}

/* ------------------------------------------------------------------ */
/* 7. Attach, detach, and a LOST attach                                 */
/* ------------------------------------------------------------------ */
static void test_presence(void)
{
    am_chipset_t *c = fresh();

    printf("7. presence gates nothing, but a detach releases:\n");

    /* No DEV_STATUS has ever arrived - the lost-attach case. */
    post(AM_PTR_EV_BTN, 0x01u);
    am_pointing_model_field(&g_p);
    CHECK((c->cia_a.port_a_input & 0x40u) == 0u,
          "a button works with NO attach ever seen - a lost DEV_STATUS costs "
          "the record, never the input (A1.2(13))");

    post(AM_PTR_EV_DEV_STATUS, 0x00u);           /* pointing, detached */
    am_pointing_model_field(&g_p);
    CHECK((c->cia_a.port_a_input & 0x40u) != 0u,
          "a pointing DETACH releases its held button - an unplugged mouse "
          "cannot strand one");

    /* The switch device's detach is a separate ARG and a separate device. */
    post(AM_PTR_EV_SW, 0x10u);                   /* joystick button 1 */
    am_pointing_model_field(&g_p);
    CHECK((c->cia_a.port_a_input & 0x80u) == 0u, "joystick button 1 pulls PA7 low");
    post(AM_PTR_EV_DEV_STATUS, 0x02u);           /* switch, detached */
    am_pointing_model_field(&g_p);
    CHECK((c->cia_a.port_a_input & 0x80u) != 0u,
          "and ARG 0x02 releases it - the two device classes detach separately, "
          "which is the repair condition C-9 of the fifth blind Gate 2 demanded");
}

/* ------------------------------------------------------------------ */
/* 8. The unpopulated port reads OPEN on all three surfaces             */
/* ------------------------------------------------------------------ */
static void test_empty_port(void)
{
    am_chipset_t *c = fresh();
    int f;

    printf("8. the port with nothing plugged into it:\n");

    for (f = 0; f < 10; f++) {
        am_pointing_model_field(&g_p);
    }
    CHECK(((c->joy_pins >> (AM_SW_PORT * 4u)) & 0x0Fu) == 0x0Fu,
          "its four switch pins read 1 - an open switch (node0183)");
    CHECK((c->pot_pin & 0x0Cu) == 0x0Cu, "its two pot pins are undriven (CC-32)");
    CHECK((c->cia_a.port_a_input & 0x80u) != 0u, "and its fire button reads released");
}

/* ------------------------------------------------------------------ */
/* 9. The model holds NO phase - measured across a machine reset        */
/* ------------------------------------------------------------------ */
static void test_no_phase_held(void)
{
    am_chipset_t *c = fresh();

    printf("9. after a machine reset the model asks the owner:\n");

    post(AM_PTR_EV_DX, 37u);
    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == 37u, "37 counts delivered");

    (void)am_chipset_reset(&g_m.chipset);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == 0u, "the reset zeroes the counter");

    am_pointing_model_field(&g_p);
    CHECK(c->joy_cnt[AM_PTR_PORT * 2u + 0u] == 0u,
          "and the next field injects NOTHING for a still device - the model "
          "reads the phase it finds instead of replaying one it remembered, "
          "which is why no reset notification exists and none is needed");

    /* A held switch direction is the case that is NOT free, and it is bounded. */
    c = fresh();
    post(AM_PTR_EV_SW, 0x01u);                   /* forward held */
    am_pointing_model_field(&g_p);
    (void)am_chipset_reset(&g_m.chipset);
    am_pointing_model_field(&g_p);
    CHECK((c->joy_cnt[AM_SW_PORT * 2u + 1u] & 0xFCu) == 0u
       || c->joy_cnt[AM_SW_PORT * 2u + 1u] == 0xFFu,
          "a HELD direction may inject at most one count after a reset - "
          "bounded at 1/200 inch, once per reset, and invisible to Table 8-3, "
          "which decodes FF00 and 0300 identically. Registered, not engineered away");
}

int main(void)
{
    printf("=== R0471: the controller-port pointing/switch model ===\n");
    test_binding();
    test_still_device();
    test_motion();
    test_caps();
    test_buttons();
    test_coherence();
    test_presence();
    test_empty_port();
    test_no_phase_held();

    if (g_fail == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
    } else {
        printf("\n=== RESULT: FAILURES ===\n");
    }
    return g_fail;
}
