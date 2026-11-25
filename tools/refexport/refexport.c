/* refexport.c - see refexport.h. R0508. */
#define _POSIX_C_SOURCE 199309L
#include "refexport.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#ifdef RX_NEW_MACHINE
/* R0522 (ADR-0070 D3): the publication fold lives in the shared record unit,
 * which the board's hash image links too; its kind codes are this exporter's
 * rx_event_kind_t, pinned here, the one translation unit that sees both. */
#include "aminds/am_input_record.h"
#ifdef RX_CORES
#include "rx_cores.h"   /* R0541 (ADR-0080; specs/denise_core1_host.md 2.6): refexport_cores - Denise's replay on a host worker thread */
#endif
_Static_assert(AM_INREC_KEY_MAKE    == (unsigned)RX_EV_KEY_MAKE,    "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_KEY_BREAK   == (unsigned)RX_EV_KEY_BREAK,   "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_MOUSE_DX    == (unsigned)RX_EV_MOUSE_DX,    "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_MOUSE_DY    == (unsigned)RX_EV_MOUSE_DY,    "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_MOUSE_BTN   == (unsigned)RX_EV_MOUSE_BTN,   "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_JOY         == (unsigned)RX_EV_JOY,         "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_DISK_INSERT == (unsigned)RX_EV_DISK_INSERT, "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_DISK_EJECT  == (unsigned)RX_EV_DISK_EJECT,  "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_KEY_RESET   == (unsigned)RX_EV_KEY_RESET,   "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_KEY_STATUS  == (unsigned)RX_EV_KEY_STATUS,  "R0522: kind codes equal rx_event_kind_t");
_Static_assert(AM_INREC_PAD_STATUS  == (unsigned)RX_EV_PAD_STATUS,  "R0522: kind codes equal rx_event_kind_t");
#endif

#define RX_FIELD_US 19967u      /* the HAL's own field period for the keyboard tick */
/* [R0565 (ADR-0040 A1, R-KS-FIELD-US): the short field's period, as AM_KS_FIELD_US; kept equal to the HAL's so the Oracle holds.] */

uint64_t rx_fnv1a64(uint64_t h, const void *data, size_t len)
{
    const unsigned char *p = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < len; i++) { h ^= p[i]; h *= 1099511628211ULL; }
    return h;
}

/* ---- a small SHA-256 for the header's identification of ROM and ADF ---- */
static const uint32_t K256[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
#define ROR(x,n) (((x)>>(n))|((x)<<(32-(n))))
static void sha256_block(uint32_t st[8], const unsigned char b[64])
{
    uint32_t w[64], a,bb,c,d,e,f,g,h,t1,t2; int i;
    for (i=0;i<16;i++) {
        w[i]=((uint32_t)b[4*i]<<24)|((uint32_t)b[4*i+1]<<16)|((uint32_t)b[4*i+2]<<8)|b[4*i+3];
    }
    for (i=16;i<64;i++) {
        uint32_t s0=ROR(w[i-15],7)^ROR(w[i-15],18)^(w[i-15]>>3), s1=ROR(w[i-2],17)^ROR(w[i-2],19)^(w[i-2]>>10);
        w[i]=w[i-16]+s0+w[i-7]+s1;
    }
    a=st[0];bb=st[1];c=st[2];d=st[3];e=st[4];f=st[5];g=st[6];h=st[7];
    for (i=0;i<64;i++) {
        t1=h+(ROR(e,6)^ROR(e,11)^ROR(e,25))+((e&f)^(~e&g))+K256[i]+w[i];
        t2=(ROR(a,2)^ROR(a,13)^ROR(a,22))+((a&bb)^(a&c)^(bb&c));
        h=g;g=f;f=e;e=d+t1;d=c;c=bb;bb=a;a=t1+t2;
    }
    st[0]+=a;st[1]+=bb;st[2]+=c;st[3]+=d;st[4]+=e;st[5]+=f;st[6]+=g;st[7]+=h;
}
static void sha256_hex(const unsigned char *data, size_t len, char out[65])
{
    uint32_t st[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    unsigned char blk[64]; size_t i=0; uint64_t bits=(uint64_t)len*8u; int k;
    for (; i+64<=len; i+=64) {
        sha256_block(st, data+i);
    }
    {
        size_t r=len-i; memset(blk,0,64); memcpy(blk,data+i,r); blk[r]=0x80;
        if (r>=56) { sha256_block(st,blk); memset(blk,0,64); }
        for (k=0;k<8;k++) {
            blk[63-k]=(unsigned char)(bits>>(8*k));
        }
        sha256_block(st,blk);
    }
    for (k=0;k<8;k++) {
        sprintf(out+8*k,"%08x",st[k]);
    }
    out[64]=0;
}

/* ---- the run state ---- */
typedef struct {
    am_machine_t      m;
    am_disk_medium_t  medium;      /* the diskette at power-on, if any      */
    am_disk_medium_t  medium2;     /* a diskette inserted by the script     */
    am_disk_medium_t *inserted;    /* R0525 (ADR-0068 A2.D7, R-0069-M2): the buffer the machine holds -
                                    * NULL, &medium or &medium2; a script insert loads ONLY into the other */
#ifdef AM_EXT_DRIVES
    am_disk_medium_t  xmedium[3][2]; /* R0570 (ADR-0091 D8.2): DF1-DF3, each its own pair of buffers and its `inserted`, */
    am_disk_medium_t *xinserted[3];  /* R0525's exclusive-writer rule applied per unit                                   */
#endif
    am_kbd_model_t    kbd;
    am_pointing_model_t ptr;
    uint64_t frame_hash;           /* running over the current field        */
    uint32_t frame_lines;
    uint64_t audio_hash;
    uint32_t audio_samples;
    uint64_t prev_frame_hash;
    uint64_t total_hash;
    uint32_t field;                /* fields completed                      */
    int      field_done;           /* set by on_frame                       */
#ifdef RX_NEW_MACHINE
    uint32_t ev_field;             /* R0555 (ADR-0085 D6.1): the events' field - the watch's FIELD (ADR-0069 D6), not on_frame */
#define RX_EVF(s) ((s)->ev_field)
#else
#define RX_EVF(s) ((s)->field)
#endif
    FILE    *audio;
    FILE    *rows_f;               /* R0513: AMROWS1 stream                 */
#ifdef RX_NEW_MACHINE
    FILE    *barriers_f;           /* R0517: AMBAR1 stream; R0521: AMBAR2   */
    am_line_t line;                /* R0517: the line loop's state          */
    am_line_watch_t watch;         /* R0521 (ADR-0069 D6): the field tick's  */
    int      barrier_groups;       /* R0521 (ADR-0069 D8): 88-byte records   */
#endif
    uint64_t row_hash[320];        /* this field's per-row hashes           */
    uint32_t fault_line_skip;      /* RX_FAULT drop_line: lines skipped     */
    FILE    *out;
    const rx_options_t *opt;
    /* the current field's rows, for the PPM */
    uint16_t rows[314][912];
    uint16_t row_units[314];
} rx_state_t;

static unsigned char g_rom[262144];

/*
 * R0513: DELIBERATELY BROKEN BUILDS of the exporter, selected at compile
 * time with -DRX_FAULT=<n>, applied to the machine's output on its way to
 * the hashes - the faults the Roadmap names, which the Oracle must fail:
 *   1 palette_shift : every colour word +1 on its blue nibble (wraps)
 *   2 drop_line     : line 100 of every field is dropped; the rest move up
 *   3 detune        : the audio stream resampled by 1 % (every 100th sample
 *                     repeated) - a channel that plays 1 % flat
 *   4 early_stage   : field 0's output is skipped, so every later frame
 *                     arrives one field early
 * A production build has RX_FAULT 0. The fault is named in the manifest
 * header so a broken manifest can never pass for a golden one.
 */
#ifndef RX_FAULT
#define RX_FAULT 0
#endif
static void on_line(void *ctx, const am_display_line_t *l)
{
    rx_state_t *s = (rx_state_t *)ctx;
    uint16_t vpos = l->vpos; uint16_t units = l->units; uint16_t tmp[912]; const uint16_t *col = l->colour;
    uint64_t rh;
#ifdef RX_NEW_MACHINE
    if (l->flags & 1u) vpos = 0u;   /* R0528 (ADR-0072 D7, R-0069-STAMP): the Reference stamps the row of a line in which a RESET instruction executed 0 (ADR-0066 D3) */
#endif
#if RX_FAULT == 2
    if (vpos == 100u) { s->fault_line_skip++; return; }
    if (vpos > 100u) vpos = (uint16_t)(vpos - 1u);
#endif
#if RX_FAULT == 1
    { unsigned i, n = units > 912u ? 912u : units; for (i = 0; i < n; i++) tmp[i] = (uint16_t)((l->colour[i] & 0xFF0u) | ((l->colour[i] + 1u) & 0x00Fu)); col = tmp; }
#endif
    (void)tmp;
    rh = RX_FNV_INIT;
    rh = rx_fnv1a64(rh, &vpos, sizeof vpos);
    rh = rx_fnv1a64(rh, &units, sizeof units);
    rh = rx_fnv1a64(rh, col, (size_t)units * sizeof(uint16_t));
    s->frame_hash = rx_fnv1a64(s->frame_hash, &vpos, sizeof vpos);
    s->frame_hash = rx_fnv1a64(s->frame_hash, &units, sizeof units);
    s->frame_hash = rx_fnv1a64(s->frame_hash, col, (size_t)units * sizeof(uint16_t));
    if (s->frame_lines < 320u) s->row_hash[s->frame_lines] = rh;
    s->frame_lines++;
    if (vpos < 314u) { unsigned n = units > 912u ? 912u : units; memcpy(s->rows[vpos], col, n * sizeof(uint16_t)); s->row_units[vpos] = (uint16_t)n; }
}
static void on_frame(void *ctx) { ((rx_state_t *)ctx)->field_done = 1; }
#ifdef RX_NEW_MACHINE
/* R0521 (ADR-0069 D8): AMBAR2 is little-endian, written field by field */
static void rx_le(unsigned char *b, uint64_t v, unsigned n) { unsigned i; for (i = 0; i < n; i++) b[i] = (unsigned char)(v >> (8u * i)); }
static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    rx_state_t *s = (rx_state_t *)ctx;
    if (s->barriers_f) {
        unsigned char b[88]; unsigned n = 24, i;
        rx_le(b, frame, 4); rx_le(b + 4, vpos, 2); rx_le(b + 6, 0u, 2); rx_le(b + 8, line_index, 8); rx_le(b + 16, hash, 8);
        if (s->barrier_groups) { for (i = 0; i < 8u; i++) rx_le(b + 24 + 8u * i, s->line.group_hash[i], 8); n = 88; }
        fwrite(b, 1, n, s->barriers_f);
    }
}
#endif
static void on_sample_raw(void *ctx, int16_t left, int16_t right);
static void on_sample(void *ctx, int16_t left, int16_t right)
{
#if RX_FAULT == 3
    { static unsigned k = 0; if (++k == 100u) { k = 0; on_sample_raw(ctx, left, right); } }
#endif
    on_sample_raw(ctx, left, right);
}
static void on_sample_raw(void *ctx, int16_t left, int16_t right)
{
    rx_state_t *s = (rx_state_t *)ctx; int16_t v[2]; v[0]=left; v[1]=right;
    s->audio_hash = rx_fnv1a64(s->audio_hash, v, sizeof v); s->audio_samples++;
    if (s->audio) { unsigned char b[4] = { (unsigned char)(left & 0xFF), (unsigned char)((uint16_t)left >> 8), (unsigned char)(right & 0xFF), (unsigned char)((uint16_t)right >> 8) }; fwrite(b, 1, 4, s->audio); }
}

static int load_file(const char *path, unsigned char *buf, size_t cap, size_t *got, char sha[65])
{
    FILE *f = fopen(path, "rb"); size_t n;
    if (!f) return -1;
    n = fread(buf, 1, cap, f); fclose(f); *got = n; sha256_hex(buf, n, sha); return 0;
}

/* R0521 (ADR-0069 D9): a strictly numeric argument in [lo, hi] (base 0) */
static int rx_num(const char *c, long lo, long hi, int *out)
{
    char *e; long v = strtol(c, &e, 0);
    if (e == c || *e != 0 || v < lo || v > hi) return 0;
    *out = (int)v; return 1;
}

int rx_parse_event(const char *line, rx_event_t *ev)
{
    char a[16], b[16], c[300]; unsigned fr, ln = 0; int n; const char *p = line; const char *q; int has_line = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == 0 || *p == '\n' || *p == '#') return 0;
    memset(ev, 0, sizeof *ev);
    /* R0521 (ADR-0069 D9, R-0068-EJECT): the frame token's own ":L"; with it the
     * four-token fallback is not tried, so "F:L disk eject" reaches the
     * three-token form (R0508's export_format.md already admits it) */
    for (q = p; *q && *q != ' ' && *q != '\t' && *q != '\n'; q++) if (*q == ':') has_line = 1;
    if (sscanf(p, "%u:%u %15s %15s %299s", &fr, &ln, a, b, c) == 5 || (!has_line && (ln = 0, sscanf(p, "%u %15s %15s %299s", &fr, a, b, c) == 4))) {
        ev->frame = fr; ev->line = (uint16_t)ln;
        if (!strcmp(a, "key") && !strcmp(b, "make"))  { ev->kind = RX_EV_KEY_MAKE;  ev->arg = (int)strtol(c, 0, 16); return 1; }
        if (!strcmp(a, "key") && !strcmp(b, "break")) { ev->kind = RX_EV_KEY_BREAK; ev->arg = (int)strtol(c, 0, 16); return 1; }
        if (!strcmp(a, "mouse") && !strcmp(b, "dx"))  { ev->kind = RX_EV_MOUSE_DX;  ev->arg = atoi(c); return 1; }
        if (!strcmp(a, "mouse") && !strcmp(b, "dy"))  { ev->kind = RX_EV_MOUSE_DY;  ev->arg = atoi(c); return 1; }
        if (!strcmp(a, "mouse") && !strcmp(b, "btn")) { ev->kind = RX_EV_MOUSE_BTN; ev->arg = (int)strtol(c, 0, 0); return 1; }
        if (!strcmp(a, "joy") && !strcmp(b, "sw"))    { ev->kind = RX_EV_JOY;       ev->arg = (int)strtol(c, 0, 0); return 1; }
#ifdef AM_EXT_DRIVES
        /* R0570 (ADR-0091 D8.2): "F[:L] disk insert [dfN] PATH" - an optional unit df0..df3 before the path, DF0 when absent */
        if (!strcmp(a, "disk") && !strcmp(b, "insert") && c[0] == 'd' && c[1] == 'f' && c[2] >= '0' && c[2] <= '3' && c[3] == 0) {
            char pth[300]; const char *r = p; int k;
            for (k = 0; k < 4; k++) { while (*r && *r != ' ' && *r != '\t') r++; while (*r == ' ' || *r == '\t') r++; }   /* past F[:L], disk, insert, dfN */
            if (sscanf(r, "%299s", pth) != 1 || strlen(pth) >= sizeof ev->path) return -1;
            { size_t i_; for (i_ = 0u; pth[i_] != 0; i_++) { ev->path[i_] = pth[i_]; } ev->path[i_] = 0; }   /* strlen < 256, checked above */
            ev->kind = RX_EV_DISK_INSERT; ev->unit = (unsigned)(c[2] - '0'); return 1;
        }
        /* "F[:L] disk eject dfN" */
        if (!strcmp(a, "disk") && !strcmp(b, "eject") && c[0] == 'd' && c[1] == 'f' && c[2] >= '0' && c[2] <= '3' && c[3] == 0) {
            ev->kind = RX_EV_DISK_EJECT; ev->unit = (unsigned)(c[2] - '0'); return 1;
        }
#endif
        if (!strcmp(a, "disk") && !strcmp(b, "insert")) { if (strlen(c) >= sizeof ev->path) return -1; ev->kind = RX_EV_DISK_INSERT; memcpy(ev->path, c, strlen(c) + 1u); return 1; }
        /* R0521 (ADR-0069 D9) */
        if (!strcmp(a, "key") && !strcmp(b, "status")) { ev->kind = RX_EV_KEY_STATUS; return rx_num(c, 0, 1, &ev->arg) ? 1 : -1; }
        if (!strcmp(a, "pad") && !strcmp(b, "status")) { ev->kind = RX_EV_PAD_STATUS; return rx_num(c, 0, 255, &ev->arg) ? 1 : -1; }
        return -1;
    }
    n = sscanf(p, "%u:%u %15s %15s", &fr, &ln, a, b);
    if (n != 4) { ln = 0; n = sscanf(p, "%u %15s %15s", &fr, a, b); if (n != 3) return -1; }
    ev->frame = fr; ev->line = (uint16_t)ln;
    if (!strcmp(a, "disk") && !strcmp(b, "eject")) { ev->kind = RX_EV_DISK_EJECT; return 1; }
    if (!strcmp(a, "key") && !strcmp(b, "reset")) { ev->kind = RX_EV_KEY_RESET; return 1; }   /* R0521 (ADR-0069 D9) */
    return -1;
}

#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D8.2; spec 10.2) - a disk insert or eject on DF1-DF3. Each unit has its own pair of buffers and its own `xinserted`, and
 * R0525's exclusive-writer rule (ADR-0068 A2.D7) applies per unit, in the insert block's order: load into the buffer the unit does not
 * hold, eject, insert that one. A unit not in the machine profile is a script error. The log line names the unit.
 */
static int apply_unit_event(rx_state_t *s, const rx_event_t *ev, FILE *log)
{
    unsigned x = ev->unit - 1u;
    if (ev->unit > (unsigned)s->m.profile->ext_drives) {
        if (log) fprintf(log, "disk %s: df%u is not in the machine profile\n", ev->kind == RX_EV_DISK_EJECT ? "eject" : "insert", ev->unit);
        return -1;
    }
    if (ev->kind == RX_EV_DISK_EJECT) {
        if (am_machine_disk_eject_unit(&s->m, ev->unit) != AM_OK) return -1;
        s->xinserted[x] = NULL;
        return 0;
    }
    {
        size_t got; char sha[65];
        am_disk_medium_t *xspare = (s->xinserted[x] == &s->xmedium[x][1]) ? &s->xmedium[x][0] : &s->xmedium[x][1];
        if (load_file(ev->path, xspare->bytes, sizeof xspare->bytes, &got, sha) != 0 || got != AM_DISK_MEDIUM_BYTES) { if (log) fprintf(log, "disk insert df%u: cannot read %s\n", ev->unit, ev->path); return -1; }
        (void)am_machine_disk_eject_unit(&s->m, ev->unit); s->xinserted[x] = NULL;
        { int r = am_machine_disk_insert_unit(&s->m, ev->unit, xspare) == AM_OK ? 0 : -1; if (r == 0) s->xinserted[x] = xspare;
          if (log) { if (r == 0) fprintf(log, "disk insert df%u %s sha256=%s medium_id=%016llx\n", ev->unit, ev->path, sha, (unsigned long long)am_machine_medium_id_unit(&s->m, ev->unit)); else fprintf(log, "disk insert df%u %s sha256=%s REFUSED\n", ev->unit, ev->path, sha); }
          return r; }
    }
}
#endif

static int apply_event(rx_state_t *s, const rx_event_t *ev, FILE *log)
{
#ifdef AM_EXT_DRIVES
    if ((ev->kind == RX_EV_DISK_INSERT || ev->kind == RX_EV_DISK_EJECT) && ev->unit != 0u) {
        return apply_unit_event(s, ev, log);   /* R0570: DF1-DF3; DF0's events go on as before */
    }
#endif
    switch (ev->kind) {
    case RX_EV_KEY_MAKE:  return am_kbd_post_event(&s->kbd, (am_kbd_event_t){ AM_KBD_EV_MAKE,  (uint8_t)ev->arg }) ? 0 : -1;
    case RX_EV_KEY_BREAK: return am_kbd_post_event(&s->kbd, (am_kbd_event_t){ AM_KBD_EV_BREAK, (uint8_t)ev->arg }) ? 0 : -1;
    case RX_EV_MOUSE_DX:  return am_pointing_post(&s->ptr, (am_pointing_event_t){ AM_PTR_EV_DX, (uint8_t)(int8_t)ev->arg }) ? 0 : -1;
    case RX_EV_MOUSE_DY:  return am_pointing_post(&s->ptr, (am_pointing_event_t){ AM_PTR_EV_DY, (uint8_t)(int8_t)ev->arg }) ? 0 : -1;
    case RX_EV_MOUSE_BTN: return am_pointing_post(&s->ptr, (am_pointing_event_t){ AM_PTR_EV_BTN, (uint8_t)ev->arg }) ? 0 : -1;
    case RX_EV_JOY:       return am_pointing_post(&s->ptr, (am_pointing_event_t){ AM_PTR_EV_SW, (uint8_t)ev->arg }) ? 0 : -1;
    /* R0521 (ADR-0069 D9): the three new kinds */
    case RX_EV_KEY_RESET:  am_kbd_post_reset(&s->kbd); return 0;
    case RX_EV_KEY_STATUS: return am_kbd_post_event(&s->kbd, (am_kbd_event_t){ AM_KBD_EV_STATUS, (uint8_t)ev->arg }) ? 0 : -1;
    case RX_EV_PAD_STATUS: return am_pointing_post(&s->ptr, (am_pointing_event_t){ AM_PTR_EV_DEV_STATUS, (uint8_t)ev->arg }) ? 0 : -1;
    case RX_EV_DISK_EJECT: if (am_machine_disk_eject(&s->m) != AM_OK) return -1; s->inserted = NULL; return 0;
    case RX_EV_DISK_INSERT: {
        size_t got; char sha[65];
        /* R0525 (ADR-0068 A2.D7; R-0069-M2): the load goes ONLY into the buffer the machine does not hold - ADR-0061 D6's
         * exclusive-writer rule, "a driver may write a medium buffer only while no drive holds a pointer to it" - so a
         * refused read (a short file) changes nothing the machine sees, and the eject's run decode lands in the
         * outgoing buffer, never in the freshly loaded one. Then eject, then insert the spare. */
        am_disk_medium_t *spare = (s->inserted == &s->medium2) ? &s->medium : &s->medium2;
        if (load_file(ev->path, spare->bytes, sizeof spare->bytes, &got, sha) != 0 || got != AM_DISK_MEDIUM_BYTES) { if (log) fprintf(log, "disk insert: cannot read %s\n", ev->path); return -1; }
        (void)am_machine_disk_eject(&s->m); s->inserted = NULL;
#ifdef RX_NEW_MACHINE
        /* R0521 (ADR-0069 D8): the log line after the insert, with the medium's
         * identity; a REFUSED insert's line carries none */
        { int r = am_machine_disk_insert(&s->m, spare) == AM_OK ? 0 : -1; if (r == 0) s->inserted = spare;
          if (log) { if (r == 0) fprintf(log, "disk insert %s sha256=%s medium_id=%016llx\n", ev->path, sha, (unsigned long long)am_machine_medium_id(&s->m)); else fprintf(log, "disk insert %s sha256=%s REFUSED\n", ev->path, sha); }
          return r; }
#else
        if (log) fprintf(log, "disk insert %s sha256=%s\n", ev->path, sha);
        { int r = am_machine_disk_insert(&s->m, spare) == AM_OK ? 0 : -1; if (r == 0) s->inserted = spare; return r; }
#endif
        }
    }
    return -1;
}

#ifdef RX_NEW_MACHINE
/*
 * R0521 (ADR-0069 D5) - THE PUBLICATION RECORD: one entry per script event
 * processed at the boundary (applied or REFUSED; a SKIPPED-late event is not
 * applied and not recorded), folded into the line's pub_digest with FNV-1a,
 * each field at a fixed width, and counted in pub_count. The entry: the kind
 * (uint32_t); its named fields - a key code (uint8_t) for make and break, the
 * STATUS code (uint8_t), the pointing kind (uint32_t) and argument (uint8_t)
 * for the five pointing kinds, the new medium's medium_id (uint64_t) for an
 * insert (0 when it was refused or failed: no identity), nothing for a key
 * reset or an eject; then the model entry point's result (uint32_t: 0 applied,
 * 1 refused). The machine hashes and resets the digest at the next call's
 * first barrier.
 * [R0522 (ADR-0070 D3): the layout moved, byte for byte, into the shared
 * record unit's am_inrec_fold (src/hal/am_input_record.c), which the board's
 * record sink folds with too; this function now only builds the record. T7
 * pins the layout: (a) against an independent re-implementation, (b) the
 * AMBAR2 file of a fixed eleven-kind script byte-identical to the one R0521's
 * exporter wrote (releases/R0522_Board_Hash/docs/t7b_reference.txt).]
 */
static void rx_pub_fold(rx_state_t *s, const rx_event_t *ev, int r)
{
    am_input_record_t rec;
    uint64_t id;

    rec.kind = (uint32_t)ev->kind; rec.a = 0u; rec.b = 0u; rec.result = r == 0 ? 0u : 1u;
    switch (ev->kind) {
    case RX_EV_KEY_MAKE: case RX_EV_KEY_BREAK: case RX_EV_KEY_STATUS: rec.a = (uint8_t)ev->arg; break;
    case RX_EV_MOUSE_DX:   rec.a = (uint32_t)AM_PTR_EV_DX;  rec.b = (uint8_t)(int8_t)ev->arg; break;
    case RX_EV_MOUSE_DY:   rec.a = (uint32_t)AM_PTR_EV_DY;  rec.b = (uint8_t)(int8_t)ev->arg; break;
    case RX_EV_MOUSE_BTN:  rec.a = (uint32_t)AM_PTR_EV_BTN; rec.b = (uint8_t)ev->arg; break;
    case RX_EV_JOY:        rec.a = (uint32_t)AM_PTR_EV_SW;  rec.b = (uint8_t)ev->arg; break;
    case RX_EV_PAD_STATUS: rec.a = (uint32_t)AM_PTR_EV_DEV_STATUS; rec.b = (uint8_t)ev->arg; break;
#ifdef AM_EXT_DRIVES
    case RX_EV_DISK_INSERT: id = r == 0 ? am_machine_medium_id_unit(&s->m, ev->unit) : 0u; rec.a = (uint32_t)id; rec.b = (uint32_t)(id >> 32); break;   /* R0570: the unit's medium */
#else
    case RX_EV_DISK_INSERT: id = r == 0 ? am_machine_medium_id(&s->m) : 0u; rec.a = (uint32_t)id; rec.b = (uint32_t)(id >> 32); break;
#endif
    case RX_EV_KEY_RESET: case RX_EV_DISK_EJECT: break;
    }
    s->line.pub_digest = am_inrec_fold(s->line.pub_digest, &rec);
    s->line.pub_count++;
}
#endif

static void write_ppm(const rx_state_t *s, const char *dir, uint32_t field)
{
    char path[1024]; FILE *f; unsigned y, x;
    snprintf(path, sizeof path, "%s/f%06u.ppm", dir, (unsigned)field);
    f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n912 %u\n255\n", (unsigned)s->frame_lines);
    for (y = 0; y < s->frame_lines && y < 314u; y++) for (x = 0; x < 912u; x++) {
        uint16_t c = x < s->row_units[y] ? s->rows[y][x] : 0u; unsigned char rgb[3];
        rgb[0] = (unsigned char)(((c >> 8) & 15u) * 17u); rgb[1] = (unsigned char)(((c >> 4) & 15u) * 17u); rgb[2] = (unsigned char)((c & 15u) * 17u); fwrite(rgb, 1, 3, f); }
    fclose(f);
}

#ifdef RX_NEW_MACHINE
#include "aminds/am_present.h"
/* R0528 (ADR-0072 D1): the new-machine build gives its machine a presentation log, so its sinks run at every step's end,
 * outside the clock; the Reference build (refexport_core, which links aminds_reference) has none. 0.96 MB: static. */
static am_present_log_t g_plog;
#endif
static rx_state_t g_state;   /* the machine is large; keep it off the stack */

int rx_run(const rx_options_t *opt, FILE *out, FILE *log)
{
    rx_state_t *s = &g_state; am_display_sink_t ds; am_audio_sink_t as;
    rx_event_t *events = NULL; unsigned nev = 0, next_ev = 0; char rom_sha[65] = "none", adf_sha[65] = "none"; size_t rom_len = 0, adf_len = 0;
#ifdef AM_EXT_DRIVES
    char xadf_sha[3][65] = { "none", "none", "none" };   /* R0571 (spec 8.1) */
#endif
    struct { char name[64]; uint32_t frame; } stages[RX_MAX_STAGES]; unsigned nst = 0, i;
    uint64_t field_hashes_cap = 0; (void)field_hashes_cap;
    uint64_t *stage_hash = NULL;
    /* R0512: host time per field, accumulated per stage (stage i covers fields [frame_i, frame_{i+1}) ; fields before the first anchor are 'pre') */
    double *st_sum = NULL, *st_max = NULL; uint32_t *st_n = NULL; double pre_sum = 0, pre_max = 0; uint32_t pre_n = 0; struct timespec t_field; double total_host = 0;
#ifdef RX_NEW_MACHINE
    int rx_pending = 0, rx_error = 0;   /* R0520 (ADR-0068 D6): an advance whose barriers have not run; an ERROR break */
    unsigned rx_watch = 0;              /* R0521 (ADR-0069 D6): the watch's bits after the last advance */
#endif
    int rx_field_close = 0;             /* R0521 (ADR-0069 D9): a field closed; /KBRST is checked at this boundary */

    memset(s, 0, sizeof *s); s->opt = opt; s->out = out;
    if (opt->script_path) {
        FILE *f = fopen(opt->script_path, "r"); char line[512];
        if (!f) { if (log) fprintf(log, "script: cannot open %s\n", opt->script_path); return 2; }
        /* R0522 (ADR-0070 D5, Decision (e)): the list grows as needed, in both
         * builds - the silent 4,096-event cap (R0508's RX_MAX_EVENTS, extra
         * lines ignored without notice) is gone; a malformed line stays an
         * error, and so does a list that cannot grow. */
        unsigned cap = 0;
        for (;;) {
            rx_event_t ev; int r;
            if (!fgets(line, sizeof line, f)) break;
            r = rx_parse_event(line, &ev);
            if (r < 0) { if (log) fprintf(log, "script: malformed: %s", line); fclose(f); free(events); return 2; }
            if (r == 0) continue;
            if (nev == cap) {
                unsigned ncap = cap ? cap * 2u : 1024u; rx_event_t *ne = (ncap > cap) ? (rx_event_t *)realloc(events, (size_t)ncap * sizeof *events) : NULL;
                if (!ne) { if (log) fprintf(log, "script: out of memory at event %u\n", nev); fclose(f); free(events); return 2; }
                events = ne; cap = ncap;
            }
            events[nev++] = ev;
        }
        fclose(f);
        /* the script must be in order: the exporter applies, it does not sort */
        for (i = 1; i < nev; i++) if (events[i].frame < events[i-1].frame || (events[i].frame == events[i-1].frame && events[i].line < events[i-1].line)) { if (log) fprintf(log, "script: out of order at event %u\n", i); free(events); return 2; }
    }
    if (opt->stages_path) {
        FILE *f = fopen(opt->stages_path, "r"); char line[256];
        if (!f) { if (log) fprintf(log, "stages: cannot open %s\n", opt->stages_path); free(events); return 2; }
        while (fgets(line, sizeof line, f) && nst < RX_MAX_STAGES) { char nm[64]; unsigned fr; if (line[0] == '#' || line[0] == '\n') continue; if (sscanf(line, "%63s %u", nm, &fr) == 2) { strcpy(stages[nst].name, nm); stages[nst].frame = fr; nst++; } }
        fclose(f); stage_hash = (uint64_t *)calloc(nst ? nst : 1, sizeof *stage_hash);
        st_sum = (double *)calloc(nst ? nst : 1, sizeof *st_sum); st_max = (double *)calloc(nst ? nst : 1, sizeof *st_max); st_n = (uint32_t *)calloc(nst ? nst : 1, sizeof *st_n);
    }

#ifdef AM_EXT_DRIVES
    {   /* R0570 (ADR-0091 D8.1): --machine-profile, default a500_pal */
        const am_machine_profile_t *mp = &am_machine_profile_a500_pal;
        const char *mpn = opt->machine_profile ? opt->machine_profile : "a500_pal";
        if (!strcmp(mpn, "a500_pal")) mp = &am_machine_profile_a500_pal;
        else if (!strcmp(mpn, "a500_pal_df1")) mp = &am_machine_profile_a500_pal_df1;
        else if (!strcmp(mpn, "a500_pal_df1_df2")) mp = &am_machine_profile_a500_pal_df1_df2;
        else if (!strcmp(mpn, "a500_pal_df1_df3")) mp = &am_machine_profile_a500_pal_df1_df3;
        else { if (log) fprintf(log, "machine profile: unknown %s (a500_pal | a500_pal_df1 | a500_pal_df1_df2 | a500_pal_df1_df3)\n", mpn); free(events); return 2; }
        for (i = 0; i < nev; i++) {   /* spec 10.2: a unit not in the profile is a script error */
            if ((events[i].kind == RX_EV_DISK_INSERT || events[i].kind == RX_EV_DISK_EJECT) && events[i].unit > (unsigned)mp->ext_drives) {
                if (log) fprintf(log, "script: event %u names df%u, which the machine profile %s does not have\n", i, events[i].unit, mpn);
                free(events); return 2;
            }
        }
        if (am_machine_init_with_profile(&s->m, mp) != AM_OK) return 3;
    }
#else
    if (am_machine_init(&s->m) != AM_OK) return 3;
#endif
    if (opt->rom_path) { if (load_file(opt->rom_path, g_rom, sizeof g_rom, &rom_len, rom_sha) != 0) { if (log) fprintf(log, "rom: cannot read %s\n", opt->rom_path); return 2; } if (am_memory_load_rom(&s->m.memory, g_rom, (uint32_t)rom_len) != AM_OK) return 3; }
#ifdef RX_NEW_MACHINE
    /* R0517: the barrier's hash per line - AMBAR1: 8-byte magic, then records
     * of (u32 frame, u16 vpos, u16 zero, u64 line_index, u64 hash). [R0521,
     * ADR-0069 D8: AMBAR2, below - the stamp is the closed record's opening
     * (frame, vpos), D6.]
     * R0520 (ADR-0068 D6): attached BEFORE the reset, so the reset's
     * reset-only record is retained and hashed by the first barrier (with no
     * line attached the machine retains no closed record, D1). The reset
     * writes no storage and no medium is in yet, so the hashed write stream
     * gains nothing. Every early return after this detaches first: the taps
     * are process-wide and refuse a second attach. */
    memset(&s->line, 0, sizeof s->line);
    s->line.on_barrier = on_barrier; s->line.on_barrier_ctx = s;
    if (opt->barrier_groups && !opt->barriers_path) { if (log) fprintf(log, "barriers: --barrier-groups needs --barriers\n"); return 2; }
    s->barrier_groups = opt->barrier_groups ? 1 : 0;
    /* R0521 (ADR-0069 D8): AMBAR2 - the magic, then one 24-byte header record
     * (u32 version 1, u32 group count 8, u32 record size 24 or 88, u32 flags
     * bit 0 groups present, u64 reserved 0), so (size - 8) % 24 == 0 holds for
     * the default form */
    if (opt->barriers_path) {
        s->barriers_f = fopen(opt->barriers_path, "wb");
        if (s->barriers_f) {
            unsigned char hd[24];
            rx_le(hd, 1u, 4); rx_le(hd + 4, 8u, 4); rx_le(hd + 8, s->barrier_groups ? 88u : 24u, 4); rx_le(hd + 12, s->barrier_groups ? 1u : 0u, 4); rx_le(hd + 16, 0u, 8);
            fwrite("AMBAR2\0\0", 1, 8, s->barriers_f); fwrite(hd, 1, 24, s->barriers_f);
        }
    }
    if (am_line_attach(&s->m, &s->line) != AM_OK) return 3;
#define RX_DETACH() (void)am_line_detach(&s->m, &s->line)
#else
#define RX_DETACH() ((void)0)
#endif
    if (am_machine_reset(&s->m) != AM_OK) { RX_DETACH(); return 3; }
    if (opt->adf_path) { if (load_file(opt->adf_path, s->medium.bytes, sizeof s->medium.bytes, &adf_len, adf_sha) != 0 || adf_len != AM_DISK_MEDIUM_BYTES) { if (log) fprintf(log, "adf: cannot read %s\n", opt->adf_path); RX_DETACH(); return 2; } if (am_machine_disk_insert(&s->m, &s->medium) != AM_OK) { RX_DETACH(); return 3; } s->inserted = &s->medium; }
#ifdef AM_EXT_DRIVES
    /* R0571 (ADR-0092 D8.5, RATIFIED by Francesco 2026-11-24; spec 8.1): DF1-DF3's power-on diskettes, after DF0's and before the first step,
     * in unit order - the order the board inserts (D5.2); a unit the profile does not have is an argument error */
    for (i = 0; i < 3; i++) {
        size_t xl = 0;
        if (!opt->adf_df[i]) continue;
        if ((unsigned)(i + 1) > (unsigned)s->m.profile->ext_drives) { if (log) fprintf(log, "adf df%u: not in the machine profile\n", (unsigned)(i + 1)); RX_DETACH(); return 2; }
        if (load_file(opt->adf_df[i], s->xmedium[i][0].bytes, sizeof s->xmedium[i][0].bytes, &xl, xadf_sha[i]) != 0 || xl != AM_DISK_MEDIUM_BYTES) { if (log) fprintf(log, "adf df%u: cannot read %s\n", (unsigned)(i + 1), opt->adf_df[i]); RX_DETACH(); return 2; }
        if (am_machine_disk_insert_unit(&s->m, (unsigned)(i + 1), &s->xmedium[i][0]) != AM_OK) { RX_DETACH(); return 3; }
        s->xinserted[i] = &s->xmedium[i][0];
    }
#endif

    am_kbd_model_init(&s->kbd); am_kbd_bind(&s->kbd, &s->m.chipset.cia_a);
    am_pointing_model_init(&s->ptr); am_pointing_bind(&s->ptr, &s->m.chipset, AM_PTR_PORT, AM_SW_PORT);
    ds.on_line = on_line; ds.on_frame = on_frame; ds.ctx = s; (void)am_machine_attach_display_sink(&s->m, &ds);
    as.on_sample = on_sample; as.ctx = s; (void)am_machine_attach_audio_sink(&s->m, &as);
#ifdef RX_NEW_MACHINE
    (void)am_machine_present_start(&s->m, &g_plog);   /* R0528 (ADR-0072 D1): after both sinks are attached */
#endif
#ifdef RX_CORES
    if (rx_cores_start_default(&s->m, log ? log : stderr) != 0) { RX_DETACH(); return 3; }   /* R0541: after present_start (a cores machine is logged) */
#endif
    if (opt->rows_path) { s->rows_f = fopen(opt->rows_path, "wb"); if (s->rows_f) fwrite("AMROWS1\0", 1, 8, s->rows_f); }
#ifndef RX_NEW_MACHINE
    if (opt->barriers_path || opt->barrier_groups) { if (log) fprintf(log, "barriers: only the new-machine exporter (refexport_new) writes them\n"); return 2; }
#endif
    if (opt->audio_path) { s->audio = fopen(opt->audio_path, "wb"); if (!s->audio && log) fprintf(log, "audio: cannot write %s\n", opt->audio_path); }

    fprintf(out, "# aminds refexport v1\n");
    if (RX_FAULT != 0) fprintf(out, "FAULT %d BROKEN BUILD - not golden\n", (int)RX_FAULT);
    fprintf(out, "title %s\n", opt->title ? opt->title : "-");
    fprintf(out, "machine %s\n", opt->machine_commit ? opt->machine_commit : "-");
    fprintf(out, "rom sha256 %s bytes %u\n", rom_sha, (unsigned)rom_len);
    fprintf(out, "adf sha256 %s bytes %u\n", adf_sha, (unsigned)adf_len);
#ifdef AM_EXT_DRIVES
    for (i = 0; i < 3; i++) if (opt->adf_df[i]) fprintf(out, "adf df%u sha256 %s medium_id=%016llx\n", (unsigned)(i + 1), xadf_sha[i], (unsigned long long)am_machine_medium_id_unit(&s->m, (unsigned)(i + 1)));   /* R0571 (spec 8.1) */
#endif
    fprintf(out, "fields %u\n", (unsigned)opt->fields);
    fprintf(out, "hash fnv1a64 over (vpos,units,colour[units]) per line in field order; audio over (left,right) s16 per sample at the tap rate\n");
    fprintf(out, "columns F field frame_hash audio_hash samples lines same_as_previous\n");
    s->frame_hash = RX_FNV_INIT; s->audio_hash = RX_FNV_INIT; s->total_hash = RX_FNV_INIT;
    clock_gettime(CLOCK_MONOTONIC, &t_field);
#ifdef RX_NEW_MACHINE
    am_line_watch_init(&s->watch, &s->m);   /* R0521 (ADR-0069 D6) */
#endif

    while (s->field < opt->fields) {
        /* events due at or before this point of the field */
        while (next_ev < nev && events[next_ev].frame == RX_EVF(s) && events[next_ev].line <= s->m.timing.vpos) {   /* R0555 (ADR-0085 D6.1) */
            int r = apply_event(s, &events[next_ev], log);
#ifdef RX_NEW_MACHINE
            rx_pub_fold(s, &events[next_ev], r);   /* R0521 (ADR-0069 D5): every processed event */
#endif
            fprintf(out, "E %u %u %llu %s%s\n", (unsigned)RX_EVF(s), (unsigned)s->m.timing.vpos, (unsigned long long)s->m.timing.cck, r == 0 ? "applied " : "REFUSED ", events[next_ev].kind == RX_EV_DISK_INSERT ? events[next_ev].path : "");
            next_ev++;
        }
        if (next_ev < nev && events[next_ev].frame < RX_EVF(s)) { fprintf(out, "E %u - - SKIPPED-late\n", (unsigned)events[next_ev].frame); next_ev++; continue; }
        /* R0521 (ADR-0069 D9; ADR-0068 D3's order) - /KBRST at a field-closing
         * boundary: after the tick, the hook and every event of the boundary
         * (the events block and its SKIPPED-late loop above), before the
         * barriers call (new machine) or the next am_machine_step (Reference).
         * The machine reset, then the model reset; on a failed machine reset,
         * an ERROR line, the model reset still, and the run ends. s->field
         * stays monotonic while timing.frame rewinds. */
        if (rx_field_close) {
            rx_field_close = 0;
            if (am_kbd_reset_asserted(&s->kbd)) {
                if (am_machine_reset(&s->m) != AM_OK) {
                    fprintf(out, "ERROR machine reset failed at /KBRST, field %u\n", (unsigned)s->field);
                    am_kbd_model_reset(&s->kbd);
#ifdef RX_NEW_MACHINE
                    rx_error = 1;
#endif
                    break;
                }
                am_kbd_model_reset(&s->kbd);
#ifdef RX_NEW_MACHINE
                am_line_watch_rebase(&s->watch, &s->m);   /* the reset changed the serial (am_machine.h) */
#endif
            }
        }
#ifdef RX_NEW_MACHINE
        /* R0555 (ADR-0085 D6.2): a field end delivered by the /KBRST reset's drain (Denise behind) is read before the next advance, as
         * the serial schedule's F line is read before the reset (ADR-0069 D9's order); on the serial schedule it never fires */
        if (s->field_done) goto rx_read_field;
#endif
#ifdef RX_NEW_MACHINE
        /* R0517: one line per iteration - am_machine_step until the beam has
         * passed the line's last clock. The input predicate above is the
         * same: an event is applied at the first step boundary at or after
         * its line's start, which is the boundary of the line before.
         * R0520 (ADR-0068 D2, D6): the line call in its two phases. The
         * barriers of the PREVIOUS advance run here - after its F block,
         * tick and hook and after the events block above, before this
         * advance - so each barrier (k of them when one step spans k line
         * ends) hashes the image after the input steps; once per advance
         * (rx_pending); the SKIPPED-late `continue` above returns to the
         * events block without them, as before. */
        if (rx_pending) {
            rx_pending = 0;
            /* R0521 (ADR-0069 D5): the models' state, last before the barriers
             * call - after /KBRST, whose model reset clears the keyboard */
            s->line.model_hash = am_pointing_model_hash(&s->ptr, am_kbd_model_hash(&s->kbd, AM_LINE_FNV_INIT));
            if (am_machine_line_barriers(&s->m, &s->line) != AM_OK) { fprintf(out, "ERROR machine line failed at field %u\n", (unsigned)s->field); rx_error = 1; break; }
        }
        if (am_machine_line_advance(&s->m, &s->line) != AM_OK) { fprintf(out, "ERROR machine line failed at field %u\n", (unsigned)s->field); rx_error = 1; break; }
        rx_pending = 1;
        rx_watch = am_line_watch_step(&s->watch, &s->m);   /* R0521 (ADR-0069 D6): FIELD on the bus's wrap counter */
#else
        if (am_machine_step(&s->m) != AM_OK) { fprintf(out, "ERROR machine step failed at field %u\n", (unsigned)s->field); break; }
#endif
#ifdef RX_NEW_MACHINE
rx_read_field:
#endif
        if (s->field_done) {
            int same; char line[256];
            s->field_done = 0;
#if RX_FAULT == 4
            if (s->field == 0u && s->fault_line_skip == 0u) { s->fault_line_skip = 1u; s->frame_hash = RX_FNV_INIT; s->audio_hash = RX_FNV_INIT; s->audio_samples = 0; s->frame_lines = 0; continue; }
#endif
            if (s->rows_f) { uint32_t f = s->field; uint16_t n = (uint16_t)(s->frame_lines > 320u ? 320u : s->frame_lines); fwrite(&f, 4, 1, s->rows_f); fwrite(&n, 2, 1, s->rows_f); fwrite(s->row_hash, 8, n, s->rows_f); }
            same = (s->field > 0 && s->frame_hash == s->prev_frame_hash);
            snprintf(line, sizeof line, "F %u %016llx %016llx %u %u %d\n", (unsigned)s->field, (unsigned long long)s->frame_hash, (unsigned long long)s->audio_hash, (unsigned)s->audio_samples, (unsigned)s->frame_lines, same);
            fputs(line, out); s->total_hash = rx_fnv1a64(s->total_hash, line, strlen(line));
            for (i = 0; i < nst; i++) if (stages[i].frame == s->field) stage_hash[i] = s->frame_hash;
            {   /* R0512: this field's host time goes to the stage whose anchor is the latest at or before it */
                struct timespec now; double us; int si = -1;
                clock_gettime(CLOCK_MONOTONIC, &now);
                us = (double)(now.tv_sec - t_field.tv_sec) * 1e6 + (double)(now.tv_nsec - t_field.tv_nsec) / 1e3; t_field = now; total_host += us;
                for (i = 0; i < nst; i++) if (stages[i].frame <= s->field && (si < 0 || stages[i].frame >= stages[si].frame)) si = (int)i;
                if (si >= 0) { st_sum[si] += us; st_n[si]++; if (us > st_max[si]) st_max[si] = us; } else { pre_sum += us; pre_n++; if (us > pre_max) pre_max = us; }
            }
            if (opt->frames_dir && opt->frames_every && (s->field % opt->frames_every) == 0u) write_ppm(s, opt->frames_dir, s->field);
            s->prev_frame_hash = s->frame_hash; s->frame_hash = RX_FNV_INIT; s->audio_hash = RX_FNV_INIT; s->audio_samples = 0; s->frame_lines = 0; s->field++;
#ifndef RX_NEW_MACHINE
            am_kbd_model_tick(&s->kbd, RX_FIELD_US);   /* the HAL's per-field keyboard tick */
            am_pointing_model_field(&s->ptr);          /* and the pointing model's field hook */
            rx_field_close = 1;                        /* R0521 (ADR-0069 D9): /KBRST is checked before the next step */
#endif
        }
#ifdef RX_NEW_MACHINE
        /* R0521 (ADR-0069 D6): in the new-machine build the tick, the hook and
         * the field-close flag follow the watch's FIELD (the bus's wrap
         * counter), the driver-independent definition of the field; the F
         * line above stays on on_frame (the golden format). On the host the
         * two are the same event except in case (a). */
        if (rx_watch & AM_LINE_WATCH_FIELD) {
            rx_watch = 0;
            s->ev_field++;                             /* R0555 (ADR-0085 D6.1): the events' field */
            am_kbd_model_tick(&s->kbd, RX_FIELD_US);   /* the HAL's per-field keyboard tick */
            am_pointing_model_field(&s->ptr);          /* and the pointing model's field hook */
            rx_field_close = 1;
        }
#endif
    }
#ifdef RX_NEW_MACHINE
    /* R0520 (ADR-0068 D6): the last advance's barriers, unless the loop ended
     * on an ERROR break or ran no advance (rx_pending is 0 then) */
    if (rx_pending && !rx_error) {
        rx_pending = 0;
        s->line.model_hash = am_pointing_model_hash(&s->ptr, am_kbd_model_hash(&s->kbd, AM_LINE_FNV_INIT));   /* R0521 (ADR-0069 D5) */
        if (am_machine_line_barriers(&s->m, &s->line) != AM_OK) fprintf(out, "ERROR machine line failed at field %u\n", (unsigned)s->field);
    }
#endif
    for (i = 0; i < nst; i++) fprintf(out, "S %s %u %016llx\n", stages[i].name, (unsigned)stages[i].frame, (unsigned long long)stage_hash[i]);
    fprintf(out, "END fields %u total %016llx\n", (unsigned)s->field, (unsigned long long)s->total_hash);
    if (opt->profile_path) {
        FILE *pf = fopen(opt->profile_path, "w");
        if (pf) {
            fprintf(pf, "# aminds refexport host profile v1 - host microseconds per field (a PAL field is 20,000 us of Amiga time)\n");
            fprintf(pf, "title %s\nmachine %s\nfields %u\ncolumns P stage first_field fields mean_us max_us ratio_percent\n", opt->title ? opt->title : "-", opt->machine_commit ? opt->machine_commit : "-", (unsigned)s->field);
            if (pre_n) fprintf(pf, "P (before-first-anchor) 0 %u %.0f %.0f %.1f\n", (unsigned)pre_n, pre_sum / pre_n, pre_max, 100.0 * (pre_sum / pre_n) / 20000.0);
            for (i = 0; i < nst; i++) if (st_n[i]) fprintf(pf, "P %s %u %u %.0f %.0f %.1f\n", stages[i].name, (unsigned)stages[i].frame, (unsigned)st_n[i], st_sum[i] / st_n[i], st_max[i], 100.0 * (st_sum[i] / st_n[i]) / 20000.0);
            fprintf(pf, "TOTAL fields %u host_s %.2f amiga_s %.2f ratio_percent %.1f\n", (unsigned)s->field, total_host / 1e6, s->field * 0.02, 100.0 * (total_host / 1e6) / (s->field * 0.02));
            fclose(pf);
        }
    }
    free(st_sum); free(st_max); free(st_n);
    if (s->rows_f) fclose(s->rows_f);
#ifdef RX_NEW_MACHINE
    if (s->barriers_f) fclose(s->barriers_f);
    (void)am_line_detach(&s->m, &s->line);
    fprintf(out, "barriers %llu writes %llu\n", (unsigned long long)s->line.barriers, (unsigned long long)s->line.writes);
#endif
#ifdef AM_EXT_DRIVES
    /* R0570 (ADR-0091 D4.6, D5.3; spec 10.4): the counters' host reader, the end-of-run summary on the log stream - never in the manifest,
     * which must equal refexport_new's byte for byte on the DF0 profile (spec 10.3; R0541's cores counters' precedent) */
    if (log) fprintf(log, "xd: twosel=%u pbon_sel3=%u\n", (unsigned)s->m.bus.twosel, (unsigned)s->m.bus.pbon_sel3);
#endif
    /* R0519 (ADR-0067 R-PA2): detach BEFORE closing the audio file - the new
     * machine's detach delivers any pending sample to the current sink first
     * (ADR-0067 D3 (iii)), which writes to s->audio. */
    (void)am_machine_detach_audio_sink(&s->m); (void)am_machine_detach_display_sink(&s->m);
#ifdef RX_CORES
    {   /* R0541 (ADR-0080 D8.4 site 9): after the detaches (the display's is the drain-sink), the quiesce, then the worker joined; the counters
         * to the log, never to the manifest, which must equal the serial exporter's byte for byte */
        FILE *lg = log ? log : stderr;
        am_status_t cs = am_machine_cores_stop(&s->m);
        fprintf(lg, "cores: stop %d; fqw %llu ww %llu mw %llu (ticks fq %llu wrap %llu merge %llu, longest wait %llu); drains: reset %llu sink %llu; stall %s\n", (int)cs,
                (unsigned long long)s->m.bus.fqw, (unsigned long long)s->m.bus.ww, (unsigned long long)s->m.bus.mw, (unsigned long long)s->m.bus.fqw_t,
                (unsigned long long)s->m.bus.ww_t, (unsigned long long)s->m.bus.mw_t, (unsigned long long)s->m.bus.wait_max,
                (unsigned long long)s->m.bus.wait_n[AM_CORES_W_DRAIN_RESET], (unsigned long long)s->m.bus.wait_n[AM_CORES_W_DRAIN_SINK],
                am_cores_wait_name(s->m.bus.stall.name));
        /* R0555 (ADR-0085 D4.7's trigger, D10.3): the log's counters - inline_drains must be 0 on the acceptance set and Spooky Town (bound 857
         * rows, 3,428 samples); merge entries (one a CLXDAT read) */
        fprintf(lg, "r0555: inline_drains %llu row_peak %u smp_peak %u merge_entries %llu wws %llu\n", (unsigned long long)g_plog.inline_drains,
                (unsigned)g_plog.row_peak, (unsigned)g_plog.smp_peak, (unsigned long long)s->m.bus.wait_n[AM_CORES_W_MERGE],
                (unsigned long long)s->m.bus.wait_spun[AM_CORES_W_WRAP]);
        rx_cores_stop(lg);
        if (cs != AM_OK || rx_cores_clock_failed()) { if (s->audio) fclose(s->audio); free(events); free(stage_hash); return 3; }
    }
#endif
    if (s->audio) { fclose(s->audio); s->audio = NULL; }
    free(events); free(stage_hash);
    return 0;
}
