/*
 * am_xd_config.c - R0571 (ADR-0092 D2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; specs/external_drives_board.txt
 * 2.3-2.6): the parser of /aminds/drives.txt. See include/aminds/am_xd_config.h for the grammar and the refusals. It calls no function
 * (not even the C library's), prints nothing and allocates nothing: a pure function of its bytes (T-CFG's two-call check).
 */
#include "aminds/am_xd_config.h"

static int xd_blank(uint8_t c) { return c == (uint8_t)' ' || c == (uint8_t)'\t'; }

static int xd_ascii(uint8_t c)
{
    return c == 0x09u || c == 0x0Au || c == 0x0Du || (c >= 0x20u && c <= 0x7Eu);
}

/* the token [p, q) equals the NUL-terminated word w */
static int xd_is(const uint8_t *p, const uint8_t *q, const char *w)
{
    while (p < q && *w != '\0') {
        if (*p != (uint8_t)*w) {
            return 0;
        }
        p++;
        w++;
    }
    return p == q && *w == '\0';
}

static int xd_refuse(am_xd_config_t *out, int reason, uint32_t line)
{
    unsigned k;
    unsigned i;

    out->ext = 0u;
    for (k = 0u; k < 3u; k++) {
        for (i = 0u; i <= AM_XD_NAME_MAX; i++) {
            out->name[k][i] = '\0';
        }
    }
    out->reason = reason;
    out->line = line;
    return reason;
}

int am_xd_config_parse(const uint8_t *bytes, uint32_t len, am_xd_config_t *out)
{
    uint32_t pos = 0u;
    uint32_t line = 0u;
    int have_ext = 0;
    uint32_t df_line[3] = { 0u, 0u, 0u };   /* the line of each dfK, 0 = absent */
    unsigned k;
    unsigned i;

    if (out == 0) {
        return AM_XD_R_ARG;
    }
    out->k = 0u;
    out->n = 0u;
    (void)xd_refuse(out, AM_XD_OK, 0u);
    if (len > AM_XD_CFG_MAX) {
        return xd_refuse(out, AM_XD_R_LONG, 0u);
    }
    if (bytes == 0 && len != 0u) {
        return xd_refuse(out, AM_XD_R_UNREAD, 0u);
    }
    while (pos < len) {
        uint32_t s = pos;
        uint32_t e;
        const uint8_t *p;
        const uint8_t *q;
        const uint8_t *t;

        line++;
        while (pos < len && bytes[pos] != 0x0Au) {
            pos++;
        }
        e = pos;                                     /* the line is [s, e), its LF (if any) at e */
        if (pos < len) {
            pos++;                                   /* past the LF */
            if (e > s && bytes[e - 1u] == 0x0Du) {
                e--;                                 /* one CR immediately before the LF is ignored */
            }
        }
        for (i = s; i < e; i++) {
            if (!xd_ascii(bytes[i])) {
                return xd_refuse(out, AM_XD_R_ASCII, line);
            }
        }
        p = bytes + s;
        q = bytes + e;
        while (p < q && xd_blank(*p)) {
            p++;
        }
        while (q > p && xd_blank(q[-1])) {
            q--;
        }
        if (p == q || *p == (uint8_t)'#') {
            continue;                                /* an empty line, or a comment */
        }
        t = p;
        while (t < q && !xd_blank(*t)) {
            t++;                                     /* the keyword is [p, t) */
        }
        if (xd_is(p, t, "external")) {
            const uint8_t *a = t;

            while (a < q && xd_blank(*a)) {
                a++;
            }
            if (q - a != 1 || *a < (uint8_t)'0' || *a > (uint8_t)'9') {
                return xd_refuse(out, AM_XD_R_ARG, line);   /* missing, not one digit, or more after it */
            }
            if (*a > (uint8_t)'3') {
                return xd_refuse(out, AM_XD_R_RANGE, line);
            }
            if (have_ext) {
                return xd_refuse(out, AM_XD_R_DUPEXT, line);
            }
            have_ext = 1;
            out->ext = (uint8_t)(*a - (uint8_t)'0');
            continue;
        }
        if (t - p == 3 && p[0] == (uint8_t)'d' && p[1] == (uint8_t)'f' && p[2] >= (uint8_t)'0' && p[2] <= (uint8_t)'9') {
            const uint8_t *a = t;
            unsigned kk;
            uint32_t n;

            if (p[2] < (uint8_t)'1' || p[2] > (uint8_t)'3') {
                return xd_refuse(out, AM_XD_R_RANGE, line);  /* df0 (DF0 cannot be named) and df4..df9 */
            }
            kk = (unsigned)(p[2] - (uint8_t)'0');
            if (df_line[kk - 1u] != 0u) {
                out->k = (uint8_t)kk;
                return xd_refuse(out, AM_XD_R_DUPDF, line);
            }
            while (a < q && xd_blank(*a)) {
                a++;
            }
            n = (uint32_t)(q - a);                   /* q already excludes the trailing blanks */
            if (n == 0u || n > AM_XD_NAME_MAX) {
                return xd_refuse(out, AM_XD_R_NAME, line);
            }
            for (i = 0u; i < n; i++) {
                out->name[kk - 1u][i] = (char)a[i];
            }
            out->name[kk - 1u][n] = '\0';
            df_line[kk - 1u] = line;
            continue;
        }
        return xd_refuse(out, AM_XD_R_KEY, line);
    }
    if (!have_ext) {
        return xd_refuse(out, AM_XD_R_NOEXT, 0u);
    }
    {
        uint32_t first = 0u;
        unsigned fk = 0u;

        for (k = 1u; k <= 3u; k++) {
            if (df_line[k - 1u] != 0u && k > out->ext && (first == 0u || df_line[k - 1u] < first)) {
                first = df_line[k - 1u];
                fk = k;
            }
        }
        if (first != 0u) {
            uint8_t n = out->ext;

            out->k = (uint8_t)fk;
            out->n = n;
            return xd_refuse(out, AM_XD_R_DFGTN, first);
        }
    }
    out->reason = AM_XD_OK;
    out->line = 0u;
    return AM_XD_OK;
}

const am_machine_profile_t *am_xd_config_profile(const am_xd_config_t *c)
{
    if (c == 0 || c->reason != AM_XD_OK) {
        return &am_machine_profile_a500_pal;
    }
    switch (c->ext) {
    case 1u: return &am_machine_profile_a500_pal_df1;
    case 2u: return &am_machine_profile_a500_pal_df1_df2;
    case 3u: return &am_machine_profile_a500_pal_df1_df3;
    default: return &am_machine_profile_a500_pal;
    }
}

const char *am_xd_config_profile_name(const am_xd_config_t *c)
{
    if (c == 0 || c->reason != AM_XD_OK) {
        return "a500_pal";
    }
    switch (c->ext) {
    case 1u: return "a500_pal_df1";
    case 2u: return "a500_pal_df1_df2";
    case 3u: return "a500_pal_df1_df3";
    default: return "a500_pal";
    }
}

/* the text, appended into buf at *at (bounded by cap - 1) */
static void xd_put(char *buf, uint32_t cap, uint32_t *at, const char *s)
{
    while (*s != '\0' && *at + 1u < cap) {
        buf[(*at)++] = *s++;
    }
    buf[*at] = '\0';
}

static void xd_put_dec(char *buf, uint32_t cap, uint32_t *at, uint32_t v)
{
    char d[11];
    unsigned n = 0u;

    do {
        d[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u && n < sizeof d);
    while (n > 0u && *at + 1u < cap) {
        buf[(*at)++] = d[--n];
    }
    buf[*at] = '\0';
}

void am_xd_config_reason_text(const am_xd_config_t *c, int reason, char *buf, uint32_t cap)
{
    uint32_t at = 0u;
    int r = (c != 0) ? c->reason : reason;
    uint32_t l = (c != 0) ? c->line : 0u;

    if (buf == 0 || cap == 0u) {
        return;
    }
    buf[0] = '\0';
    switch (r) {
    case AM_XD_R_ABSENT: xd_put(buf, cap, &at, "absent"); break;
    case AM_XD_R_UNREAD: xd_put(buf, cap, &at, "unreadable"); break;
    case AM_XD_R_LONG:   xd_put(buf, cap, &at, "too long"); break;
    case AM_XD_R_ASCII:  xd_put(buf, cap, &at, "not ASCII at line "); xd_put_dec(buf, cap, &at, l); break;
    case AM_XD_R_NOEXT:  xd_put(buf, cap, &at, "no external line"); break;
    case AM_XD_R_KEY: case AM_XD_R_ARG: case AM_XD_R_RANGE: case AM_XD_R_DUPEXT: case AM_XD_R_DUPDF: case AM_XD_R_DFGTN: case AM_XD_R_NAME:
        xd_put(buf, cap, &at, "line ");
        xd_put_dec(buf, cap, &at, l);
        xd_put(buf, cap, &at, ": ");
        if (r == AM_XD_R_KEY) {
            xd_put(buf, cap, &at, "unknown keyword");
        } else if (r == AM_XD_R_ARG) {
            xd_put(buf, cap, &at, "malformed");
        } else if (r == AM_XD_R_RANGE) {
            xd_put(buf, cap, &at, "out of range");
        } else if (r == AM_XD_R_DUPEXT) {
            xd_put(buf, cap, &at, "external repeated");
        } else if (r == AM_XD_R_NAME) {
            xd_put(buf, cap, &at, "name");
        } else {
            xd_put(buf, cap, &at, "df");
            xd_put_dec(buf, cap, &at, (c != 0) ? c->k : 0u);
            if (r == AM_XD_R_DUPDF) {
                xd_put(buf, cap, &at, " repeated");
            } else {
                xd_put(buf, cap, &at, " but external ");
                xd_put_dec(buf, cap, &at, (c != 0) ? c->n : 0u);
            }
        }
        break;
    default:
        break;
    }
}
