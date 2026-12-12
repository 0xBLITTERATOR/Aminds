/*
 * test_pq_sweep.c - R0586 (ADR-0035 Amendment A1, CC-51): the sweeps of specs/spec.md section 8 over every opcode word, CPU-level (am_cpu_t on an
 * am_memory_t in the bench posture, no bus), one instruction per case, memory restored between cases by a chunk diff against a pristine copy.
 *
 *   T-P10  THE EXTENSION-WORD-1 FUNNEL. For every opcode word, two runs: (a) memory holds Y at P+2 and no word is held; (b) memory holds X at P+2 and
 *          the queue holds (P, opcode, Y). Every result must be equal: status, registers, pc, sr, the published timing cell, the writes, and the queue
 *          after. A site that reads P+2 inline without the funnel takes X in (b) and differs. Two (Y, X) pairs.
 *   T-P15  THE HELD WORDS AGREE WITH THE INSTRUCTION'S LENGTH. After every successful run (a), either no word is held, or pq_pc is the new pc and each
 *          held word equals memory at its address before or after the step. A derived L off by two snapshots the wrong address and fails here.
 *   T-P11  NOTHING ELSE MOVES. `--dump FILE` writes, per opcode word, run (a)'s status, registers, pc, sr, timing cell and writes (the queue not
 *          included); the file of the corrected tree must equal the base's byte for byte (failfirst_base_r0586.sh diffs them).
 *
 * Under R0586_BASE (fail-first) the queue cannot be injected: T-P10 and T-P15 report one failing check each; --dump works on both trees.
 * Nothing here reads the ROM or an ADF.
 */
#include "r0586_common.h"

#define P        0x00010000u
#define NOPS_AT  0x00008000u
static unsigned char g_chip0[AM_MEMORY_CHIP_SIZE];
static unsigned char g_slow0[AM_MEMORY_SLOW_SIZE];
static am_memory_t *g_mem;
static am_cpu_t g_tmpl;

/* The writes of one step, found by comparing chip and slow RAM with the pristine copy in 8-byte chunks (the R0517 write tap is not in the
 * Reference tree, so both trees use this): the hash covers the changed chunks' positions and contents, P..P+3 (the program words the two runs
 * of T-P10 seed differently) excluded; restore() copies the changed chunks back. */
static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    size_t i;
    for (i = 0u; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}

static unsigned scan(unsigned char *now, const unsigned char *was, size_t size, uint32_t skip, uint64_t *h, int restore_it)
{
    size_t blk, i;
    unsigned n = 0u;

    for (blk = 0u; blk < size; blk += 4096u) {
        if (memcmp(now + blk, was + blk, 4096u) == 0) {
            continue;
        }
        for (i = blk; i < blk + 4096u; i += 8u) {
            if (memcmp(now + i, was + i, 8u) != 0) {
                if (!(i <= skip + 3u && skip < i + 8u)) {
                    n++;
                    *h = fnv(*h, &i, sizeof i);
                    *h = fnv(*h, now + i, 8u);
                }
                if (restore_it) {
                    memcpy(now + i, was + i, 8u);
                }
            }
        }
    }
    return n;
}

static void restore(void)
{
    uint64_t h = 0u;
    (void)scan(g_mem->chip, g_chip0, sizeof g_chip0, P, &h, 1);
    (void)scan(g_mem->slow, g_slow0, sizeof g_slow0, 0xFFFFFFF0u, &h, 1);
}

static uint16_t pat(uint32_t a) { return (uint16_t)((((a >> 1) * 0x9E37u) ^ 0x5A5Au) & 0xFFFFu); }

static void build_memory(void)
{
    uint32_t a;

    g_mem = calloc(1u, sizeof *g_mem);
    if (g_mem == NULL) { exit(2); }
    (void)am_memory_init(g_mem);
    (void)am_memory_set_overlay(g_mem, 0);
    for (a = 0u; a < AM_MEMORY_CHIP_SIZE; a += 2u) {
        (void)am_memory_storage_write16(g_mem, a, pat(a));
    }
    for (a = 0u; a < 0x400u; a += 4u) {
        (void)am_memory_storage_write32(g_mem, a, NOPS_AT);   /* every vector a NOP landing */
    }
    for (a = 0u; a < 0x20u; a += 2u) {
        (void)am_memory_storage_write16(g_mem, NOPS_AT + a, OP_NOP);
    }
    memcpy(g_chip0, g_mem->chip, sizeof g_chip0);
    memcpy(g_slow0, g_mem->slow, sizeof g_slow0);
    (void)am_cpu_init(&g_tmpl);
    {
        unsigned i;
        for (i = 0u; i < 8u; i++) { g_tmpl.d[i] = 0x00000010u * (i + 1u); }
        for (i = 0u; i < 7u; i++) { g_tmpl.a[i] = 0x00020000u + 0x1000u * i; }
    }
    g_tmpl.usp = 0x00060000u;
    g_tmpl.ssp = 0x00070000u;
    g_tmpl.sr = 0x2700u;
    g_tmpl.pc = P;
}

typedef struct {
    am_status_t st;
    uint32_t d[8], a[7], usp, ssp, pc;
    uint16_t sr;
    uint16_t n, r, w, kind;
    int stopped;
    unsigned nlog;
    uint64_t whash;
    unsigned qv, qpc, qw0, qw1;
    int q_untouched;   /* the queue after the step equals the queue the step began with (STOP; a failed step) */
} res_t;


/* The queue compared by what it HOLDS (Gate 3 test-authoring fix, recorded in docs/gate3_record.txt: the first version compared pq_pc and
 * the words also where pq_valid says nothing is held, and an injected pq_pc left stale read as a difference): pq_pc when anything is held,
 * each word when its bit is set. */
static int q_same(unsigned va, unsigned pa, unsigned a0, unsigned a1, unsigned vb, unsigned pb, unsigned b0, unsigned b1)
{
    return va == vb && (va == 0u || pa == pb) && (!(va & 1u) || a0 == b0) && (!(va & 2u) || a1 == b1);
}

static void run(uint16_t op, uint16_t mem_p2, int hold, uint16_t held_p2, am_cpu_t *cpu, res_t *r)
{
    unsigned v0, p0, w0, w1;

    *cpu = g_tmpl;
    (void)am_memory_storage_write16(g_mem, P, op);
    (void)am_memory_storage_write16(g_mem, P + 2u, mem_p2);
    if (hold) {
        PQ_SET(cpu, P, op, held_p2, 3u);
    }
    v0 = PQ_VALID(cpu); p0 = PQ_PC(cpu); w0 = PQ_W(cpu, 0); w1 = PQ_W(cpu, 1);
    r->st = am_cpu_execute_instruction(cpu, g_mem);
    memcpy(r->d, cpu->d, sizeof r->d); memcpy(r->a, cpu->a, sizeof r->a);
    r->usp = cpu->usp; r->ssp = cpu->ssp; r->pc = cpu->pc; r->sr = cpu->sr;
    r->n = cpu->last_instruction_timing.n; r->r = cpu->last_instruction_timing.r; r->w = cpu->last_instruction_timing.w;
    r->kind = cpu->last_instruction_timing.kind;
    r->stopped = cpu->stopped;
    r->whash = 1469598103934665603ull;
    r->nlog = scan(g_mem->chip, g_chip0, sizeof g_chip0, P, &r->whash, 0);
    r->nlog += scan(g_mem->slow, g_slow0, sizeof g_slow0, 0xFFFFFFF0u, &r->whash, 0);
    r->qv = PQ_VALID(cpu); r->qpc = PQ_PC(cpu); r->qw0 = PQ_W(cpu, 0); r->qw1 = PQ_W(cpu, 1);
    r->q_untouched = q_same(r->qv, r->qpc, r->qw0, r->qw1, v0, p0, w0, w1);
}

static int same(const res_t *x, const res_t *y)
{
    return x->st == y->st && !memcmp(x->d, y->d, sizeof x->d) && !memcmp(x->a, y->a, sizeof x->a) && x->usp == y->usp && x->ssp == y->ssp
        && x->pc == y->pc && x->sr == y->sr && x->n == y->n && x->r == y->r && x->w == y->w && x->kind == y->kind && x->stopped == y->stopped
        && x->nlog == y->nlog && x->whash == y->whash
        && (q_same(x->qv, x->qpc, x->qw0, x->qw1, y->qv, y->qpc, y->qw0, y->qw1) || (x->q_untouched && y->q_untouched));
}

static uint16_t mem_now(uint32_t a)
{
    uint16_t v = 0u;
    (void)am_memory_storage_read16(g_mem, a, &v);
    return v;
}

static int dump(const char *path)
{
    FILE *f = fopen(path, "w");
    unsigned op;
    am_cpu_t cpu;
    res_t r;

    if (f == NULL) { return 2; }
    for (op = 0u; op < 65536u; op++) {
        run((uint16_t)op, 0x0024u, 0, 0u, &cpu, &r);
        fprintf(f, "%04X st %d pc %08X sr %04X t %u/%u/%u/%u stop %d w %u %016llX regs %016llX\n", op, (int)r.st, (unsigned)r.pc, r.sr, r.n, r.r, r.w,
                r.kind, r.stopped, r.nlog, (unsigned long long)r.whash,
                (unsigned long long)fnv(fnv(fnv(1469598103934665603ull, r.d, sizeof r.d), r.a, sizeof r.a), &r.usp, 8u));
        restore();
    }
    fclose(f);
    printf("dump: 65536 lines to %s\n", path);
    return 0;
}

int main(int argc, char **argv)
{
    static const uint16_t pairs[2][2] = { { 0x0024u, 0x0102u }, { 0x8030u, 0x0204u } };
    unsigned op, k, bad10 = 0u, bad15 = 0u, held_after = 0u, shown = 0u, shown15 = 0u;
    am_cpu_t ca, cb;
    res_t ra, rb;

    build_memory();
    if (argc == 3 && !strcmp(argv[1], "--dump")) {
        return dump(argv[2]);
    }
    printf("R0586 test_pq_sweep - %s\n", TREE_NAME);
    if (!PQ_HAVE) {
        CHECK(0, "*** T-P10: the queue cannot be injected (no pq_ members in this tree)");
        CHECK(0, "*** T-P15: no held words to compare (no pq_ members in this tree)");
        return r0586_finish("test_pq_sweep");
    }
    for (op = 0u; op < 65536u; op++) {
        for (k = 0u; k < 2u; k++) {
            uint16_t Y = pairs[k][0], Xw = pairs[k][1];
            run((uint16_t)op, Y, 0, 0u, &ca, &ra);
            /* T-P15 on run (a) of the first pair */
            if (k == 0u && ra.st == AM_OK && ra.qv != 0u) {
                held_after++;
                if (ra.qpc != ra.pc
                        || ((ra.qv & 1u) && ra.qw0 != mem_now(ra.qpc) && ra.qw0 != (unsigned)(ra.qpc == P + 2u ? Y : pat(ra.qpc)))
                        || ((ra.qv & 2u) && ra.qw1 != mem_now(ra.qpc + 2u) && ra.qw1 != (unsigned)(ra.qpc + 2u == P + 2u ? Y : pat(ra.qpc + 2u)))) {
                    bad15++;
                    if (shown15++ < 12u) {
                        printf("  T-P15 opcode $%04X: pc $%06X, queue pc $%06X valid %u w $%04X $%04X; memory $%04X $%04X\n", op, (unsigned)ra.pc,
                               ra.qpc, ra.qv, ra.qw0, ra.qw1, mem_now(ra.qpc), mem_now(ra.qpc + 2u));
                    }
                }
            }
            restore();
            run((uint16_t)op, Xw, 1, Y, &cb, &rb);
            restore();
            if (!same(&ra, &rb)) {
                bad10++;
                if (shown++ < 12u) {
                    printf("  T-P10 opcode $%04X pair %u: (a) st %d pc $%06X d0 $%08X w %u q %u/$%06X  (b) st %d pc $%06X d0 $%08X w %u q %u/$%06X\n",
                           op, k, (int)ra.st, (unsigned)ra.pc, (unsigned)ra.d[0], ra.nlog, ra.qv, ra.qpc, (int)rb.st, (unsigned)rb.pc,
                           (unsigned)rb.d[0], rb.nlog, rb.qv, rb.qpc);
                }
            }
        }
    }
    CHECK(bad10 == 0u, "*** T-P10: for every opcode word, the held extension word 1 gives the same result as memory holding it (%u differ, of 131072 pairs)",
          bad10);
    CHECK(bad15 == 0u && held_after > 30000u, "*** T-P15: after every step the held words are the words at the new pc (%u disagree; %u steps held words)",
          bad15, held_after);
    return r0586_finish("test_pq_sweep");
}
