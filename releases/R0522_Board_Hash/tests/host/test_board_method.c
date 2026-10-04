/*
 * test_board_method.c - R0522's method suite (ADR-0070 D9: T3, T4, T6;
 * specs/board_hash.md Sec 5).
 *
 * T3 THE METHOD ON THE HOST. A harness drives the machine as the board's
 *    Kickstart loop does (src/hal/rpi4/guest.c guest_run_kickstart, with
 *    main.c's ks_field/ks_boundary/ks_drain and kbd_input.c's record sink):
 *    am_machine_step and the line watch; at every boundary the key captured
 *    at entry and [BK] by D4's two rules, the input port's boundary with the
 *    record sink (the fold into the line's publications and the [BI] line),
 *    model_hash immediately after it, the barriers, the [BH] lines of the
 *    partitions that closed, the rebase; every 32 steps the drain and the
 *    wait. The buffer, the [BK] rule and the partition are NOT a copy: this
 *    file compiles the board's own src/hal/rpi4/board_hash.c, and supplies
 *    the four uart0 functions it calls (a 4,096-byte transmit ring emptied
 *    one byte per drain call, the real link's rate at the loop's drain
 *    cadence) and its hooks (the wait hook, the re-anchor, a fake clock
 *    advancing one byte-time per wait-hook call). The capture - the bytes
 *    that "left on the wire", banner and status lines included - then goes
 *    through tools/board_compare.sh, the sitting's own tool (extraction, the
 *    vouched script, the exporter's replay of n + 2 fields, the fold, the
 *    E-line check), which must say PASS; and the test replays the same script
 *    with --barrier-groups and requires, barrier by barrier over the compared
 *    fields, the same hash and the same group 7 (the models' hash and the
 *    publication digest).
 *    Run A (Kickstart 1.3 and State of the Art, read in place): a keyboard
 *      STATUS; a type-ahead overflow (twelve makes in one boundary, refused
 *      results); a refusal recovered with BREAKs, a DEV_STATUS and a RESET
 *      (the queue filled to 4,096); the /KBRST that RESET asserts; a burst
 *      that drives the buffer past capacity minus W (three full queues in
 *      three boundaries: the wait runs, the governor's re-anchor with it); an
 *      event at the boundary that closes the last compared field; an event
 *      after the last [BH] (not in the script); status lines between
 *      buffered lines; and a record at EVERY boundary of fields 10-12, across
 *      the /KBRST, whose E lines pin the exporter's s->field to the board's
 *      field count boundary by boundary (ADR-0070 fact 5). (Kickstart closes one line per boundary in these
 *      fields, so the multi-line step is run B's.)
 *    Run B (a synthetic ROM): a nasty blit holding the 68000 for several
 *      lines with an event applied at its boundary, input around it, then one
 *      holding it for 1.85 fields - a step across two field wraps - and its
 *      [BK]: PASS over the fields before it.
 *    Run C (a synthetic ROM): ADR-0069's case (a) - a RESET instruction whose
 *      last grant falls at hpos 226 of a field's last line (searched for, as
 *      R0521's T7 did) - and its [BK]: PASS over the fields before it.
 *    Run D (Run A's ROM and disk, the negative control): the board harness
 *      makes one pointing call that bypasses the port, so the record never
 *      saw it: the tool must answer FAIL at the field whose last barrier
 *      follows it - the comparison is not vacuous.
 * T4 a script of more than 4,096 events replayed (Run A's: the E lines match
 *    every event).
 * T6 a damaged capture - a [BI] line dropped, a [BH] line garbled - reported
 *    as damaged, not divergent, with the fields before it still compared; a
 *    status line interleaved changes nothing; the tool's refusals (a dirty or
 *    mismatched build, the ROM, the ADF); buffered lines never split by
 *    direct prints; the reserve rule (a [BI] line dropped is counted in the
 *    [BH] line's bi_count and drops, a [BH] line is never dropped).
 *
 * Each run is a child process (board_hash.c keeps its state in statics, as
 * the board does). Scratch files go to a mkdtemp directory under /tmp and are
 * removed. ROM and ADFs are read in place; nothing is copied, nothing of their
 * content is printed.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_record.h"
#include "board_hash.h"
#include "uart0.h"
#include "am_build_identity.h"

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

#define FIELD_US 19967u   /* main.c's AM_KS_FIELD_US (= refexport.c's RX_FIELD_US, ADR-0070 D9) */
#define DRAIN_EVERY 32u   /* guest.c */

/* ==== the uart0 seam board_hash.c calls: a transmit ring and a wire ==== */
#define RING 4096u
static char     g_ring[RING];
static uint32_t g_rh, g_rt;
static char    *g_wire; static size_t g_wire_n, g_wire_cap;
static uint32_t g_wire_per_drain = 1u;
static uint32_t g_stalls;
static void wire_put(char c)
{
    if (g_wire_n + 1u >= g_wire_cap) { g_wire_cap = g_wire_cap ? g_wire_cap * 2u : (1u << 20); g_wire = realloc(g_wire, g_wire_cap); if (!g_wire) exit(70); }
    g_wire[g_wire_n++] = c;
}
static void wire_take(uint32_t n) { while (n-- && g_rt != g_rh) wire_put(g_ring[g_rt++ % RING]); }
uint32_t uart0_tx_room(void)  { return RING - (g_rh - g_rt); }
uint32_t uart0_tx_drain(void) { wire_take(g_wire_per_drain); return g_rh - g_rt; }
void     uart0_tx_flush(void) { wire_take(0xFFFFFFFFu); }
void     uart0_putc(char c)
{
    if (g_rh - g_rt >= RING) { g_stalls++; wire_take(1u); }   /* the synchronous stall: lossless */
    g_ring[g_rh++ % RING] = c;
}
static void direct_puts(const char *s)   /* uart0_puts: a direct print */
{
    for (; *s; s++) { if (*s == '\n') uart0_putc('\r'); uart0_putc(*s); }
}

/* ==== the board's hooks ==== */
static uint64_t g_fake_us;
static unsigned long g_wait_calls, g_reprimes;
static void wait_hook(void *ctx) { (void)ctx; g_wait_calls++; g_fake_us += 87u; }   /* one byte-time at 115,200 baud */
static void reprime(void) { g_reprimes++; }
static uint64_t now_us(void *ctx) { (void)ctx; return g_fake_us; }

/* ==== the machine, as guest.c and main.c hold it ==== */
static am_machine_t        g_m;
static am_disk_medium_t    g_med;
static am_kbd_model_t      g_kbd;
static am_pointing_model_t g_ptr;
static am_input_port_t     g_port;
static am_line_t           g_line;
static uint64_t            g_key_f;
static uint16_t            g_key_l;
static unsigned char       g_rom[262144];

typedef struct { uint32_t frame; uint64_t li, hash, g7; } bar_t;
static bar_t   *g_bars; static size_t g_nbars, g_capbars;
static uint64_t g_parts;          /* partitions closed (the [BH] lines due) */
static uint32_t g_pframe; static int g_popen;

static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t li, uint64_t hash)
{
    (void)ctx; (void)vpos;
    bh_barrier(frame, li, hash);   /* guest.c's ks_hash_on_barrier */
    if (g_popen && frame != g_pframe) g_parts++;
    g_popen = 1; g_pframe = frame;
    if (g_nbars == g_capbars) { g_capbars = g_capbars ? g_capbars * 2u : 65536u; g_bars = realloc(g_bars, g_capbars * sizeof *g_bars); if (!g_bars) exit(70); }
    g_bars[g_nbars].frame = frame; g_bars[g_nbars].li = li; g_bars[g_nbars].hash = hash; g_bars[g_nbars].g7 = g_line.group_hash[7]; g_nbars++;
}

/* kbd_input.c's record_sink, with guest_line_terms() = &g_line and
 * guest_boundary_key() = the key captured at entry */
static unsigned long g_records;
static void record_sink(void *ctx, const am_input_record_t *r)
{
    char buf[AM_INREC_LINE_MAX];
    (void)ctx;
    g_line.pub_digest = am_inrec_fold(g_line.pub_digest, r);
    g_line.pub_count++;
    if (am_inrec_format(buf, sizeof buf, g_key_f, g_key_l, r) > 0) bh_append(buf);
    g_records++;
}

static void s_line(void *ctx, const am_display_line_t *l) { (void)ctx; (void)l; }
static void s_frame(void *ctx) { (void)ctx; }
static void s_sample(void *ctx, int16_t a, int16_t b) { (void)ctx; (void)a; (void)b; }

static int read_file(const char *path, unsigned char *buf, size_t cap, size_t *got)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    *got = fread(buf, 1, cap, f); fclose(f);
    return 1;
}
static int write_file(const char *path, const void *p, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    if (fwrite(p, 1, n, f) != n) { fclose(f); return 0; }
    return fclose(f) == 0;
}
static int sha16(const char *path, char out[17])
{
    char cmd[2048]; FILE *p; int ok;
    snprintf(cmd, sizeof cmd, "sha256sum '%s'", path);
    p = popen(cmd, "r"); if (!p) return 0;
    ok = fscanf(p, "%16s", out) == 1; pclose(p);
    return ok;
}

/* ==== the input schedules ==== */
static void push_key(int kind, uint8_t code) { am_kbd_event_t e; e.kind = (am_kbd_ev_kind_t)kind; e.code = code; (void)am_input_port_push_key(&g_port, e); }
static void push_ptr(int kind, uint8_t arg)  { am_pointing_event_t e; e.kind = (am_pointing_ev_kind_t)kind; e.arg = arg; (void)am_input_port_push_pointing(&g_port, e); }

typedef struct {
    int run;                       /* 'A', 'B', 'C' */
    uint64_t last_part;            /* K: [BH] K is the last compared field's */
    /* results */
    unsigned long boundaries, steps, bk, multi_line_events, max_lines, kbrst, two_wrap, case_a;
    unsigned long refused, last_field_event, after_event, bursts, bh_waits, bh_drops;
    uint64_t bh_max, n_last_bh_index;
    unsigned long typeahead_refused, recovery_records, sweep;
} res_t;

static int g_multi_done, g_last_done, g_after_done;
static unsigned long g_after_wait;
static uint64_t g_prev_f; static uint16_t g_prev_l;

/* pushes made right before the port's boundary (as ks_field's poll and the
 * drain's decodes do) - popped at this boundary */
static void schedule(res_t *r, int field_flag)
{
    uint64_t f = g_key_f; uint16_t l = g_key_l; unsigned i;
    int multi = (f == g_prev_f && l >= (uint16_t)(g_prev_l + 2u));
    if (multi && !g_multi_done && f >= 1u && g_parts + 1u < r->last_part) {
        push_key(AM_KBD_EV_MAKE, 0x40); push_key(AM_KBD_EV_BREAK, 0x40); g_multi_done = 1; r->multi_line_events++;
    }
    if (r->run == 'D' && field_flag && f == 6u) {
        /* THE NEGATIVE CONTROL: a model call that bypasses the port - an
         * input the machine received and the record never saw */
        am_pointing_event_t e; e.kind = AM_PTR_EV_SW; e.arg = 0x20; (void)am_pointing_post(&g_ptr, e);
    }
    if (r->run == 'A' || (r->run == 'D' && f < 10u)) {
        if (field_flag && f == 3u) push_key(AM_KBD_EV_STATUS, 1);
        if (field_flag && f == 5u) for (i = 0; i < 12u; i++) push_key(AM_KBD_EV_MAKE, (uint8_t)(0x20 + i));
        if (field_flag && f == 6u) for (i = 0; i < 12u; i++) push_key(AM_KBD_EV_BREAK, (uint8_t)(0x20 + i));
        if (field_flag && f == 7u) push_ptr(AM_PTR_EV_SW, 0x10);
        if (field_flag && f == 8u) { push_ptr(AM_PTR_EV_SW, 0); push_ptr(AM_PTR_EV_BTN, 1); push_ptr(AM_PTR_EV_DY, 0x80); }
        if (field_flag && f == 9u) push_ptr(AM_PTR_EV_BTN, 0);
        if (f == 10u && l >= 100u && r->bursts == 0u) {
            /* the refusal: a MAKE accepted (in `down`), the queue filled to
             * 4,096, then a DEV_STATUS, a RESET, a BTN and a MAKE/BREAK
             * refused - the recovery releases 0x60, BTN 0, SW 0, replays the
             * DEV_STATUS and the RESET; the refused MAKE's BREAK is dropped */
            push_key(AM_KBD_EV_MAKE, 0x60);
            for (i = 1; i < AM_INPUT_PORT_CAP; i++) push_ptr(AM_PTR_EV_DX, (i & 1u) ? 1u : 0xFFu);
            push_ptr(AM_PTR_EV_DEV_STATUS, 3); (void)am_input_port_push_reset(&g_port);
            push_ptr(AM_PTR_EV_BTN, 1); push_key(AM_KBD_EV_MAKE, 0x61); push_key(AM_KBD_EV_BREAK, 0x61);
            r->bursts++;
        } else if (r->bursts >= 1u && r->bursts < 3u) {
            for (i = 0; i < AM_INPUT_PORT_CAP; i++) push_ptr(AM_PTR_EV_DY, (i & 1u) ? 2u : 0xFEu);   /* the burst: two more full queues */
            r->bursts++;
        }
        if (field_flag && (f == 14u || f == 16u)) push_ptr(AM_PTR_EV_SW, (uint8_t)(f == 14u ? 0x04 : 0));
        /* THE BOUNDARY-BY-BOUNDARY SWEEP (ADR-0070 fact 5): a keyboard STATUS
         * (a no-op in the model, a record all the same) at EVERY boundary of
         * fields 10-12, across the /KBRST taken at field 11's close - each
         * one's E line must sit at its key, so the exporter's s->field equals
         * the board's field count at every one of those boundaries */
        if (r->run == 'A' && f >= 10u && f <= 12u && !g_port.recovering && g_port.count < AM_INPUT_PORT_CAP) { push_key(AM_KBD_EV_STATUS, 1); r->sweep++; }
    } else if (r->run == 'B' || r->run == 'C') {
        if (field_flag && f == 1u) { push_key(AM_KBD_EV_STATUS, 1); push_ptr(AM_PTR_EV_SW, 0x01); }
        if (field_flag && f == 2u) { push_key(AM_KBD_EV_MAKE, 0x35); push_ptr(AM_PTR_EV_SW, 0); }
        if (!field_flag && f == 2u && l == 150u) { push_key(AM_KBD_EV_BREAK, 0x35); push_ptr(AM_PTR_EV_DEV_STATUS, 3); }
        if (field_flag && f == 3u) push_ptr(AM_PTR_EV_SW, 0x10);
    }
    /* the boundary that closes the last compared field: its barriers call runs
     * that field's last barrier (the field-closing boundary while partition K
     * is open) */
    if (field_flag && g_parts == r->last_part && !g_last_done) { push_ptr(AM_PTR_EV_SW, 0x02); g_last_done = 1; r->last_field_event++; }
    /* after [BH] K: unvouched, not in the script */
    if (g_parts == r->last_part + 1u && !g_after_done) { push_ptr(AM_PTR_EV_SW, 0x08); g_after_done = 1; r->after_event++; }
}

/* ==== one run: the board's loop ==== */
static int harness(const char *rom_path, const char *adf_path, res_t *r, const char *cap_path, const char *bars_path)
{
    size_t got = 0; am_display_sink_t ds; am_audio_sink_t as; am_line_watch_t watch;
    char line[512], sha[17] = "", bm[AM_INREC_LINE_MAX]; uint64_t mark_cck; unsigned long status_every = 997u;
    unsigned long steps = 0;

    if (!read_file(rom_path, g_rom, sizeof g_rom, &got) || got != sizeof g_rom) return 10;
    if (!sha16(rom_path, sha)) return 11;
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK) return 12;
    if (am_memory_load_rom(&g_m.memory, g_rom, (uint32_t)got) != AM_OK) return 13;
    memset(&g_line, 0, sizeof g_line); g_line.on_barrier = on_barrier;     /* guest.c: the attach between the load and the reset */
    if (am_line_attach(&g_m, &g_line) != AM_OK) return 14;
    if (am_machine_reset(&g_m) != AM_OK) return 15;
    snprintf(line, sizeof line, "\n=== Aminds IMAGE: r0522-hash [layout=default kickstart=yes music=on stages=off disk=joy.adf board-hash=on id=%s] ===\n", AM_BUILD_ID);
    direct_puts(line);
    snprintf(line, sizeof line, "\n=== Aminds R0449 - Kickstart 1.3 cold start === ROM 262144 bytes, sha256 %s... (checked at configure time), reset PC=$%08X\n", sha, (unsigned)g_m.cpu.pc);
    direct_puts(line);
    ds.on_line = s_line; ds.on_frame = s_frame; ds.ctx = NULL; (void)am_machine_attach_display_sink(&g_m, &ds);
    as.on_sample = s_sample; as.ctx = NULL; (void)am_machine_attach_audio_sink(&g_m, &as);
    /* ks_on_start: the power-on insert and its [BM], then the models */
    if (!read_file(adf_path, g_med.bytes, sizeof g_med.bytes, &got) || got != AM_DISK_MEDIUM_BYTES) return 16;
    if (am_machine_disk_insert(&g_m, &g_med) != AM_OK) return 17;
    if (am_inrec_bm_format(bm, sizeof bm, am_machine_medium_id(&g_m), 0u) <= 0) return 18;
    direct_puts(bm); direct_puts("\n");
    am_kbd_model_init(&g_kbd); am_kbd_bind(&g_kbd, &g_m.chipset.cia_a);
    am_input_port_init(&g_port, &g_kbd, NULL);
    am_pointing_model_init(&g_ptr); am_pointing_bind(&g_ptr, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    g_port.ptr = &g_ptr;
    g_port.record = record_sink; g_port.record_ctx = NULL;                 /* kbd_input_bind_record */
    bh_set_hooks(wait_hook, NULL, reprime, now_us, FIELD_US);
    am_line_watch_init(&watch, &g_m);
    mark_cck = g_m.timing.cck;

    for (;;) {
        unsigned b;
        uint64_t f0 = g_m.bus.fields_closed; uint32_t fr0 = g_m.timing.frame;
        if (am_machine_step(&g_m) != AM_OK) return 20;
        steps++;
        if (g_m.timing.frame == fr0 + 1u && g_m.bus.fields_closed == f0) r->case_a++;   /* observed, not used by the loop */
        b = am_line_watch_step(&watch, &g_m);
        if (b & AM_LINE_WATCH_LINE) {
            int field = (b & AM_LINE_WATCH_FIELD) ? 1 : 0; am_status_t st;
            g_key_f = watch.fields; g_key_l = g_m.timing.vpos;                  /* guest.c: the key at entry */
            if (g_key_f > g_prev_f + 1u) r->two_wrap++;
            bh_boundary_key(g_key_f, g_key_l);
            schedule(r, field);
            /* ks_field / ks_boundary */
            st = am_input_port_boundary(&g_port, &g_m, field, field ? FIELD_US : 0u);
            g_line.model_hash = am_pointing_model_hash(&g_ptr, am_kbd_model_hash(&g_kbd, AM_LINE_FNV_INIT));
            if (st != AM_OK) return 21;
            if (am_machine_line_barriers(&g_m, &g_line) != AM_OK) return 22;
            if (g_line.lines_ended > r->max_lines) r->max_lines = g_line.lines_ended;
            bh_barriers_done();
            am_line_watch_rebase(&watch, &g_m);
            g_prev_f = g_key_f; g_prev_l = g_key_l;
            r->boundaries++;
            if ((r->boundaries % status_every) == 0u) {
                snprintf(line, sizeof line, "[R0449 KS] t=%lus frame=%u pc=$%08X ratio=100 max_step_cck=0 tx_stalls=%u bh_waits=0 bh_max=0 bh_drops=0\n",
                         r->boundaries / status_every, (unsigned)g_m.timing.frame, (unsigned)g_m.cpu.pc, (unsigned)g_stalls);
                direct_puts(line);
            }
            if (g_after_done && ++g_after_wait > 5u) break;
            if (r->boundaries > 4000000ul) return 23;
        }
        if (g_m.timing.cck < mark_cck) { am_line_watch_rebase(&watch, &g_m); r->kbrst++; direct_puts("[R0449 KS] MACHINE TIME REWOUND (reset): t= and the status window restart from here; the governor re-anchors on its next field\n"); }
        mark_cck = g_m.timing.cck;        /* guest.c's baseline into machine time (here: every step) */
        if ((steps % DRAIN_EVERY) == 0u) {   /* ks_drain: ... bh_drain, bh_wait, then the ring */
            bh_drain(); bh_wait(); (void)uart0_tx_drain();
        }
    }
    r->steps = steps; r->refused = g_port.refused;
    { uint32_t w, d; uint64_t mx; bh_counters(&w, &mx, &d); r->bh_waits = w; r->bh_max = mx; r->bh_drops = d; }
    bh_flush();                          /* the capture ends with everything the buffer held */
    r->n_last_bh_index = g_parts;
    {   /* the [BK] lines on the wire */
        size_t i; unsigned long bk = 0;
        for (i = 0; i + 5 < g_wire_n; i++) if (g_wire[i] == '[' && !memcmp(g_wire + i, "[BK] ", 5) && (i == 0 || g_wire[i - 1] == '\n')) bk++;
        r->bk = bk;
    }
    if (!write_file(cap_path, g_wire, g_wire_n)) return 30;
    if (!write_file(bars_path, g_bars, g_nbars * sizeof *g_bars)) return 31;
    return 0;
}

static int run_child(const char *rom, const char *adf, res_t *r, const char *cap, const char *bars)
{
    char rp[1024]; pid_t pid; int st = 0; FILE *f;
    snprintf(rp, sizeof rp, "%s.res", cap);
    fflush(stdout);
    pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        int rc = harness(rom, adf, r, cap, bars);
        f = fopen(rp, "wb"); if (f) { fwrite(r, sizeof *r, 1, f); fclose(f); }
        _exit(rc);
    }
    if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st)) return -1;
    f = fopen(rp, "rb"); if (f) { if (fread(r, sizeof *r, 1, f) != 1) memset(r, 0, sizeof *r); fclose(f); }
    remove(rp);
    return WEXITSTATUS(st);
}

/* ==== the tool ==== */
static char g_tmp[512];
static int tool(const char *cap, const char *rom, const char *adf, int allow_dirty, char *out, size_t outn)
{
    char cmd[4096]; FILE *p; size_t k = 0; int st;
    snprintf(cmd, sizeof cmd, "TMPDIR='%s' REFEXPORT_NEW='%s' ORACLE='%s' AMINDS_BOARD_COMPARE_ALLOW_DIRTY=%d bash '%s' '%s' '%s' '%s' 2>&1",
             g_tmp, R0522_REFEXPORT_NEW, R0522_ORACLE, allow_dirty, R0522_TOOL, cap, rom, adf);
    p = popen(cmd, "r"); if (!p) return -1;
    while (k + 1 < outn && fgets(out + k, (int)(outn - k), p)) k += strlen(out + k);
    out[k] = 0;
    st = pclose(p);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static char *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb"); char *b; long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)sz + 1u);
    if (!b || fread(b, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(b); return NULL; }
    fclose(f); b[sz] = 0; *n = (size_t)sz;
    return b;
}

/* The vouched script by the tool's rule, written here independently: the
 * [BI] lines preceding [BH] n-1. Returns its event count. */
static long write_script(const char *cap, unsigned long n, const char *out)
{
    size_t len; char *t = slurp(cap, &len), *s, *e; FILE *o; unsigned long seen = 0; long ev = 0;
    if (!t || n == 0) { free(t); return -1; }
    o = fopen(out, "w"); if (!o) { free(t); return -1; }
    for (s = t; *s; s = e) {
        e = strchr(s, '\n'); if (!e) e = s + strlen(s); else e++;
        if (!strncmp(s, "[BH] ", 5)) { if (seen == n - 1u) break; seen++; }
        else if (!strncmp(s, "[BI] ", 5)) { size_t m = (size_t)(e - s) - 5u; while (m && (s[5 + m - 1] == '\n' || s[5 + m - 1] == '\r')) m--; fprintf(o, "%.*s\n", (int)m, s + 5); ev++; }
    }
    fclose(o); free(t);
    return ev;
}

/* the host replay with groups, against the harness's barriers: hash and
 * group 7 equal at every barrier of the first n partitions */
static unsigned long g_e_checked;
static int compare_groups(const char *rom, const char *adf, const char *script, unsigned long n, const char *bars_path, unsigned long *nb_out, char *why, size_t whyn)
{
    char amb[700], man[700], cmd[4096]; size_t blen, alen; bar_t *b; unsigned char *a; size_t nb, i, na; unsigned long parts = 0; uint32_t pf = 0; int popen_ = 0;
    snprintf(amb, sizeof amb, "%s/groups.ambar", g_tmp); snprintf(man, sizeof man, "%s/groups.manifest", g_tmp);
    snprintf(cmd, sizeof cmd, "'%s' --rom '%s' --adf '%s' --fields %lu --script '%s' --barriers '%s' --barrier-groups --out '%s' 2>/dev/null",
             R0522_REFEXPORT_NEW, rom, adf, n + 4u, script, amb, man);
    if (system(cmd) != 0) { snprintf(why, whyn, "the exporter failed"); return 0; }
    {   /* independently of the tool: every E line at its script event's key, as many */
        size_t ml, sl; char *mt = slurp(man, &ml), *st = slurp(script, &sl), *mp, *sp; unsigned long ne = 0;
        if (!mt || !st) { free(mt); free(st); snprintf(why, whyn, "no manifest or script"); return 0; }
        mp = mt; sp = st;
        for (;;) {
            unsigned mf, mv, sf, sv; char *me;
            mp = strstr(mp, "\nE "); if (!mp) break; mp++;
            if (sscanf(mp, "E %u %u", &mf, &mv) != 2) { snprintf(why, whyn, "an E line without a key: %.40s", mp); free(mt); free(st); return 0; }
            if (!*sp || sscanf(sp, "%u:%u", &sf, &sv) != 2 || sf != mf || sv != mv) { snprintf(why, whyn, "E line %lu at %u:%u, the script's event at %.20s", ne, mf, mv, sp); free(mt); free(st); return 0; }
            me = strchr(sp, '\n'); sp = me ? me + 1 : sp + strlen(sp); ne++;
        }
        if (*sp) { snprintf(why, whyn, "%lu E lines, the script has more", ne); free(mt); free(st); return 0; }
        g_e_checked = ne; free(mt); free(st);
    }
    b = (bar_t *)slurp(bars_path, &blen); a = (unsigned char *)slurp(amb, &alen);
    if (!b || !a || alen < 32u) { free(b); free(a); snprintf(why, whyn, "unreadable streams"); return 0; }
    nb = blen / sizeof *b; na = (alen - 32u) / 88u;
    for (i = 0; i < nb; i++) {
        const unsigned char *r = a + 32u + 88u * i; uint64_t h = 0, g7 = 0, li = 0; uint32_t fr = 0; unsigned k;
        if (popen_ && b[i].frame != pf) { if (++parts >= n) break; }
        popen_ = 1; pf = b[i].frame;
        if (i >= na) { snprintf(why, whyn, "the host run has only %zu barriers", na); free(b); free(a); return 0; }
        for (k = 0; k < 4; k++) fr |= (uint32_t)r[k] << (8 * k);
        for (k = 0; k < 8; k++) { li |= (uint64_t)r[8 + k] << (8 * k); h |= (uint64_t)r[16 + k] << (8 * k); g7 |= (uint64_t)r[24 + 56 + k] << (8 * k); }
        if (fr != b[i].frame || li != b[i].li || h != b[i].hash || g7 != b[i].g7) {
            snprintf(why, whyn, "barrier %zu (field %lu): board frame %u line %llu hash %016llx g7 %016llx, host frame %u line %llu hash %016llx g7 %016llx",
                     i, parts, (unsigned)b[i].frame, (unsigned long long)b[i].li, (unsigned long long)b[i].hash, (unsigned long long)b[i].g7,
                     (unsigned)fr, (unsigned long long)li, (unsigned long long)h, (unsigned long long)g7);
            free(b); free(a); return 0;
        }
    }
    *nb_out = (unsigned long)i;
    free(b); free(a);
    return 1;
}

static unsigned long pass_n(const char *out, unsigned long *stop_field, int *stopped)
{
    const char *p = strstr(out, "PASS over "); unsigned long n = 0;
    *stopped = 0;
    if (!p) return 0;
    n = strtoul(p + 10, NULL, 10);
    p = strstr(p, "stopped at [BK] at field ");
    if (p) { *stopped = 1; *stop_field = strtoul(p + 25, NULL, 10); }
    return n;
}

/* ==== the synthetic ROMs ==== */
typedef struct { unsigned char *r; unsigned at; } asm_t;
static void w16(asm_t *a, uint16_t v) { a->r[a->at] = (unsigned char)(v >> 8); a->r[a->at + 1] = (unsigned char)v; a->at += 2; }
static void w32(asm_t *a, uint32_t v) { w16(a, (uint16_t)(v >> 16)); w16(a, (uint16_t)v); }
#define ROM_BASE 0xFC0000u
static void rom_init(asm_t *a, unsigned char *r)
{
    memset(r, 0, 262144); a->r = r; a->at = 0;
    w32(a, 0x00040000u); w32(a, ROM_BASE + 0x10u);   /* SSP, PC */
    a->at = 0x10;
    w16(a, 0x4FF9); w32(a, 0x00040000u);                       /* lea $40000,a7 */
    w16(a, 0x13FC); w16(a, 0x0003); w32(a, 0x00BFE201u);       /* move.b #3,$BFE201: CIA-A DDRA */
    w16(a, 0x13FC); w16(a, 0x0002); w32(a, 0x00BFE001u);       /* move.b #2,$BFE001: OVL off */
    w16(a, 0x4DF9); w32(a, 0x00DFF000u);                       /* lea $DFF000,a6 */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x009A);            /* INTENA off */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x009C);            /* INTREQ clear */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x0096);            /* DMACON off */
}
static void rom_delay(asm_t *a, uint32_t n)
{
    w16(a, 0x203C); w32(a, n);                                 /* move.l #n,d0 */
    w16(a, 0x5380); w16(a, 0x66FC);                            /* L: subq.l #1,d0 ; bne.s L */
}
static void rom_nasty_blit(asm_t *a, uint16_t bltsize)
{
    w16(a, 0x3D7C); w16(a, 0x8640); w16(a, 0x0096);            /* DMACON: SET BLTPRI DMAEN BLTEN */
    w16(a, 0x3D7C); w16(a, 0x09F0); w16(a, 0x0040);            /* BLTCON0: A -> D */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0042);            /* BLTCON1 */
    w16(a, 0x3D7C); w16(a, 0xFFFF); w16(a, 0x0044);            /* BLTAFWM */
    w16(a, 0x3D7C); w16(a, 0xFFFF); w16(a, 0x0046);            /* BLTALWM */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0064);            /* BLTAMOD */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0066);            /* BLTDMOD */
    w16(a, 0x2D7C); w32(a, 0x00010000u); w16(a, 0x0050);       /* BLTAPT */
    w16(a, 0x2D7C); w32(a, 0x00020000u); w16(a, 0x0054);       /* BLTDPT */
    w16(a, 0x3D7C); w16(a, bltsize); w16(a, 0x0058);           /* BLTSIZE: the blit starts */
    w16(a, 0x33C0); w32(a, 0x00030000u);                       /* move.w d0,$30000: the 68000 waits for the bus */
}
static void rom_park(asm_t *a) { w16(a, 0x60FE); }             /* bra.s * */
static int rom_write(const char *path, const unsigned char *r) { return write_file(path, r, 262144); }

/* the step on which the RESET instruction at `pc` starts: (cck at its start,
 * frame/fields across it). Also the cck of the 4th field wrap. */
static unsigned char g_romc[262144];
static int probe(const char *rom, uint32_t reset_pc, uint64_t *reset_cck, int *case_a, uint64_t *wrap4_cck)
{
    size_t got;
    *reset_cck = 0; *case_a = 0; *wrap4_cck = 0;
    if (!read_file(rom, g_romc, sizeof g_romc, &got)) return 0;
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK || am_memory_load_rom(&g_m.memory, g_romc, (uint32_t)got) != AM_OK || am_machine_reset(&g_m) != AM_OK) return 0;
    while (g_m.timing.frame < 6u) {
        uint64_t f0 = g_m.bus.fields_closed, c0 = g_m.timing.cck; uint32_t fr0 = g_m.timing.frame; uint32_t pc = g_m.cpu.pc;
        if (am_machine_step(&g_m) != AM_OK) return 0;
        if (pc == reset_pc && *reset_cck == 0u) { *reset_cck = c0; if (g_m.timing.frame == fr0 + 1u && g_m.bus.fields_closed == f0) *case_a = 1; }
        if (f0 == 3u && g_m.bus.fields_closed == 4u) *wrap4_cck = g_m.timing.cck;
        if (g_m.bus.fields_closed > 5u) break;
    }
    return 1;
}
/* Run C's ROM: init; delay n; k NOPs; j EXGs; RESET; park */
static uint32_t build_rom_c(unsigned char *r, uint32_t n, unsigned k, unsigned j)
{
    asm_t a; unsigned i; uint32_t pc;
    rom_init(&a, r); rom_delay(&a, n);
    for (i = 0; i < k; i++) w16(&a, 0x4E71);
    for (i = 0; i < j; i++) w16(&a, 0xC141);                   /* exg d0,d1: 3 CCK */
    pc = ROM_BASE + a.at; w16(&a, 0x4E70);                     /* reset */
    rom_park(&a);
    return pc;
}

static int contains(const char *s, const char *p) { return strstr(s, p) != NULL; }

/* ==== T6: the buffer itself ==== */
static int t6_split_and_reserve(char *why, size_t whyn)
{
    /* child: fresh statics */
    unsigned i; char l[128];
    g_wire_per_drain = 3u; g_wire_n = 0; g_rh = g_rt = 0;
    bh_set_hooks(wait_hook, NULL, reprime, now_us, FIELD_US);
    for (i = 0; i < 400u; i++) {
        snprintf(l, sizeof l, "[BI] %u:%u key make %02x", i / 10u, i % 10u + 1u, i & 0x7Fu);
        bh_append(l);
        if (i % 3u == 0u) bh_drain();
        if (i % 17u == 0u) direct_puts("[R0449 KS] LED: CIA-A PA1 pin 0->1 at frame 3 cck 12345\n");
        (void)uart0_tx_drain();
    }
    bh_flush();
    {   /* every line on the wire is whole: a [BI] line of the form above, or the direct line */
        size_t s = 0, e; unsigned bi = 0, direct = 0, bad = 0;
        wire_put(0);
        while (s < g_wire_n - 1u) {
            unsigned a1, a2, a3; char tail[8];
            for (e = s; g_wire[e] && g_wire[e] != '\n'; e++) ;
            g_wire[e] = 0; if (e > s && g_wire[e - 1] == '\r') g_wire[e - 1] = 0;
            if (sscanf(g_wire + s, "[BI] %u:%u key make %2x%7s", &a1, &a2, &a3, tail) == 3 && strlen(g_wire + s) == strlen("[BI] ") + (size_t)snprintf(NULL, 0, "%u:%u key make %02x", a1, a2, a3)) bi++;
            else if (!strcmp(g_wire + s, "[R0449 KS] LED: CIA-A PA1 pin 0->1 at frame 3 cck 12345")) direct++;
            else bad++;
            s = e + 1;
        }
        if (bi != 400u || bad != 0u || direct != 24u) { snprintf(why, whyn, "whole lines: %u [BI] of 400, %u direct of 24, %u split or foreign", bi, direct, bad); return 0; }
    }
    /* the reserve: fill to within 64 KiB of the capacity, then a [BI] is
     * dropped (counted in bi_count and drops), a [BK] and a [BH] are not */
    g_wire_n = 0;
    {
        unsigned long app = 0; char bh[AM_INREC_LINE_MAX];
        while (BH_CAPACITY - bh_fill() >= BH_RESERVE) { snprintf(l, sizeof l, "[BI] 7:%lu joy sw 1", app % 300u + 1u); bh_append(l); app++; }
        bh_append("[BI] 7:301 joy sw 0");                       /* dropped */
        bh_append("[BI] 7:302 joy sw 1");                       /* dropped */
        bh_boundary_key(9u, 5u);                                /* a two-field jump from (7,302)? prev is (0,0): a [BK] */
        bh_barrier(4u, 100u, 0x1111u); bh_barrier(5u, 101u, 0x2222u); bh_barriers_done();
        bh_flush(); wire_put(0);
        {
            char *p = strstr(g_wire, "[BH] "); unsigned long idx, fr, ser, bars, bic, bkc, drops; char bid[17], fold[17], chk[17];
            if (!p || sscanf(p, "[BH] %lu %lu %lu %lu %lu %16s %lu %lu %16s %16s", &idx, &fr, &ser, &bars, &bic, bid, &bkc, &drops, fold, chk) != 10) { snprintf(why, whyn, "no [BH] line after the reserve test"); return 0; }
            (void)bh;
            if (bic != app + 2u + 400u || drops != 2u || bkc != 1u || !strstr(g_wire, "[BK] 9:5") || strstr(g_wire, "7:301") || strstr(g_wire, "7:302")) {
                snprintf(why, whyn, "reserve: bi_count %lu (want %lu), drops %lu (want 2), bk_count %lu (want 1), [BK] written %d, dropped lines absent %d",
                         bic, app + 2u + 400u, drops, bkc, strstr(g_wire, "[BK] 9:5") != NULL, !strstr(g_wire, "7:301") && !strstr(g_wire, "7:302"));
                return 0;
            }
            {   uint32_t w, d; uint64_t mx; bh_counters(&w, &mx, &d);
                if (d != 2u) { snprintf(why, whyn, "bh_drops %u, want 2", (unsigned)d); return 0; } }
        }
    }
    return 1;
}

static int write_text(const char *path, const char *t) { return write_file(path, t, strlen(t)); }

int main(void)
{
    char rom_a[1024], adf_a[1024], adf_bc[1024], cap[700], bars[700], scr[700], romb[700], romc[700], out[8192], why[1024], msg[1024];
    res_t ra, rb, rc; int st; unsigned long n_a = 0, stopf = 0, nb = 0; int stopped = 0;
    static unsigned char rom[262144];

    snprintf(g_tmp, sizeof g_tmp, "/tmp/r0522_method_XXXXXX");
    if (!mkdtemp(g_tmp)) { printf("cannot make a scratch directory\n"); return 1; }
    snprintf(rom_a, sizeof rom_a, "%s", R0522_ROM);
    snprintf(adf_a, sizeof adf_a, "%s/State of the Art (Spaceballs).adf", R0522_FLOPPY_DIR);
    snprintf(adf_bc, sizeof adf_bc, "%s/Wb13_1.adf", R0522_FLOPPY_DIR);
    printf("R0522 test_board_method - T3, T4, T6 (ADR-0070 D9); build %s\n", AM_BUILD_ID);

    /* ---------------- T3 run A ---------------- */
    printf("T3 run A: Kickstart 1.3 and State of the Art, read in place\n");
    memset(&ra, 0, sizeof ra); ra.run = 'A'; ra.last_part = 30u;
    snprintf(cap, sizeof cap, "%s/a.cap", g_tmp); snprintf(bars, sizeof bars, "%s/a.bars", g_tmp);
    st = run_child(rom_a, adf_a, &ra, cap, bars);
    snprintf(msg, sizeof msg, "the harness ran the board's loop (status %d): %lu boundaries, %lu steps, %llu partitions closed", st, ra.boundaries, ra.steps, (unsigned long long)ra.n_last_bh_index);
    CHECK(st == 0, msg);
    printf("       refusals %lu, /KBRST %lu, widest boundary %lu lines, multi-line events %lu, bursts %lu, bh_waits %lu (longest %llu us), bh_drops %lu, [BK] %lu\n",
           ra.refused, ra.kbrst, ra.max_lines, ra.multi_line_events, ra.bursts, ra.bh_waits, (unsigned long long)ra.bh_max, ra.bh_drops, ra.bk);
    CHECK(ra.refused >= 4u, "*** the refusal: the queue filled to 4,096, a DEV_STATUS, a RESET, a BTN and a MAKE refused (the recovery runs at the next boundary)");
    CHECK(ra.kbrst == 1u, "*** the recovered RESET asserted /KBRST, taken at the next field-closing boundary (machine time rewound once)");
    CHECK(ra.bursts == 3u && ra.bh_waits >= 1u && ra.bh_max >= FIELD_US, "*** the burst drove the buffer past capacity minus W: ks_drain waited, for at least a field (the governor's re-anchor ran)");
    CHECK(ra.bh_drops == 0u, "the burst stayed above the reserve: nothing dropped");
    printf("       (Kickstart 1.3 and State of the Art close at most %lu line(s) per boundary in these fields; the multi-line step is run B's)\n", ra.max_lines);
    CHECK(ra.last_field_event == 1u && ra.after_event == 1u, "an event at the boundary that closes the last compared field, and one after its [BH] line");
    CHECK(ra.bk == 0u, "no [BK] in run A");
    st = tool(cap, rom_a, adf_a, 1, out, sizeof out);
    printf("%s", out);
    n_a = pass_n(out, &stopf, &stopped);
    snprintf(msg, sizeof msg, "*** board_compare.sh on run A's capture: PASS over n = %lu fields (the last compared field's closing boundary included), exit %d", n_a, st);
    CHECK(st == 0 && n_a == ra.last_part + 1u && !stopped, msg);
    {
        long ev; snprintf(scr, sizeof scr, "%s/a.script", g_tmp);
        ev = write_script(cap, n_a, scr);
        snprintf(msg, sizeof msg, "*** T4: the vouched script has %ld events (more than 4,096), every one applied at its key (the tool's E-line check)", ev);
        CHECK(ev > 4096 && st == 0, msg);
        {   /* the event after [BH] n-1 is not in the script; the closing-boundary one is */
            size_t len; char *t = slurp(scr, &len);
            CHECK(t && contains(t, " joy sw 2\n") && !contains(t, " joy sw 8\n"), "the script holds the event of the last compared field's closing boundary and not the one after [BH] n-1");
            free(t);
        }
        why[0] = 0;
        CHECK(n_a > 0 && compare_groups(rom_a, adf_a, scr, n_a, bars, &nb, why, sizeof why), "*** the host replay with groups: the same hash and the same group 7 (the models' hash, the publication digest) at every barrier of the compared fields");
        if (why[0]) printf("       %s\n", why); else printf("       %lu barriers compared, %lu E lines each at its event's key\n", nb, g_e_checked);
        snprintf(msg, sizeof msg, "*** ADR-0070 fact 5: the exporter's event key s->field equals the board's field count at every boundary of fields 10-12, across the /KBRST (%lu one-per-boundary records, each applied at its key)", ra.sweep);
        CHECK(ra.sweep > 900u && ra.kbrst == 1u && !why[0] && g_e_checked == (unsigned long)ev, msg);
    }

    /* ---------------- T6 on run A's capture ---------------- */
    printf("T6 damaged captures, refusals, whole lines, the reserve\n");
    {
        size_t len; char *t = slurp(cap, &len); char *bi, *bh, dcap[700]; unsigned long k; int s2;
        snprintf(dcap, sizeof dcap, "%s/d.cap", g_tmp);
        /* (a) a [BI] line dropped in field k */
        bi = t ? strstr(t, "\n[BI] 8:") : NULL;
        if (bi) {
            char *e = strchr(bi + 1, '\n'), *q; unsigned long before = 0;
            FILE *o = fopen(dcap, "wb"); fwrite(t, 1, (size_t)(bi - t), o); fwrite(e, 1, len - (size_t)(e - t), o); fclose(o);
            for (q = t; q < bi; q++) if (!strncmp(q, "\n[BH] ", 6)) before++;
            s2 = tool(dcap, rom_a, adf_a, 1, out, sizeof out); printf("%s", out);
            k = pass_n(out, &stopf, &stopped);
            snprintf(msg, sizeof msg, "*** a dropped [BI] line: DAMAGED at field %lu, the %lu fields before it compared and PASS (exit 3)", before, k);
            CHECK(s2 == 3 && contains(out, "DAMAGED at field ") && k == before && strtoul(strstr(out, "DAMAGED at field ") + 17, NULL, 10) == before, msg);
        } else CHECK(0, "run A's capture has a [BI] line in field 8");
        /* (b) a [BH] line garbled: one hex digit of its fold */
        bh = t ? strstr(t, "\n[BH] 12 ") : NULL;
        if (bh) {
            char *e = strchr(bh + 1, '\n'); char *sp = e; FILE *o;
            while (sp > bh && *sp != ' ') sp--;        /* the space before check */
            sp -= 1;                                     /* the fold's last digit */
            {   char keep = *sp;
                *sp = (keep == '0') ? '1' : '0';
                o = fopen(dcap, "wb"); fwrite(t, 1, len, o); fclose(o);
                *sp = keep; }
            s2 = tool(dcap, rom_a, adf_a, 1, out, sizeof out); printf("%s", out);
            k = pass_n(out, &stopf, &stopped);
            CHECK(s2 == 3 && contains(out, "DAMAGED at field 12") && k == 12u && !contains(out, "FAIL"), "*** a garbled [BH] line: DAMAGED at field 12 (its check), fields 0..11 PASS - not a divergence");
        } else CHECK(0, "run A's capture has [BH] 12");
        /* (c) a status line interleaved between buffered lines */
        bi = t ? strstr(t, "\n[BI] 9:") : NULL;
        if (bi) {
            FILE *o = fopen(dcap, "wb");
            fwrite(t, 1, (size_t)(bi - t) + 1u, o);
            fputs("[R0449 KS] t=10s frame=9 pc=$00FC0F00 ratio=97 max_step_cck=0 tx_stalls=3 bh_waits=1 bh_max=5 bh_drops=0\r\n", o);
            fwrite(bi + 1, 1, len - (size_t)(bi + 1 - t), o); fclose(o);
            s2 = tool(dcap, rom_a, adf_a, 1, out, sizeof out); printf("%s", out);
            CHECK(s2 == 0 && pass_n(out, &stopf, &stopped) == n_a, "*** a status line interleaved: PASS over the same n fields");
        } else CHECK(0, "run A's capture has a [BI] line in field 9");
        /* (c2) receiver noise: NUL bytes INSERTED into a [BH] and a [BI] line
         * (the first board sitting's capture, 2026-10-04: a framing burst put
         * four NULs into [BH] 7333-7335). The board never emits a NUL; the
         * tool drops them as it drops CR, and the <check> still guards every
         * byte it keeps - a NUL that REPLACED a byte is case (b)'s damage. */
        bh = t ? strstr(t, "\n[BH] 12 ") : NULL;
        bi = t ? strstr(t, "\n[BI] 9:") : NULL;
        if (bh && bi && bi < bh) {
            FILE *o = fopen(dcap, "wb");
            size_t a1 = (size_t)(bi - t) + 5u, a2 = (size_t)(bh - t) + 12u;
            fwrite(t, 1, a1, o); fputc(0, o);
            fwrite(t + a1, 1, a2 - a1, o); fputc(0, o); fputc(0, o);
            fwrite(t + a2, 1, len - a2, o); fclose(o);
            s2 = tool(dcap, rom_a, adf_a, 1, out, sizeof out); printf("%s", out);
            CHECK(s2 == 0 && pass_n(out, &stopf, &stopped) == n_a && !contains(out, "DAMAGED"), "*** NUL bytes inserted by the receiver: PASS over the same n fields, no damage");
        } else CHECK(0, "run A's capture has [BI] 9:* before [BH] 12");
        /* (d) the refusals */
        s2 = tool(cap, rom_a, adf_a, 0, out, sizeof out);
        if (contains(AM_BUILD_ID, "-dirty")) CHECK(s2 == 2 && contains(out, "REFUSED: build id") && contains(out, "dirty"), "*** a dirty build is refused without the test's override");
        else CHECK(s2 == 0, "a clean build is accepted without the override");
        if (t) {
            char *id = strstr(t, " id="); FILE *o;
            if (id) { char keep = id[4]; id[4] = (keep == '0') ? '1' : '0'; o = fopen(dcap, "wb"); fwrite(t, 1, len, o); fclose(o); id[4] = keep; }
            s2 = tool(dcap, rom_a, adf_a, 1, out, sizeof out);
            CHECK(id && s2 == 2 && contains(out, "REFUSED: build id"), "*** a capture of another build is refused (build id against refexport_new --version)");
        }
        s2 = tool(cap, rom_a, adf_bc, 1, out, sizeof out);
        CHECK(s2 == 2 && contains(out, "REFUSED: ADF"), "*** another ADF is refused ([BM] medium_id against oracle fnv)");
        snprintf(romb, sizeof romb, "%s/other.rom", g_tmp);
        {   asm_t a; rom_init(&a, rom); rom_park(&a); rom_write(romb, rom); }
        s2 = tool(cap, romb, adf_a, 1, out, sizeof out);
        CHECK(s2 == 2 && contains(out, "REFUSED: ROM"), "*** another ROM is refused (the banner's sha256 prefix)");
        free(t);
    }
    {   /* (e) whole lines and the reserve, on board_hash.c itself, in a child */
        pid_t pid; int ws = 0; char wf[700]; FILE *f;
        snprintf(wf, sizeof wf, "%s/t6.why", g_tmp);
        fflush(stdout);
        pid = fork();
        if (pid == 0) { char w[1024] = ""; int ok = t6_split_and_reserve(w, sizeof w); write_text(wf, w); _exit(ok ? 0 : 1); }
        waitpid(pid, &ws, 0);
        why[0] = 0; f = fopen(wf, "r"); if (f) { if (!fgets(why, sizeof why, f)) why[0] = 0; fclose(f); } remove(wf);
        CHECK(WIFEXITED(ws) && WEXITSTATUS(ws) == 0, "*** buffered lines never split by direct prints (400 lines, a tiny ring, direct lines between drains); the reserve: [BI] lines dropped are counted in the [BH] line's bi_count and drops, a [BK] and the [BH] are written");
        if (why[0]) printf("       %s\n", why);
    }
    remove(cap); remove(bars);

    /* ---------------- T3 run D: the negative control ---------------- */
    printf("T3 run D: the negative control - one pointing call at field 6's closing boundary that bypasses the port\n");
    {
        res_t rd; memset(&rd, 0, sizeof rd); rd.run = 'D'; rd.last_part = 12u;
        snprintf(cap, sizeof cap, "%s/d0.cap", g_tmp); snprintf(bars, sizeof bars, "%s/d0.bars", g_tmp);
        st = run_child(rom_a, adf_a, &rd, cap, bars);
        CHECK(st == 0, "the harness ran with the defect");
        st = tool(cap, rom_a, adf_a, 1, out, sizeof out); printf("%s", out);
        CHECK(st == 1 && contains(out, "FAIL at field 5:") && !contains(out, "PASS"), "*** the tool names the divergence: FAIL at field 5, whose last barrier follows field 6's closing boundary (a blocking defect, ADR-0070 D6)");
        remove(cap); remove(bars);
    }

    /* ---------------- T3 run B: the two-wrap step ---------------- */
    printf("T3 run B: a synthetic ROM - a multi-line nasty blit, then a step across two field wraps\n");
    {
        asm_t a; snprintf(romb, sizeof romb, "%s/b.rom", g_tmp);
        rom_init(&a, rom);
        rom_delay(&a, 14000u);                 /* to field ~1.8 */
        rom_nasty_blit(&a, (uint16_t)((64u << 6) | 32u));   /* 2,048 words: several lines */
        rom_delay(&a, 30000u);                 /* to field ~5.6 */
        rom_nasty_blit(&a, 0x0000u);           /* 1024 x 64 words: about 1.85 fields */
        rom_park(&a);
        rom_write(romb, rom);
        memset(&rb, 0, sizeof rb); rb.run = 'B'; rb.last_part = 9u;
        snprintf(cap, sizeof cap, "%s/b.cap", g_tmp); snprintf(bars, sizeof bars, "%s/b.bars", g_tmp);
        st = run_child(romb, adf_bc, &rb, cap, bars);
        printf("       %lu boundaries, widest boundary %lu lines, two-wrap steps %lu, [BK] %lu, multi-line events %lu\n", rb.boundaries, rb.max_lines, rb.two_wrap, rb.bk, rb.multi_line_events);
        CHECK(st == 0 && rb.two_wrap == 1u && rb.bk == 1u && rb.max_lines > 313u, "*** the long nasty blit held one step across two field wraps (the watch's count jumped by 2) and the board emitted one [BK]");
        CHECK(rb.multi_line_events == 1u, "*** the short nasty blit: a step spanning several lines, an event at its boundary");
        st = tool(cap, romb, adf_bc, 1, out, sizeof out); printf("%s", out);
        n_a = pass_n(out, &stopf, &stopped);
        snprintf(msg, sizeof msg, "*** board_compare.sh: PASS over the %lu fields before the [BK], comparison stopped at [BK] at field %lu", n_a, stopf);
        CHECK(st == 0 && stopped && n_a >= 4u, msg);
        snprintf(scr, sizeof scr, "%s/b.script", g_tmp);
        why[0] = 0;
        CHECK(write_script(cap, n_a, scr) > 0 && compare_groups(romb, adf_bc, scr, n_a, bars, &nb, why, sizeof why), "the same hash and group 7 at every barrier before the [BK]");
        if (why[0]) printf("       %s\n", why);
        remove(cap); remove(bars);
    }

    /* ---------------- T3 run C: case (a) ---------------- */
    printf("T3 run C: a synthetic ROM - ADR-0069's case (a) and its [BK]\n");
    {
        uint64_t c0 = 0, c1 = 0, w4 = 0, w4b; int ca = 0, found = 0; uint32_t pc, n0 = 20000u, n; unsigned k = 0, j = 0;
        snprintf(romc, sizeof romc, "%s/c.rom", g_tmp);
        pc = build_rom_c(rom, n0, 0, 0); rom_write(romc, rom); probe(romc, pc, &c0, &ca, &w4);
        pc = build_rom_c(rom, n0 + 100u, 0, 0); rom_write(romc, rom); probe(romc, pc, &c1, &ca, &w4b);
        if (c1 > c0 && w4 > 0u) {
            uint64_t slope = (c1 - c0) / 100u;    /* CCK per delay iteration */
            uint64_t target = w4 - 160u;          /* start the search 160 CCK before the 4th wrap */
            n = n0 + (uint32_t)((target - c0) / slope);
            printf("       probe: %llu CCK per delay iteration, the 4th field wrap at cck %llu\n", (unsigned long long)slope, (unsigned long long)w4);
            for (k = 0; k < 110u && !found; k++) for (j = 0; j < 2u && !found; j++) {
                uint64_t rc0;
                pc = build_rom_c(rom, n, k, j); rom_write(romc, rom);
                if (probe(romc, pc, &rc0, &ca, &w4b) && ca) found = 1;
            }
            k--; j--;
        }
        snprintf(msg, sizeof msg, "case (a) built from ROM code: a delay, %u NOP and %u EXG, then the RESET instruction - timing.frame advanced across it and fields_closed did not", k, j);
        CHECK(found, msg);
        if (found) {
            memset(&rc, 0, sizeof rc); rc.run = 'C'; rc.last_part = 6u;
            snprintf(cap, sizeof cap, "%s/c.cap", g_tmp); snprintf(bars, sizeof bars, "%s/c.bars", g_tmp);
            st = run_child(romc, adf_bc, &rc, cap, bars);
            printf("       %lu boundaries, case (a) steps %lu, [BK] %lu\n", rc.boundaries, rc.case_a, rc.bk);
            CHECK(st == 0 && rc.case_a == 1u && rc.bk == 1u, "*** the board loop met case (a): a key rewound within the field and one [BK] was emitted");
            st = tool(cap, romc, adf_bc, 1, out, sizeof out); printf("%s", out);
            n_a = pass_n(out, &stopf, &stopped);
            snprintf(msg, sizeof msg, "*** board_compare.sh: PASS over the %lu fields before the case (a) [BK], comparison stopped at [BK] at field %lu", n_a, stopf);
            CHECK(st == 0 && stopped && n_a == 3u, msg);
            snprintf(scr, sizeof scr, "%s/c.script", g_tmp);
            why[0] = 0;
            CHECK(write_script(cap, n_a, scr) > 0 && compare_groups(romc, adf_bc, scr, n_a, bars, &nb, why, sizeof why), "the same hash and group 7 at every barrier before the [BK]");
            if (why[0]) printf("       %s\n", why);
            remove(cap); remove(bars);
        }
    }

    {   char cmd[700]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", g_tmp); if (system(cmd) != 0) printf("  (scratch %s not removed)\n", g_tmp); }
    printf("test_board_method: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
