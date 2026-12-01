/*
 * usb_worker.c - R0568 (ADR-0090 D4, D5.4, D6.3-D6.4, D14; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment
 * A1 RATIFIED 2026-11-24; Amendment A2 RATIFIED 2026-11-25; spec revision 6, 4.2-4.3, 6.3, 6.13 (the epst snapshots' times)): core 3's poll usbh_worker_step, its private state usbh_state, the stat
 * seqlock's writer, the log ring's producer and the job queue. Model in force: Opus 5.5. Built only with AMINDS_USB_HOST (spec 2).
 * The seqlock's barrier sequence is the flip worker's (smp_flip_worker_main.c:156-165, which holds on the board): the sequence word by
 * a relaxed load and a relaxed store, a release fence, the fields, the closing store with release; GCC's __atomic built-ins are used
 * on the plain words of usb_cells.h (ldar/stlr and dmb, never a read-modify-write: U8).
 */
#include <stdint.h>
#include <stddef.h>
#include "usb_host.h"
#include "usb_host_hw.h"
#include "usb_cells.h"

usbh_state_t usbh_state;
_Static_assert(sizeof(usbh_state_t) % 128u == 0u, "R0568: usbh_state's size is a multiple of 128 bytes (ADR-0090 D6.3)");

#define S usbh_state

uint64_t usbh_ms(uint32_t ms)
{
    return S.freq * (uint64_t)ms / 1000u;
}

uint64_t usbh_us(uint32_t us)
{
    return S.freq * (uint64_t)us / USBH_US;
}

/* the log producer (spec 4.3): full when head - tail >= 256 (then lost++, the record dropped); else rec[head % 256], stlr head */
void usbh_log(uint32_t type, uint32_t slot, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    usb_cells_t *cl = S.cells;
    uint32_t h = cl->logw.head, t = __atomic_load_n(&cl->logr.tail, __ATOMIC_ACQUIRE);
    volatile usb_rec_t *r;

    S.seq++;
    if (h - t >= USB_LOG_N) {
        S.lost_seen++;                                /* published as stat.lost by usbh_publish */
        return;
    }
    r = &cl->logw.rec[h % USB_LOG_N];
    r->seq = S.seq;
    r->t_ms = (uint32_t)((usbh_hw_now() - S.t0) * 1000u / S.freq);
    r->type = (uint8_t)type;
    r->slot = (uint8_t)slot;
    r->a = (uint16_t)a;
    r->b = b;
    r->c = c;
    r->d = d;
    r->e = e;
    r->f = f;
    __atomic_store_n(&cl->logw.head, h + 1u, __ATOMIC_RELEASE);
}

/* the stat seqlock's writer (spec 4.3) */
void usbh_publish(void)
{
    usb_stat_t *st = &S.cells->stat;
    uint32_t s = __atomic_load_n(&st->seq, __ATOMIC_RELAXED), i;

    __atomic_store_n(&st->seq, s + 1u, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    st->state = S.phase;
    st->dead_why = S.dead_why;
    st->polls = S.polls;
    st->events = S.events;
    st->commands = S.commands;
    st->errors = S.errors;
    st->lost = S.lost_seen;
    st->late = S.late;
    st->ttq = S.ttq;
    st->stk_hw = 0u;                                  /* stk= is core 0's reading of core 3's painted slice (usb_boot.c) */
    st->ndev = S.ndev;
    st->nhub = S.nhub;
    for (i = 0u; i < USBH_SLOTS; i++) {
        st->xfer[i] = S.s[i].used ? S.s[i].xfer : 0u;
        st->slot_id[i] = S.s[i].used ? S.s[i].id : 0u;
    }
#ifdef AM_CORES_USB_KBD
    for (i = 0u; i < USB_KB_N; i++) {
        st->kb[i] = S.kb.kb[i];                           /* KB-4.6: the glue's counters in the same seqlock */
    }
#endif
#ifdef AM_CORES_USB_PTR
    for (i = 0u; i < USB_PT_N; i++) {
        st->pt[i] = S.ptr.pt[i];                          /* MJ-4.7: the pointing glue's counters in the same seqlock */
    }
#ifdef AM_CORES_USB_PAD
    for (i = 0u; i < USB_PX_N; i++) {
        st->px[i] = S.ptr.px[i];                          /* R0576 (OP-11.2): the pad words in the same seqlock */
    }
#endif
#endif
    __atomic_store_n(&st->seq, s + 2u, __ATOMIC_RELEASE);
}

/* DEAD (spec 6.12): once; the R/S guard and the dead record, then stat */
void usbh_dead(uint32_t why)
{
    if (S.phase == USB_ST_DEAD) {
        return;
    }
    S.phase = USB_ST_DEAD;
    S.dead_why = why;
    usbh_xhci_dead_rs();
#ifdef AM_CORES_USB_KBD
    usbh_kbd_dead();                                  /* KB-9.5: BEFORE the publication, so the one DEAD snapshot holds the unmount frame's counts */
#endif
#ifdef AM_CORES_USB_PTR
    usbh_ptr_dead();                                  /* MJ-8.8: after the keyboard's, BEFORE the publication: the one DEAD snapshot holds every unmount frame's counts */
#endif
    usbh_publish();
}

/* ---- the job queue (FIFO) -------------------------------------------------------------------------------------------- */
void usbh_job_push(uint32_t kind, uint32_t ws, uint32_t pref, uint32_t aux)
{
    usbh_job_t *j;
    volatile uint8_t *z;
    uint32_t i;

    if (S.qn >= USBH_JOBS) {
        S.errors++;
        return;
    }
    j = &S.q[(S.qh + S.qn) % USBH_JOBS];
    z = (volatile uint8_t *)j;
    for (i = 0u; i < sizeof *j; i++) {
        z[i] = 0u;
    }
    j->kind = (uint8_t)kind;
    j->ws = (uint8_t)ws;
    j->pref = (uint16_t)pref;
    j->aux = aux;
    S.qn++;
}

/* the queue purged of the jobs that name a slot being freed - its hub ports' enumerations, its status changes, its pipe resets -
 * which would otherwise act on a slot that no longer exists, or on the next device to take it (Gate 3 finding G3-F7, T-ENUM
 * N13hubdis: a hub abandoned with its subtree left its queued port jobs behind) */
void usbh_job_purge(uint32_t ws)
{
    uint32_t i, k = 0u, n = S.qn, b;
    volatile uint8_t *src, *dst;
    const usbh_job_t *j;

    for (i = 0u; i < n; i++) {
        j = &S.q[(S.qh + i) % USBH_JOBS];
#ifdef AM_CORES_USB_KBD
        if (j->kind == J_KBDLED && j->ws == ws) {
            continue;
        }
#endif
        if ((j->kind == J_ENUM && (j->pref & USBH_PREF_HUB) != 0u && ((j->pref >> 8) & 0x7Fu) == ws)
            || ((j->kind == J_HUBCHG || j->kind == J_EPRESET) && j->ws == ws)) {
            continue;
        }
        if (k != i) {
            src = (volatile uint8_t *)&S.q[(S.qh + i) % USBH_JOBS];
            dst = (volatile uint8_t *)&S.q[(S.qh + k) % USBH_JOBS];
            for (b = 0u; b < sizeof(usbh_job_t); b++) {
                dst[b] = src[b];
            }
        }
        k++;
    }
    S.qn = k;
}

int usbh_job_queued(uint32_t kind, uint32_t ws, uint32_t pref)
{
    uint32_t i;
    const usbh_job_t *j;

    for (i = 0u; i < S.qn; i++) {
        j = &S.q[(S.qh + i) % USBH_JOBS];
        if (j->kind == kind && j->ws == ws && j->pref == pref) {
            return 1;
        }
    }
    return 0;
}

static void usbh_state_init(usb_cells_t *c, uint64_t now)
{
    volatile uint8_t *z = (volatile uint8_t *)&S;
    uint32_t i;

    for (i = 0u; i < sizeof S; i++) {
        z[i] = 0u;
    }
    for (i = 0u; i < sizeof S.idmap; i++) {
        ((volatile uint8_t *)S.idmap)[i] = USBH_NONE8;
    }
    for (i = 0u; i <= USBH_RPORTS; i++) {
        S.rp[i].child = USBH_NONE8;
    }
    S.cells = c;
    S.freq = usbh_hw_freq();
    S.t0 = now;
    S.last_sec = now;
    S.last_poll = now;
    S.phase = USB_ST_START;
    S.started = 1u;
}

/* the poll (spec 6.3; ADR-0090 D5.4, D7.3): 0 = call again after the next wake, 1 = idle for ever */
uint32_t usbh_worker_step(usb_cells_t *c)
{
    uint64_t now;

    if (__atomic_load_n(&c->ctl.start, __ATOMIC_ACQUIRE) != 1u) {
        return 1u;                                    /* start = 2: the controller is never touched (N25) */
    }
    now = usbh_hw_now();
    if (!S.started) {
        usbh_state_init(c, now);
#ifdef AM_CORES_USB_KBD
        usbh_kbd_init();                              /* KB-6.2: after ctl.start was read (acquire) and before the first poll */
#endif
#ifdef AM_CORES_USB_PTR
        usbh_ptr_init(usbh_ms(8u), usbh_ms(1000u));   /* MJ-8.1, MJ-6.5: after usbh_kbd_init; the floor's and the repeat's periods in counter ticks, computed here (the glue calls no clock) */
#endif
        usbh_publish();                               /* START's entry */
    }
    S.cells = c;
    if (now - S.last_poll < usbh_us(USBH_POLL_FLOOR_US) && S.polls != 0u) {
        return 0u;
    }
    S.last_poll = now;
    S.now = now;
    S.polls++;
    if (S.phase == USB_ST_DEAD) {
        return 1u;
    }
    if (S.phase == USB_ST_START) {
        (void)usbh_xhci_start();                      /* START is one step; stat at its end (spec 6.12) */
        usbh_publish();
        return S.phase == USB_ST_DEAD ? 1u : 0u;
    }
    usbh_xhci_events();
#ifdef AM_CORES_USB_KBD
    if (S.phase != USB_ST_DEAD) {
        usbh_kbd_hold_poll();
    }
#endif
    if (S.phase != USB_ST_DEAD) {
        usbh_enum_timers();
        usbh_hub_timers();
        if (S.abort_on != 1u) {
            usbh_enum_run();                          /* no job advances (so no next command) while an abort's CRR = 0 is awaited (G3-F8) */
        }
        if (S.epst_k < USBH_EPST_N && now - S.t0 >= (uint64_t)(S.epst_k + 1u) * USBH_EPST_S * S.freq) {
            S.epst_k++;                               /* 6.13: at core 3's 60 s, 120 s, ..., 600 s, the first poll after each (A2-iii) */
            usbh_epst_snapshot();
        }
    }
    if (S.phase != USB_ST_DEAD && S.guard != 0u) {
        usbh_dead(USBH_WHY_GUARD);
    }
#ifdef AM_CORES_USB_PTR
    if (S.phase != USB_ST_DEAD) {
        usbh_ptr_hold_poll();                         /* MJ-8.4 (N-1): after the guard and the keyboard's hold poll, before the once-a-second block */
    }
    if (S.phase != USB_ST_DEAD) {
        usbh_ptr_tick(now);                           /* the second test is not redundant: hold_poll's stage guard can call usbh_dead */
    }
#endif
    if (S.phase != USB_ST_DEAD && now - S.last_sec >= S.freq) {
        S.last_sec = now;
        usbh_xhci_second();
        usbh_publish();
    }
    return S.phase == USB_ST_DEAD ? 1u : 0u;
}
