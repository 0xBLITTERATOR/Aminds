/*
 * am_input_record.c - R0522 (ADR-0070 D3, D4): the shared record unit. The
 * contract is in include/aminds/am_input_record.h.
 *
 * Host-compilable; no board header and no libc call (the board image is
 * freestanding and its snprintf covers only what the machine asks for), so
 * the decimal and hexadecimal renderings below are this file's own. No
 * floating point (Manifest v2.1 Sec 17.8; ADR-0070 D9).
 */
#include "aminds/am_input_record.h"
#include "aminds/am_pointing_model.h"

uint64_t am_inrec_fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    size_t i;

    for (i = 0u; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

/* one field at its fixed width, little-endian (R0521 rendering R2; the
 * machine asserts a little-endian host, so these are the bytes the exporter's
 * former rx_pub_fold folded from memory) */
static uint64_t fold_le(uint64_t h, uint64_t v, unsigned width)
{
    unsigned char b[8];
    unsigned i;

    for (i = 0u; i < width; i++) {
        b[i] = (unsigned char)(v >> (8u * i));
    }
    return am_inrec_fnv(h, b, width);
}

uint64_t am_inrec_fold(uint64_t h, const am_input_record_t *r)
{
    h = fold_le(h, r->kind, 4u);
    switch (r->kind) {
    case AM_INREC_KEY_MAKE:
    case AM_INREC_KEY_BREAK:
    case AM_INREC_KEY_STATUS:
        h = fold_le(h, (uint8_t)r->a, 1u);                  /* the code */
        break;
    case AM_INREC_MOUSE_DX:
    case AM_INREC_MOUSE_DY:
    case AM_INREC_MOUSE_BTN:
    case AM_INREC_JOY:
    case AM_INREC_PAD_STATUS:
        h = fold_le(h, r->a, 4u);                           /* the pointing kind */
        h = fold_le(h, (uint8_t)r->b, 1u);                  /* the argument byte */
        break;
    case AM_INREC_DISK_INSERT:
        h = fold_le(h, ((uint64_t)r->b << 32) | r->a, 8u);  /* medium_id, 0 if refused */
        break;
    default:                                                /* key reset, eject: nothing */
        break;
    }
    return fold_le(h, r->result, 4u);
}

/* ---- the renderings ------------------------------------------------- */

typedef struct { char *p; size_t n; size_t at; int bad; } out_t;

static void put_c(out_t *o, char c)
{
    if (o->at + 1u < o->n) {
        o->p[o->at] = c;
    } else {
        o->bad = 1;
    }
    o->at++;
}
static void put_s(out_t *o, const char *s)
{
    while (*s != '\0') {
        put_c(o, *s++);
    }
}
static void put_u(out_t *o, uint64_t v)
{
    char d[20];
    int k = 0;

    do {
        d[k++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    while (k > 0) {
        put_c(o, d[--k]);
    }
}
static void put_x(out_t *o, uint64_t v, unsigned digits)
{
    static const char hex[] = "0123456789abcdef";
    unsigned i;

    for (i = digits; i > 0u; i--) {
        put_c(o, hex[(v >> (4u * (i - 1u))) & 0xFu]);
    }
}
static int finish(out_t *o)
{
    if (o->n == 0u) {
        return -1;
    }
    if (o->bad) {
        o->p[0] = '\0';
        return -1;
    }
    o->p[o->at] = '\0';
    return (int)o->at;
}
static void put_key(out_t *o, uint64_t field, uint16_t line)
{
    put_u(o, field);
    put_c(o, ':');
    put_u(o, line);
}

int am_inrec_in_domain(const am_input_record_t *r)
{
    switch (r->kind) {
    case AM_INREC_KEY_MAKE:
    case AM_INREC_KEY_BREAK:   return r->a <= 0x7Fu && r->b == 0u;
    case AM_INREC_KEY_STATUS:  return r->a <= 1u && r->b == 0u;
    case AM_INREC_KEY_RESET:   return r->a == 0u && r->b == 0u;
    case AM_INREC_MOUSE_DX:    return r->a == (uint32_t)AM_PTR_EV_DX && r->b <= 0xFFu;
    case AM_INREC_MOUSE_DY:    return r->a == (uint32_t)AM_PTR_EV_DY && r->b <= 0xFFu;
    case AM_INREC_MOUSE_BTN:   return r->a == (uint32_t)AM_PTR_EV_BTN && r->b <= 0xFFu;
    case AM_INREC_JOY:         return r->a == (uint32_t)AM_PTR_EV_SW && r->b <= 0xFFu;
    case AM_INREC_PAD_STATUS:  return r->a == (uint32_t)AM_PTR_EV_DEV_STATUS && r->b <= 0xFFu;
    default:                   return 0;   /* the disk kinds and AM_INREC_OTHER: no board producer */
    }
}

int am_inrec_format(char *buf, size_t n, uint64_t field, uint16_t line, const am_input_record_t *r)
{
    out_t o = { buf, n, 0u, 0 };

    put_s(&o, "[BI] ");
    put_key(&o, field, line);
    if (!am_inrec_in_domain(r)) {
        put_s(&o, " unsupported");
        return finish(&o);
    }
    switch (r->kind) {
    case AM_INREC_KEY_MAKE:   put_s(&o, " key make ");   put_x(&o, r->a, 2u); break;
    case AM_INREC_KEY_BREAK:  put_s(&o, " key break ");  put_x(&o, r->a, 2u); break;
    case AM_INREC_KEY_RESET:  put_s(&o, " key reset"); break;
    case AM_INREC_KEY_STATUS: put_s(&o, " key status "); put_u(&o, r->a); break;
    case AM_INREC_MOUSE_DX:
    case AM_INREC_MOUSE_DY: {
        int8_t d = (int8_t)(uint8_t)r->b;   /* the model's int8 two's complement */
        put_s(&o, r->kind == AM_INREC_MOUSE_DX ? " mouse dx " : " mouse dy ");
        if (d < 0) {
            put_c(&o, '-');
            put_u(&o, (uint64_t)(-(int)d));
        } else {
            put_u(&o, (uint64_t)d);
        }
        break;
    }
    case AM_INREC_MOUSE_BTN:  put_s(&o, " mouse btn ");  put_u(&o, r->b); break;
    case AM_INREC_JOY:        put_s(&o, " joy sw ");     put_u(&o, r->b); break;
    default:                  put_s(&o, " pad status "); put_u(&o, r->b); break;   /* AM_INREC_PAD_STATUS */
    }
    return finish(&o);
}

int am_inrec_bk_format(char *buf, size_t n, uint64_t field, uint16_t line)
{
    out_t o = { buf, n, 0u, 0 };

    put_s(&o, "[BK] ");
    put_key(&o, field, line);
    return finish(&o);
}

int am_inrec_bm_format(char *buf, size_t n, uint64_t medium_id, uint32_t insert_us)
{
    out_t o = { buf, n, 0u, 0 };

    put_s(&o, "[BM] medium_id=");
    put_x(&o, medium_id, 16u);
    put_s(&o, " insert_us=");
    put_u(&o, insert_us);
    return finish(&o);
}

#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D8.3, ADR-0070 Amendment A2 D4; spec 7.6): DF1-DF3's power-on line, am_inrec_bm_format's rule with the drive after the tag */
int am_inrec_bm_format_unit(char *buf, size_t n, unsigned unit, uint64_t medium_id, uint32_t insert_us)
{
    out_t o = { buf, n, 0u, 0 };

    put_s(&o, "[BM] df");
    put_u(&o, unit);
    put_s(&o, " medium_id=");
    put_x(&o, medium_id, 16u);
    put_s(&o, " insert_us=");
    put_u(&o, insert_us);
    return finish(&o);
}
#endif
uint64_t am_inrec_bh_fold(uint64_t fold, uint64_t barrier_hash)
{
    return fold_le(fold, barrier_hash, 8u);
}

int am_inrec_bh_format(char *buf, size_t n, const am_bh_t *f)
{
    out_t o = { buf, n, 0u, 0 };
    uint64_t check;

    put_s(&o, "[BH] ");
    put_u(&o, f->index);         put_c(&o, ' ');
    put_u(&o, f->frame);         put_c(&o, ' ');
    put_u(&o, f->first_serial);  put_c(&o, ' ');
    put_u(&o, f->barriers);      put_c(&o, ' ');
    put_u(&o, f->bi_count);      put_c(&o, ' ');
    put_x(&o, f->bi_digest, 16u); put_c(&o, ' ');
    put_u(&o, f->bk_count);      put_c(&o, ' ');
    put_u(&o, f->drops);         put_c(&o, ' ');
    put_x(&o, f->fold, 16u);
    if (o.bad) {
        return finish(&o);
    }
    check = am_inrec_fnv(AM_INREC_FNV_INIT, o.p, o.at);   /* '[' up to the space before check */
    put_c(&o, ' ');
    put_x(&o, check, 16u);
    return finish(&o);
}

uint64_t am_inrec_line_digest(uint64_t h, const char *line)
{
    while (*line != '\0' && *line != '\r' && *line != '\n') {
        h = am_inrec_fnv(h, line, 1u);
        line++;
    }
    return h;
}
