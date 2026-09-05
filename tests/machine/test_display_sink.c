/*
 * test_display_sink.c - R0436 (ADR-0044): the HAL display sink, host side.
 *
 * THE GATE 4 OBSERVABILITY INSTRUMENT (ADR-0044 D5). A host
 * am_display_sink_t records every completed line the bus hands it and
 * proves the model-side path with NO hardware: that what reaches the sink
 * is exactly what am_chipset_display_line published (the sink adds and
 * drops nothing), that the sink is off by default so every prior run is
 * bit-identical, that the borrowed pointers are valid for a copy inside
 * the callback (C-DN8), that on_line precedes on_frame at the field wrap,
 * and that the zero-units startup line is never delivered.
 *
 * The mailbox framebuffer (src/hal/rpi4/) is NOT exercised here: it is
 * Francesco's Bare-Metal Target Validation (ADR-0044 D4). This test is
 * the half that needs no board.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"

static int g_failures = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (cond) { printf("  [PASS] %s\n", (msg)); }                         \
        else { printf("  [FAIL] %s\n", (msg)); g_failures++; }                \
    } while (0)

/* PAL, am_machine_init's own profile: 227 CCK per line, 312 lines. */
#define LINE_CCK  227u
#define LINES     312u
#define FIELD_CCK (LINE_CCK * LINES)

/* ---- The host mock: a recording am_display_sink implementation ---- */

#define CAP_LINES 4096u
#define CAP_SEQ   8192u

typedef struct captured_line {
    uint16_t colour[AM_CHIPSET_DEN_LINE_PERIODS];
    uint8_t  code[AM_CHIPSET_DEN_LINE_PERIODS];
    uint8_t  sprites[AM_CHIPSET_DEN_LINE_PERIODS];
    uint16_t units;
    uint16_t vpos;
} captured_line_t;

typedef struct display_mock {
    captured_line_t lines[CAP_LINES];
    uint32_t line_count;
    uint32_t frame_count;
    char     seq[CAP_SEQ];   /* 'L' per on_line, 'F' per on_frame, in order */
    uint32_t seq_len;
    int      overflow;       /* the recorder ran out of room                */
    int      saw_zero_units; /* any delivered line had units == 0 (must be 0) */
    int      saw_null_line;  /* on_line was ever handed a NULL (must be 0)   */
} display_mock_t;

static void mock_on_line(void *ctx, const am_display_line_t *line)
{
    display_mock_t *m = (display_mock_t *)ctx;
    captured_line_t *c;
    uint16_t u;

    if (m->seq_len < CAP_SEQ) {
        m->seq[m->seq_len++] = 'L';
    }
    if (line == NULL) {
        m->saw_null_line = 1;
        return;
    }
    if (line->units == 0u) {
        m->saw_zero_units = 1;
    }
    if (m->line_count >= CAP_LINES) {
        m->overflow = 1;
        return;
    }
    c = &m->lines[m->line_count];
    u = line->units;
    if (u > AM_CHIPSET_DEN_LINE_PERIODS) {
        u = AM_CHIPSET_DEN_LINE_PERIODS;
    }
    /*
     * THE COPY, MADE INSIDE THE CALLBACK - the C-DN8 window in action.
     * The pointers are valid only until the next line boundary; a real
     * platform copies or consumes here, and so does the mock. After this
     * memcpy the data is the mock's own and outlives the borrow.
     */
    memcpy(c->colour, line->colour, (size_t)u * sizeof(uint16_t));
    memcpy(c->code, line->code, (size_t)u);
    memcpy(c->sprites, line->sprites, (size_t)u);
    c->units = line->units;
    c->vpos = line->vpos;
    m->line_count++;
}

static void mock_on_frame(void *ctx)
{
    display_mock_t *m = (display_mock_t *)ctx;

    m->frame_count++;
    if (m->seq_len < CAP_SEQ) {
        m->seq[m->seq_len++] = 'F';
    }
}

static am_display_sink_t make_sink(display_mock_t *m)
{
    am_display_sink_t s;
    s.on_line = mock_on_line;
    s.on_frame = mock_on_frame;
    s.ctx = m;
    return s;
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static int units_is_valid(uint16_t u)
{
    return u == 904u || u == 908u || u == 912u;
}

/* --------------------------------------------------------------------- */

static void test_off_by_default(void)
{
    am_machine_t m = {0};

    printf("test_off_by_default\n");
    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(m.bus.display == NULL,
          "*** a freshly composed machine has NO display sink - which is why "
          "every suite written before R0436 runs in exactly its old configuration");
    (void)am_machine_reset(&m);
    CHECK(elapse(&m, FIELD_CCK), "it drives a whole field with no sink attached");
    CHECK(m.bus.display == NULL, "and driving it does not attach one");
    (void)am_machine_shutdown(&m);
}

static void test_attach_detach_api(void)
{
    am_machine_t m = {0};
    display_mock_t *mock;
    am_display_sink_t sink;

    printf("test_attach_detach_api\n");
    mock = (display_mock_t *)calloc(1u, sizeof(*mock));
    CHECK(mock != NULL, "the mock allocates (host-only test scaffolding)");
    if (mock == NULL) { return; }
    sink = make_sink(mock);

    CHECK(am_machine_attach_display_sink(NULL, &sink) == AM_ERROR_INVALID_ARGUMENT,
          "attach rejects a NULL machine");
    CHECK(am_machine_attach_display_sink(&m, &sink) == AM_ERROR_NOT_INITIALIZED,
          "attach rejects a machine not yet composed");
    CHECK(am_bus_display_attach(NULL, &sink) == AM_ERROR_INVALID_ARGUMENT,
          "the bus attach rejects a NULL bus");

    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(am_machine_attach_display_sink(&m, &sink) == AM_OK,
          "the sink attaches to a composed machine");
    CHECK(m.bus.display == &sink,
          "*** and it is wired onto the bus - the E3 site forwards to the bus's "
          "own private field");
    CHECK(am_machine_detach_display_sink(&m) == AM_OK, "the sink detaches");
    CHECK(m.bus.display == NULL, "*** detach returns the bus to off-by-default");
    CHECK(am_machine_attach_display_sink(&m, NULL) == AM_OK
              && m.bus.display == NULL,
          "attaching NULL is exactly detach");

    (void)am_machine_shutdown(&m);
    free(mock);
}

static void test_per_line_delivery_and_copy_window(void)
{
    am_machine_t m = {0};
    display_mock_t *mock;
    am_display_sink_t sink;
    am_display_line_t published;
    captured_line_t *last;
    int all_units_valid = 1;
    int vpos_walks = 1;
    uint32_t i;

    printf("test_per_line_delivery_and_copy_window\n");
    mock = (display_mock_t *)calloc(1u, sizeof(*mock));
    if (mock == NULL) { CHECK(0, "mock allocates"); return; }
    sink = make_sink(mock);

    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(am_machine_attach_display_sink(&m, &sink) == AM_OK, "the mock attaches");
    (void)am_machine_reset(&m);

    /* Drive most of one field - enough lines to be a real sample. */
    CHECK(elapse(&m, LINE_CCK * 200u), "it drives 200 lines' worth of colour clocks");

    CHECK(mock->line_count > 0u, "*** the mock received completed lines");
    CHECK(!mock->overflow, "the recorder did not overflow");
    CHECK(!mock->saw_null_line, "on_line was never handed a NULL line");

    for (i = 0u; i < mock->line_count; i++) {
        if (!units_is_valid(mock->lines[i].units)) { all_units_valid = 0; }
    }
    CHECK(all_units_valid,
          "*** every delivered line's length is a historical value (904/908/912)");

    /* The vpos walks 0,1,2,... within the field: no line dropped, none doubled. */
    for (i = 1u; i < mock->line_count; i++) {
        if (mock->lines[i].vpos != (uint16_t)(mock->lines[i - 1u].vpos + 1u)) {
            vpos_walks = 0;
        }
    }
    CHECK(vpos_walks,
          "*** the delivered vpos increments by exactly one per line - the sink "
          "drops nothing and duplicates nothing");
    CHECK(mock->lines[0].vpos == 0u,
          "*** the first delivered line is line 0 - the field's top, in order");

    /*
     * THE BYTE-IDENTITY / COPY-WINDOW PROOF. The machine has stopped on a
     * line; am_chipset_display_line hands back the last completed buffer,
     * which is still current. The mock's last captured line was COPIED
     * inside its on_line callback one line time ago. They must be
     * byte-identical: the sink delivered exactly what Denise published,
     * and the borrowed pointers were valid for the copy (C-DN8).
     */
    memset(&published, 0, sizeof(published));
    CHECK(am_chipset_display_line(&m.chipset, &published) == AM_OK,
          "the accessor hands back the current completed line");
    last = &mock->lines[mock->line_count - 1u];
    CHECK(last->vpos == published.vpos && last->units == published.units,
          "*** the mock's last line matches the accessor's vpos and units");
    CHECK(last->units == published.units
              && memcmp(last->colour, published.colour,
                        (size_t)published.units * sizeof(uint16_t)) == 0,
          "*** the copied COLOUR buffer is byte-identical to what Denise published");
    CHECK(memcmp(last->code, published.code, (size_t)published.units) == 0,
          "*** the copied planar-CODE buffer is byte-identical");
    CHECK(memcmp(last->sprites, published.sprites, (size_t)published.units) == 0,
          "*** the copied SPRITE-presence buffer is byte-identical");

    (void)am_machine_shutdown(&m);
    free(mock);
}

static void test_startup_line_guard(void)
{
    am_machine_t m = {0};
    display_mock_t *mock;
    am_display_sink_t sink;

    printf("test_startup_line_guard\n");
    mock = (display_mock_t *)calloc(1u, sizeof(*mock));
    if (mock == NULL) { CHECK(0, "mock allocates"); return; }
    sink = make_sink(mock);

    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(am_machine_attach_display_sink(&m, &sink) == AM_OK, "the mock attaches");
    (void)am_machine_reset(&m);

    /* Drive across the first several line boundaries, from reset. */
    CHECK(elapse(&m, LINE_CCK * 3u), "it drives the first three lines from reset");
    CHECK(mock->line_count > 0u, "the first lines were delivered");
    CHECK(!mock->saw_zero_units,
          "*** NO zero-units line was ever delivered - the startup line guard "
          "(units > 0, ADR-0044 Gate 3 note 3) suppresses the spurious empty line");

    (void)am_machine_shutdown(&m);
    free(mock);
}

static void test_on_line_before_on_frame_at_wrap(void)
{
    am_machine_t m = {0};
    display_mock_t *mock;
    am_display_sink_t sink;
    int every_frame_follows_a_line = 1;
    uint32_t i;
    uint32_t f_index_last = 0u;
    int found_frame = 0;

    printf("test_on_line_before_on_frame_at_wrap\n");
    mock = (display_mock_t *)calloc(1u, sizeof(*mock));
    if (mock == NULL) { CHECK(0, "mock allocates"); return; }
    sink = make_sink(mock);

    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(am_machine_attach_display_sink(&m, &sink) == AM_OK, "the mock attaches");
    (void)am_machine_reset(&m);

    /* Two-and-a-bit fields, so at least two field wraps are observed. */
    CHECK(elapse(&m, FIELD_CCK * 2u + LINE_CCK * 4u),
          "it drives just over two full fields");

    CHECK(mock->frame_count >= 2u,
          "*** at least two field boundaries were signalled (on_frame fired)");

    /*
     * ORDERING: every 'F' in the sequence log is immediately preceded by
     * an 'L'. That is on_line-before-on_frame at the wrap (ADR-0044 Gate 3
     * note 2): the field's last completed line reaches the sink before the
     * frame boundary is marked, so a single-buffered implementation draws
     * the final line before it presents.
     */
    for (i = 0u; i < mock->seq_len; i++) {
        if (mock->seq[i] == 'F') {
            found_frame = 1;
            f_index_last = i;
            if (i == 0u || mock->seq[i - 1u] != 'L') {
                every_frame_follows_a_line = 0;
            }
        }
    }
    CHECK(found_frame, "the sequence log actually recorded a frame boundary");
    CHECK(every_frame_follows_a_line,
          "*** every on_frame is immediately preceded by an on_line - the last "
          "line of the field is delivered before the frame wrap");
    (void)f_index_last;

    /*
     * The line just before a frame boundary is the field's LAST line: its
     * vpos is the largest of the field (311 for a short PAL field, 312 for
     * a long one). We confirm the last-recorded frame followed a line
     * whose vpos is a plausible field bottom (>= 311), not a mid-field
     * line - a second, independent check that the wrap really is the wrap.
     */
    {
        int wrap_line_is_field_bottom = 1;
        for (i = 0u; i < mock->seq_len; i++) {
            if (mock->seq[i] == 'F') {
                /* count how many 'L' preceded this 'F' to index the line */
                uint32_t l_before = 0u;
                uint32_t j;
                for (j = 0u; j < i; j++) {
                    if (mock->seq[j] == 'L') { l_before++; }
                }
                if (l_before >= 1u && l_before <= mock->line_count) {
                    uint16_t v = mock->lines[l_before - 1u].vpos;
                    if (v < 311u) { wrap_line_is_field_bottom = 0; }
                }
            }
        }
        CHECK(wrap_line_is_field_bottom,
              "*** the line delivered immediately before each frame wrap is a "
              "field-bottom line (vpos >= 311), so the wrap is the true field end");
    }

    (void)am_machine_shutdown(&m);
    free(mock);
}

int main(void)
{
    printf("=== R0436 HAL display sink - host mock (ADR-0044 D5) ===\n");
    test_off_by_default();
    test_attach_detach_api();
    test_per_line_delivery_and_copy_window();
    test_startup_line_guard();
    test_on_line_before_on_frame_at_wrap();

    if (g_failures == 0) {
        printf("\nAll display-sink host checks passed.\n");
        return 0;
    }
    printf("\n%d display-sink host check(s) FAILED.\n", g_failures);
    return 1;
}
