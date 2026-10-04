/*
 * R0524 Gate 0 SCRATCH EXPERIMENT (not a test, not part of any build): the
 * original input port against the same port with the boundary's pop loop and
 * recovery replaced by one hand-off (am_input_port_take.patch), on random
 * push/boundary sequences with pushes re-entering from the callbacks.
 *
 * Build (from a scratch dir; nothing in the repository is touched):
 *   1. libm.a = the twelve src/machine/*.c of CMake's aminds_machine, gcc -O1.
 *   2. inc/aminds/am_input_port.h = include/aminds/am_input_port.h with
 *      `#define AM_INPUT_PORT_CAP 4096u` wrapped in #ifndef (so the queue can
 *      be made small and refusals frequent).
 *   3. port_orig.c = src/hal/am_input_port.c compiled with
 *        -Dam_input_port_init=orig_init -Dam_input_port_push_key=orig_push_key
 *        -Dam_input_port_push_reset=orig_push_reset
 *        -Dam_input_port_push_pointing=orig_push_pointing
 *        -Dam_input_port_boundary=orig_boundary
 *      port_new.c = the same file after `patch -p1 < am_input_port_take.patch`.
 *   4. gcc -DAM_INPUT_PORT_CAP=8u -I inc -I include diff_port.c port_orig.o port_new.o libm.a
 *   ./a.out SEEDS OPS   (pct of callbacks that push: 0/25/50/75 by seed)
 * Compared after every push and every boundary: the queue (kind, key/pointing
 * fields), head, tail, count, refused, recovering, down, refused_make,
 * reset_pending, dev_pending, both models (memcmp), the stream of record-sink
 * calls, observer calls and /KBRST callbacks (folded), the return status.
 */
/* scratch differential: original port vs the take-iterator port, random op sequences, re-entrant pushes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_input_port.h"
#include "aminds/am_machine.h"

void        orig_init(am_input_port_t *, am_kbd_model_t *, am_pointing_model_t *);
bool        orig_push_key(am_input_port_t *, am_kbd_event_t);
bool        orig_push_reset(am_input_port_t *);
bool        orig_push_pointing(am_input_port_t *, am_pointing_event_t);
am_status_t orig_boundary(am_input_port_t *, am_machine_t *, int, uint32_t);

typedef struct {
    int which;                       /* 0 orig, 1 new */
    am_input_port_t port;
    am_kbd_model_t kbd; am_pointing_model_t ptr;
    am_machine_t *m;
    uint64_t rng; unsigned reentrant_pct;
    uint64_t log_h; unsigned n_rec, n_obs, n_rst;
    unsigned in_cb;
} inst_t;

static uint64_t nxt(uint64_t *s) { *s = *s * 6364136223846793005ULL + 1442695040888963407ULL; return *s >> 33; }
static void fold(inst_t *x, uint64_t v) { x->log_h = (x->log_h ^ v) * 1099511628211ULL; }

static bool P_key(inst_t *x, am_kbd_event_t e) { return x->which ? am_input_port_push_key(&x->port, e) : orig_push_key(&x->port, e); }
static bool P_rst(inst_t *x) { return x->which ? am_input_port_push_reset(&x->port) : orig_push_reset(&x->port); }
static bool P_ptr(inst_t *x, am_pointing_event_t e) { return x->which ? am_input_port_push_pointing(&x->port, e) : orig_push_pointing(&x->port, e); }

static void random_push(inst_t *x, uint64_t *r)
{
    unsigned k = (unsigned)(nxt(r) % 10u);
    uint8_t code = (uint8_t)(nxt(r) % 6u);               /* few codes: down / refused_make interplay */
    if (k < 3) { am_kbd_event_t e = { AM_KBD_EV_MAKE, code }; fold(x, P_key(x, e)); }
    else if (k < 5) { am_kbd_event_t e = { AM_KBD_EV_BREAK, code }; fold(x, P_key(x, e)); }
    else if (k < 6) { am_kbd_event_t e = { AM_KBD_EV_STATUS, (uint8_t)(nxt(r) & 1u) }; fold(x, P_key(x, e)); }
    else if (k < 7) { fold(x, P_rst(x)); }
    else { am_pointing_event_t e; e.kind = (am_pointing_ev_kind_t)(nxt(r) % 5u); e.arg = (uint8_t)(nxt(r) & 7u | ((e.kind == AM_PTR_EV_DEV_STATUS) ? (nxt(r) & 7u) : 0u)); fold(x, P_ptr(x, e)); }
}
static void cb_reenter(inst_t *x)
{
    if (x->in_cb) return;
    if ((nxt(&x->rng) % 100u) < x->reentrant_pct) {
        unsigned n = 1u + (unsigned)(nxt(&x->rng) % 6u), i;
        uint64_t r2 = x->rng ^ 0x9e3779b97f4a7c15ULL;
        x->in_cb = 1;
        for (i = 0; i < n; i++) random_push(x, &r2);
        x->in_cb = 0;
    }
}
static void observe(void *ctx, am_kbd_event_t ev) { inst_t *x = ctx; x->n_obs++; fold(x, 1000u + ev.kind * 256u + ev.code); cb_reenter(x); }
static void on_rec(void *ctx, const am_input_record_t *r) { inst_t *x = ctx; x->n_rec++; fold(x, ((uint64_t)r->kind << 40) ^ ((uint64_t)r->a << 20) ^ ((uint64_t)r->b << 8) ^ r->result); cb_reenter(x); }
static void on_rst(void *ctx) { inst_t *x = ctx; x->n_rst++; fold(x, 77u); /* no pushes here: a model call context */ }

static am_machine_t MA, MB;
static void setup(inst_t *x, int which, am_machine_t *m, uint64_t seed, unsigned pct)
{
    memset(x, 0, sizeof *x); x->which = which; x->m = m; x->rng = seed; x->reentrant_pct = pct; x->log_h = 14695981039346656037ULL;
    am_kbd_model_init(&x->kbd); am_pointing_model_init(&x->ptr);
    if (which) am_input_port_init(&x->port, &x->kbd, &x->ptr); else orig_init(&x->port, &x->kbd, &x->ptr);
    x->port.observer = observe; x->port.observer_ctx = x;
    x->port.on_machine_reset = on_rst; x->port.reset_ctx = x;
    x->port.record = on_rec; x->port.record_ctx = x;
}
static int qeq(const am_input_port_t *p, const am_input_port_t *q)
{
    unsigned i;
    for (i = 0; i < AM_INPUT_PORT_CAP; i++) {
        const am_input_ev_t *a = &p->q[i], *b = &q->q[i];
        if (a->kind != b->kind) return 0;
        if (a->kind == AM_INPUT_EV_KEY && (a->u.key.kind != b->u.key.kind || a->u.key.code != b->u.key.code)) return 0;
        if (a->kind == AM_INPUT_EV_POINTING && (a->u.ptr.kind != b->u.ptr.kind || a->u.ptr.arg != b->u.ptr.arg)) return 0;
    }
    return 1;
}
static int same(inst_t *a, inst_t *b, const char *what, unsigned long step)
{
    am_input_port_t *p = &a->port, *q = &b->port;
    int ok = p->head == q->head && p->tail == q->tail && p->count == q->count && p->refused == q->refused && p->recovering == q->recovering
        && !memcmp(p->down, q->down, 16) && !memcmp(p->refused_make, q->refused_make, 16) && p->reset_pending == q->reset_pending
        && !memcmp(p->dev_pending, q->dev_pending, 2) && qeq(p, q)
        && !memcmp(&a->kbd, &b->kbd, sizeof a->kbd) && !memcmp(&a->ptr, &b->ptr, sizeof a->ptr)
        && a->log_h == b->log_h && a->n_rec == b->n_rec && a->n_obs == b->n_obs && a->n_rst == b->n_rst && a->m->timing.cck == b->m->timing.cck;
    if (!ok) { printf("DIVERGED at step %lu after %s: head %u/%u tail %u/%u count %u/%u refused %u/%u rec %d/%d down %d refm %d rp %d/%d dev %d q %d kbd %d ptr %d log %d nrec %u/%u nobs %u/%u nrst %u/%u cck %d\n", step, what, p->head,q->head,p->tail,q->tail,p->count,q->count,p->refused,q->refused,p->recovering,q->recovering,
        memcmp(p->down,q->down,16)!=0, memcmp(p->refused_make,q->refused_make,16)!=0, p->reset_pending,q->reset_pending, memcmp(p->dev_pending,q->dev_pending,2)!=0, memcmp(p->q,q->q,sizeof p->q)!=0, memcmp(&a->kbd,&b->kbd,sizeof a->kbd)!=0, memcmp(&a->ptr,&b->ptr,sizeof a->ptr)!=0, a->log_h!=b->log_h, a->n_rec,b->n_rec,a->n_obs,b->n_obs,a->n_rst,b->n_rst, a->m->timing.cck != b->m->timing.cck); }
    return ok;
}

int main(int argc, char **argv)
{
    unsigned long seeds = argc > 1 ? strtoul(argv[1], 0, 10) : 200, ops = argc > 2 ? strtoul(argv[2], 0, 10) : 4000;
    unsigned long s, i, bad = 0, nb = 0, nrefused = 0, nrec = 0, nrst = 0, nobs = 0; static inst_t A, B;
    if (am_machine_init(&MA) != AM_OK || am_machine_reset(&MA) != AM_OK || am_machine_init(&MB) != AM_OK || am_machine_reset(&MB) != AM_OK) { puts("machine init failed"); return 2; }
    for (s = 1; s <= seeds; s++) {
        unsigned pct = (unsigned)((s % 4u) * 25u);                 /* 0, 25, 50, 75 % of callbacks push */
        uint64_t ra = s * 7919u, rb = s * 7919u;
        setup(&A, 0, &MA, s, pct); setup(&B, 1, &MB, s, pct);
        for (i = 0; i < ops; i++) {
            uint64_t d = nxt(&ra); (void)nxt(&rb);
            if (d % 8u < 6u) { random_push(&A, &ra); random_push(&B, &rb); if (!same(&A, &B, "push", i)) { bad++; break; } }
            else {
                int fc = (d >> 8) & 1; am_status_t sa, sb;
                sa = orig_boundary(&A.port, A.m, fc, 19967u); sb = am_input_port_boundary(&B.port, B.m, fc, 19967u);
                nb++;
                if (sa != sb) { printf("status differs at %lu\n", i); bad++; break; }
                if (!same(&A, &B, "boundary", i)) { bad++; break; }
            }
        }
        nrefused += A.port.refused; nrec += A.n_rec; nrst += A.n_rst; nobs += A.n_obs;
    }
    printf("%lu seeds x %lu ops: %lu boundaries, refused %lu, records %lu, observer %lu, /KBRST resets %lu, divergences %lu\n", seeds, ops, nb, nrefused, nrec, nobs, nrst, bad);
    return bad ? 1 : 0;
}
