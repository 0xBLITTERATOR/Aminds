/*
 * test_prefetch_queue.c - R0586: the 68000 holds two words ahead (IRD/IRC); a write to a held word does not change what executes; each form's
 * refill-versus-write order is the order table's (ADR-0035 Amendment A1, CC-51, RATIFIED 2026-12-12; his JSR answer "a: passo a WinUAE
 * (Recommended)", docs/gate3/risposta_jsr.txt). releases/R0586_CPU_Prefetch_Queue/specs/spec.md section 8: T-P1..T-P9b and T-P5j here; T-P10,
 * T-P11 and T-P15 in test_pq_sweep.c.
 *
 * A composed machine stepped by am_machine_step (one instruction, or one exception entry, per step), synthetic memory, the Copper parked.
 * Program at X = $001000, SSP = $004000, SR = $2700 unless a case says otherwise. THE OBSERVABLE: cpu.cur_opcode (R0565, ADR-0011 A1) names the
 * opcode word the CPU executed in the last step, on the base as on the corrected tree, so "the held word executed" is
 * cur_opcode == the word before the write, and "the new word executed" is cur_opcode == the word in memory after it.
 *
 * Fail-first (spec section 8): T-P1, T-P2, every T-P3 row whose column says HELD, T-P4, T-P5j, T-P7 (state and ColdReboot), T-P8, T-P9a's state
 * checks FAIL on the base; the NEW columns, T-P5, T-P6 and T-P9b are guards that pass on the base and fail on a mutant.
 */
#include "r0586_common.h"

#define X R0586_X

enum { HELD = 1, NEW = 2, ANY = 3 };
static const char *kname(int k) { return k == HELD ? "HELD" : k == NEW ? "NEW" : "?"; }

static am_machine_t *g_m;

static void setup_sr(uint16_t sr)
{
    if (g_m != NULL) {
        free(g_m);
    }
    g_m = new_machine();
    if (reset_to(g_m, R0586_SSP, X) != AM_OK) {
        fprintf(stderr, "reset failed\n");
        exit(2);
    }
    park_copper(g_m);
    g_m->cpu.sr = sr;
    /* every vector a harmless landing, so a mis-executed word cannot run away: NOPs at $6000 */
    {
        uint32_t v;
        for (v = 2u; v < 64u; v++) {
            seed32(g_m, v * 4u, 0x6000u);
        }
        for (v = 0u; v < 16u; v++) {
            seed16(g_m, 0x6000u + 2u * v, OP_NOP);
        }
    }
}

static void prog(uint32_t at, const uint16_t *w, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        seed16(g_m, at + 2u * i, w[i]);
    }
}

static am_status_t step(void) { return am_machine_step(g_m); }
static unsigned cur(void) { return (unsigned)g_m->cpu.cur_opcode; }
static am_cpu_t *C(void) { return &g_m->cpu; }

static int classify(unsigned executed, unsigned oldw, unsigned neww)
{
    if (executed == oldw && executed != neww) return HELD;
    if (executed == neww && executed != oldw) return NEW;
    return 0;
}

/* ---------------------------------------------------------------------------------------------------------------------------------- */
/* T-P3: one case per row of order_table.md section 1. The instruction under test at X (n words, L = 2n), then [A] = MOVEQ #1,D1 at X+L,  */
/* [B] = MOVEQ #1,D2 at X+L+2, NOPs after. The instruction writes the word(s) `tgt` names; [A] is judged at step 2, [B] at step 3.        */
/* ---------------------------------------------------------------------------------------------------------------------------------- */
typedef struct {
    const char *row;
    const char *what;
    uint16_t w[6];
    unsigned n;
    uint32_t a0_off;      /* A0 = X + a0_off (0xFFFFFFFF: A0 = a0_abs) */
    uint32_t a0_abs;
    uint32_t d3;
    uint32_t a3_abs;      /* A3 (sources of -(A3), (A3), LINK's register) */
    uint32_t src_at;      /* a source long seeded at src_at (0: none) */
    uint32_t src_val;
    uint32_t sp_off;      /* SSP = X + sp_off (0: R0586_SSP) */
    int expA;             /* HELD / NEW / 0 = not judged */
    int expB;
} rowcase_t;

#define NA 0xFFFFFFFFu

static const rowcase_t k_rows[] = {
    /* W01 ADD Dn,<ea>; ADDI; ADDQ - np before: [A] held, [B] held */
    { "W01", "ADD.B D3,(A0) on [A]'s low byte",        { 0xD710 }, 1, 3, 0, 1, 0, 0, 0, 0, HELD, 0 },
    { "W01", "ADD.W D3,(A0) on [B]",                    { 0xD750 }, 1, 4, 0, 1, 0, 0, 0, 0, 0, HELD },
    { "W01", "ADD.L D3,(A0) on [A] and [B]",            { 0xD790 }, 1, 2, 0, 0x00010001u, 0, 0, 0, 0, HELD, HELD },
    { "W01", "ADDI.W #1,(A0) on [B]",                   { 0x0650, 0x0001 }, 2, 6, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W01", "ADDQ.W #1,(A0) on [A]",                   { 0x5250 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W01", "ADD.W D3,$1004.W on [A]",                 { 0xD778, 0x1004 }, 2, NA, 0, 1, 0, 0, 0, 0, HELD, 0 },
    /* W02 */
    { "W02", "SUB.W D3,(A0) on [A]",                    { 0x9750 }, 1, 2, 0, 0xFFFFu, 0, 0, 0, 0, HELD, 0 },
    { "W02", "SUBI.B #1,(A0) on [B]'s low byte",        { 0x0410, 0x0001 }, 2, 7, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W02", "SUBQ.L #1,(A0) on [B]",                   { 0x5390 }, 1, 2, 0, 0, 0, 0, 0, 0, 0, HELD },
    /* W03 */
    { "W03", "AND.W D3,(A0) on [A]",                    { 0xC750 }, 1, 2, 0, 0xFFFEu, 0, 0, 0, 0, HELD, 0 },
    { "W03", "OR.B D3,(A0) on [B]'s low byte",          { 0x8710 }, 1, 5, 0, 2, 0, 0, 0, 0, 0, HELD },
    { "W03", "EOR.L D3,(A0) on [A] and [B]",            { 0xB790 }, 1, 2, 0, 0x00030003u, 0, 0, 0, 0, HELD, HELD },
    { "W03", "ANDI.W #$FFFE,(A0) on [B]",               { 0x0250, 0xFFFE }, 2, 6, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W03", "ORI.B #2,(A0) on [A]'s low byte",         { 0x0010, 0x0002 }, 2, 5, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W03", "EORI.L #$00030003,(A0) on [A] and [B]",   { 0x0A90, 0x0003, 0x0003 }, 3, 6, 0, 0, 0, 0, 0, 0, HELD, HELD },
    /* W04 ADDX/SUBX B/W memory */
    { "W04", "ADDX.W -(A3),-(A0) on [A]",               { 0xD14B }, 1, 4, 0, 0, 0x3002u, 0x3000u, 0x00010000u, 0, HELD, 0 },
    { "W04", "SUBX.B -(A3),-(A0) on [B]'s low byte",    { 0x910B }, 1, 6, 0, 0, 0x3002u, 0x3000u, 0x00FF0000u, 0, 0, HELD },
    /* W05 ADDX.L: the low word (ea+2) written first, the fetch-ahead, then the high word (ea) */
    { "W05", "ADDX.L -(A3),-(A0), ea = [A]: [B] is the LOW word (written before the fetch-ahead)", { 0xD18B }, 1, 6, 0, 0, 0x3004u, 0x3000u, 0x00010001u, 0, HELD, NEW },
    { "W05", "ADDX.L -(A3),-(A0), ea = [B]: [B] is the HIGH word (written after the fetch-ahead)", { 0xD18B }, 1, 8, 0, 0, 0x3004u, 0x3000u, 0x00010000u, 0, 0, HELD },
    /* W06 ABCD/SBCD */
    { "W06", "ABCD -(A3),-(A0) on [A]'s low byte",      { 0xC10B }, 1, 4, 0, 0, 0x3002u, 0x3000u, 0x00010000u, 0, HELD, 0 },
    { "W06", "SBCD -(A3),-(A0) on [B]'s low byte",      { 0x810B }, 1, 6, 0, 0, 0x3002u, 0x3000u, 0x00010000u, 0, 0, HELD },
    /* W07 NEG/NEGX/NOT */
    { "W07", "NEG.B (A0) on [A]'s low byte",            { 0x4410 }, 1, 3, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W07", "NEGX.W (A0) on [B]",                      { 0x4050 }, 1, 4, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W07", "NOT.L (A0) on [A] and [B]",               { 0x4690 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, HELD },
    /* W08 NBCD */
    { "W08", "NBCD (A0) on [A]'s low byte",             { 0x4810 }, 1, 3, 0, 0, 0, 0, 0, 0, HELD, 0 },
    /* W09 CLR */
    { "W09", "CLR.B (A0) on [A]'s low byte",            { 0x4210 }, 1, 3, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W09", "CLR.W (A0) on [B]",                       { 0x4250 }, 1, 4, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W09", "CLR.L (A0) on [A] and [B]",               { 0x4290 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, HELD },
    /* W10 Scc */
    { "W10", "ST (A0) on [A]'s low byte",               { 0x50D0 }, 1, 3, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W10", "ST (A0) on [B]'s low byte",               { 0x50D0 }, 1, 5, 0, 0, 0, 0, 0, 0, 0, HELD },
    /* W11 shifts/rotates, memory word */
    { "W11", "ASL.W (A0) on [A]",                       { 0xE1D0 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W11", "LSR.W (A0) on [B]",                       { 0xE2D0 }, 1, 4, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W11", "ROR.W (A0) on [A]",                       { 0xE6D0 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, 0 },
    /* W12 BSET/BCLR/BCHG */
    { "W12", "BSET D3,(A0) on [A]'s low byte",          { 0x07D0 }, 1, 3, 0, 1, 0, 0, 0, 0, HELD, 0 },
    { "W12", "BCHG #0,(A0) on [B]'s low byte",          { 0x0850, 0x0000 }, 2, 7, 0, 0, 0, 0, 0, 0, 0, HELD },
    { "W12", "BCLR #0,(A0) on [A]'s low byte",          { 0x0890, 0x0000 }, 2, 5, 0, 0, 0, 0, 0, 0, HELD, 0 },
    /* W13 MOVE from SR */
    { "W13", "MOVE SR,(A0) on [A]",                     { 0x40D0 }, 1, 2, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W13", "MOVE SR,(A0) on [B]",                     { 0x40D0 }, 1, 4, 0, 0, 0, 0, 0, 0, 0, HELD },
    /* W14 TAS - np after: [A] held, [B] new */
    { "W14", "TAS (A0) on [A]'s low byte",              { 0x4AD0 }, 1, 3, 0, 0, 0, 0, 0, 0, HELD, 0 },
    { "W14", "TAS (A0) on [B]'s low byte",              { 0x4AD0 }, 1, 5, 0, 0, 0, 0, 0, 0, 0, NEW },
    /* W15 MOVE ...,(An)/(An)+/d16/abs.W; reg-or-imm,(xxx).L - np after */
    { "W15", "MOVE.W D3,(A0) on [A]",                   { 0x3083 }, 1, 2, 0, 0x7202u, 0, 0, 0, 0, HELD, 0 },
    { "W15", "MOVE.W D3,(A0) on [B]",                   { 0x3083 }, 1, 4, 0, 0x7402u, 0, 0, 0, 0, 0, NEW },
    { "W15", "MOVE.L D3,(A0)+ on [A] and [B]",          { 0x20C3 }, 1, 2, 0, 0x72027402u, 0, 0, 0, 0, HELD, NEW },
    { "W15", "MOVE.B D3,7(A0) on [B]'s low byte",       { 0x1143, 0x0007 }, 2, 0, 0, 0x02u, 0, 0, 0, 0, 0, NEW },
    { "W15", "MOVE.W D3,$1004.W on [A]",                { 0x31C3, 0x1004 }, 2, NA, 0, 0x7202u, 0, 0, 0, 0, HELD, 0 },
    { "W15", "MOVE.L #$72027402,$100A.L on [A] and [B]", { 0x23FC, 0x7202, 0x7402, 0x0000, 0x100A }, 5, NA, 0, 0, 0, 0, 0, 0, HELD, NEW },
    /* W16 MOVE ...,-(An) - np before */
    { "W16", "MOVE.W D3,-(A0) on [A]",                  { 0x3103 }, 1, 4, 0, 0x7202u, 0, 0, 0, 0, HELD, 0 },
    { "W16", "MOVE.W D3,-(A0) on [B]",                  { 0x3103 }, 1, 6, 0, 0x7402u, 0, 0, 0, 0, 0, HELD },
    { "W16", "MOVE.L D3,-(A0) on [A] and [B]",          { 0x2103 }, 1, 6, 0, 0x72027402u, 0, 0, 0, 0, HELD, HELD },
    /* W17 MOVE memory,(xxx).L - two reads after the write: both new */
    { "W17", "MOVE.L (A3),$1006.L on [A] and [B]",      { 0x23D3, 0x0000, 0x1006 }, 3, NA, 0, 0, 0x3000u, 0x3000u, 0x72057406u, 0, NEW, NEW },
    { "W17", "MOVE.W (A3),$1006.L on [A]",              { 0x33D3, 0x0000, 0x1006 }, 3, NA, 0, 0, 0x3000u, 0x3000u, 0x72057406u, 0, NEW, 0 },
    /* W18 MOVEM regs,<ea> - np after */
    { "W18", "MOVEM.L D3,(A0) on [A] and [B]",          { 0x48D0, 0x0008 }, 2, 4, 0, 0x72027402u, 0, 0, 0, 0, HELD, NEW },
    { "W18", "MOVEM.W D3,-(A0) on [B]",                 { 0x48A0, 0x1000 }, 2, 8, 0, 0x7402u, 0, 0, 0, 0, 0, NEW },
    /* W19 MOVEP Dx,d(Ay) - np after */
    { "W19", "MOVEP.W D3,0(A0) on [A]'s and [B]'s high bytes", { 0x0788, 0x0000 }, 2, 4, 0, 0x7076u, 0, 0, 0, 0, HELD, NEW },
    /* W20 PEA (An)/d16(An)/... - np before; W21 PEA abs - np after (the push is onto SSP = X + sp_off) */
    { "W20", "PEA (A0), the push on [A] and [B]",       { 0x4850 }, 1, NA, 0x72027402u, 0, 0, 0, 0, 6, HELD, HELD },
    { "W20", "PEA 0(A0), the push on [A] and [B]",      { 0x4868, 0x0000 }, 2, NA, 0x72027402u, 0, 0, 0, 0, 8, HELD, HELD },
    { "W21", "PEA $7402.W, the push on [A] and [B]",    { 0x4878, 0x7402 }, 2, NA, 0, 0, 0, 0, 0, 8, HELD, NEW },
    /* W22 LINK A3,#0 - the push of A3 on [A] and [B], np after */
    { "W22", "LINK A3,#0, the push on [A] and [B]",     { 0x4E53, 0x0000 }, 2, NA, 0, 0, 0x72027402u, 0, 0, 8, HELD, NEW },
    /* W23 BSR.W to its own sequential address, the push on [A] and [B]: flow after, both new */
    { "W23", "BSR.W *+4 (the target is X+4), the push on [A]", { 0x6100, 0x0002 }, 2, NA, 0, 0, 0, 0, 0, 8, NEW, 0 },
    /* W24 TRAP #0 whose vector is X+2 (= P+L), the frame on [A]: flow after, new */
    { "W24", "TRAP #0 into X+2, the frame on [A]",      { 0x4E40 }, 1, NA, 0, 0, 0, 0, 0, 8, NEW, 0 },
};

static void run_row(const rowcase_t *rc)
{
    uint32_t L = 2u * rc->n;
    uint32_t aA = X + L, aB = X + L + 2u;
    unsigned oldA, oldB, newA, newB, k;
    int got;

    setup_sr(0x2700u);
    prog(X, rc->w, rc->n);
    seed16(g_m, aA, OP_MOVEQ_1_D1);
    seed16(g_m, aB, OP_MOVEQ_1_D2);
    for (k = 0u; k < 6u; k++) {
        seed16(g_m, aB + 2u + 2u * k, OP_NOP);
    }
    C()->a[0] = (rc->a0_off == NA) ? rc->a0_abs : X + rc->a0_off;
    C()->a[3] = rc->a3_abs;
    C()->d[3] = rc->d3;
    C()->d[1] = 0x55555555u;
    C()->d[2] = 0x55555555u;
    if (rc->src_at != 0u) {
        seed32(g_m, rc->src_at, rc->src_val);
    }
    if (rc->sp_off != 0u) {
        C()->ssp = X + rc->sp_off;
    }
    if (!strcmp(rc->row, "W24")) {
        seed32(g_m, 0x80u, X + 2u);    /* vector 32 = TRAP #0 */
    }
    oldA = peek16(g_m, aA);
    oldB = peek16(g_m, aB);
    CHECK(step() == AM_OK, "%s %s: step 1 executes it", rc->row, rc->what);
    newA = peek16(g_m, aA);
    newB = peek16(g_m, aB);
    if (rc->expA) {
        CHECK(newA != oldA, "%s %s: the case writes [A] ($%04X -> $%04X)", rc->row, rc->what, oldA, newA);
    }
    if (rc->expB) {
        CHECK(newB != oldB, "%s %s: the case writes [B] ($%04X -> $%04X)", rc->row, rc->what, oldB, newB);
    }
    CHECK(C()->pc == aA, "%s %s: the next pc is X+L = $%06X (pc $%06X)", rc->row, rc->what, (unsigned)aA, (unsigned)C()->pc);
    (void)step();
    got = classify(cur(), oldA, newA);
    if (rc->expA) {
        CHECK(got == rc->expA, "*** T-P3 %s %s: [A] executes the %s word (executed $%04X; old $%04X, new $%04X)", rc->row, rc->what,
              kname(rc->expA), cur(), oldA, newA);
    }
    if (rc->expB) {
        (void)step();
        got = classify(cur(), oldB, newB);
        CHECK(got == rc->expB, "*** T-P3 %s %s: [B] executes the %s word (executed $%04X; old $%04X, new $%04X)", rc->row, rc->what,
              kname(rc->expB), cur(), oldB, newB);
    }
}

static void t_p3(void)
{
    size_t i;

    printf("T-P3: the order table, one or more cases per row W01-W24 (HELD/NEW as specs/order_table.md section 1 says)\n");
    for (i = 0u; i < sizeof(k_rows) / sizeof(k_rows[0]); i++) {
        run_row(&k_rows[i]);
    }
}

/* T-P1: King's Quest I's shape. NOT.W (A0)+ rewrites the displacement of the DBF that follows; the DBF branches with the OLD displacement. */
static void t_p1(void)
{
    static const uint16_t p[] = { 0x4658, 0x51C8, 0x000E };   /* NOT.W (A0)+ ; DBF D0,*+16 (target X+2+2+$E = X+$12) */

    printf("T-P1: King's Quest I's shape - NOT.W (A0)+ over the following DBF's displacement\n");
    setup_sr(0x2700u);
    prog(X, p, 3);
    C()->a[0] = X + 4u;
    C()->d[0] = 1u;
    CHECK(step() == AM_OK && peek16(g_m, X + 4u) == 0xFFF1u, "the NOT.W wrote the displacement ($000E -> $%04X)", peek16(g_m, X + 4u));
    CHECK(step() == AM_OK, "the DBF executes");
    CHECK(C()->pc == X + 0x12u, "*** T-P1: the DBF branched with the OLD displacement $000E to $%06X (pc $%06X; the new one would give $%06X)",
          (unsigned)(X + 0x12u), (unsigned)C()->pc, (unsigned)(X + 4u - 0x0Fu));
}

/* T-P2: RoboCop 3's shape - a writing instruction modifies the NEXT opcode word; the next instruction executes the held opcode. Rows W01, W03, W07. */
static void t_p2(void)
{
    static const struct { const char *row; const char *what; uint16_t op; uint32_t a0; uint32_t d3; } c[] = {
        { "W01", "ADDQ.W #1,(A0)", 0x5250, X + 2u, 0 },
        { "W03", "EOR.W D3,(A0)",  0xB750, X + 2u, 3 },
        { "W07", "NOT.B (A0) (the low byte)", 0x4610, X + 3u, 0 },
    };
    size_t i;

    printf("T-P2: RoboCop 3's shape - an instruction rewrites the next opcode; the held opcode executes\n");
    for (i = 0u; i < sizeof(c) / sizeof(c[0]); i++) {
        setup_sr(0x2700u);
        seed16(g_m, X, c[i].op);
        seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
        seed16(g_m, X + 4u, OP_NOP);
        C()->a[0] = c[i].a0;
        C()->d[3] = c[i].d3;
        C()->d[1] = 0x55555555u;
        CHECK(step() == AM_OK && peek16(g_m, X + 2u) != OP_MOVEQ_1_D1, "%s %s rewrote the next opcode ($7201 -> $%04X)", c[i].row, c[i].what,
              peek16(g_m, X + 2u));
        (void)step();
        CHECK(cur() == OP_MOVEQ_1_D1 && C()->d[1] == 1u, "*** T-P2 %s %s: the next instruction is the held MOVEQ #1,D1 (executed $%04X, D1 $%08X)",
              c[i].row, c[i].what, cur(), (unsigned)C()->d[1]);
    }
}

/* T-P4: the L == 2 propagation. A held [B] survives an intervening instruction without an extension word; after a one-extension-word
 * instruction the next word is fresh, and that instruction's own extension word 1 is the held one. */
static void t_p4(void)
{
    static const struct { const char *what; uint16_t mid; } c[] = {
        { "NOP", 0x4E71 }, { "ADDQ.L #1,D3", 0x5283 }, { "BVS.B *+4 not taken", 0x6902 },
    };
    size_t i;

    printf("T-P4: the L == 2 propagation\n");
    for (i = 0u; i < sizeof(c) / sizeof(c[0]); i++) {
        setup_sr(0x2700u);
        seed16(g_m, X, 0x5250);             /* ADDQ.W #1,(A0), A0 = X+4: [B] */
        seed16(g_m, X + 2u, c[i].mid);
        seed16(g_m, X + 4u, OP_MOVEQ_1_D2);
        seed16(g_m, X + 6u, OP_NOP);
        C()->a[0] = X + 4u;
        CHECK(step() == AM_OK && step() == AM_OK && cur() == c[i].mid, "ADDQ.W #1,(A0) on X+4, then %s", c[i].what);
        (void)step();
        CHECK(cur() == OP_MOVEQ_1_D2, "*** T-P4 %s: the held word survives it: X+4 executes $7401, not the new $7402 (executed $%04X)", c[i].what,
              cur());
    }
    /* a one-extension-word instruction: its extension word 1 is the held one, the word after it is fresh */
    setup_sr(0x2700u);
    seed16(g_m, X, 0xD990);                 /* ADD.L D4,(A0), A0 = X+4: the MOVE's immediate and the word after it */
    seed16(g_m, X + 2u, 0x363C);            /* MOVE.W #imm,D3 */
    seed16(g_m, X + 4u, 0x1234);
    seed16(g_m, X + 6u, OP_MOVEQ_1_D1);
    seed16(g_m, X + 8u, OP_NOP);
    C()->a[0] = X + 4u;
    C()->d[4] = 0x00010001u;
    C()->d[3] = 0u;
    CHECK(step() == AM_OK && peek16(g_m, X + 4u) == 0x1235u && peek16(g_m, X + 6u) == 0x7202u, "ADD.L wrote the immediate and the word after it");
    (void)step();
    CHECK(C()->d[3] == 0x1234u, "*** T-P4 ext: MOVE.W #imm,D3 takes its extension word 1 from the queue: D3 = $1234, not $1235 (D3 $%08X)",
          (unsigned)C()->d[3]);
    (void)step();
    CHECK(cur() == 0x7202u, "*** T-P4 ext: after a one-extension-word instruction the next word is fresh: $7202 executes (executed $%04X)", cur());
}

/* T-P5: a flow change never executes a word held from before it. The writer at X rewrites X+4; the flow at X+2 lands on X+4. */
static void t_p5(void)
{
    static const struct { const char *what; uint16_t op; int kind; } c[] = {
        { "JMP (A2)", 0x4ED2, 0 }, { "RTS", 0x4E75, 1 }, { "RTR", 0x4E77, 2 }, { "RTE", 0x4E73, 3 },
    };
    size_t i;

    printf("T-P5: every flow change refills (JMP, RTS, RTR, RTE landing on a word the queue would hold; BSR in T-P3 W23; DBcc below)\n");
    for (i = 0u; i < sizeof(c) / sizeof(c[0]); i++) {
        setup_sr(0x2700u);
        seed16(g_m, X, 0x5250);
        seed16(g_m, X + 2u, c[i].op);
        seed16(g_m, X + 4u, OP_MOVEQ_1_D2);
        seed16(g_m, X + 6u, OP_NOP);
        C()->a[0] = X + 4u;
        C()->a[2] = X + 4u;
        if (c[i].kind == 1) { C()->ssp = 0x3FFCu; seed32(g_m, 0x3FFCu, X + 4u); }
        if (c[i].kind == 2) { C()->ssp = 0x3FFAu; seed16(g_m, 0x3FFAu, 0x0000u); seed32(g_m, 0x3FFCu, X + 4u); }
        if (c[i].kind == 3) { C()->ssp = 0x3FFAu; seed16(g_m, 0x3FFAu, 0x2700u); seed32(g_m, 0x3FFCu, X + 4u); }
        CHECK(step() == AM_OK && step() == AM_OK && C()->pc == X + 4u, "%s lands on X+4", c[i].what);
        (void)step();
        CHECK(cur() == 0x7402u, "*** T-P5 %s: the word at the target is read after the flow: $7402 executes (executed $%04X)", c[i].what, cur());
    }
    /* DBcc refills in all three outcomes (spec section 4 as corrected; order_table section 3): the condition-true fall-through */
    {
        static const uint16_t p[] = { 0x50C8, 0x0010, OP_MOVEQ_1_D1, OP_NOP };   /* DBT D0,... : the condition is true, falls through */
        setup_sr(0x2700u);
        prog(X, p, 4);
        CHECK(step() == AM_OK && C()->pc == X + 4u, "DBT falls through to X+4");
        CHECK(PQ_VALID(C()) == 0u, "*** T-P5 DBcc: the fall-through leaves no word held (pq_valid %u)", PQ_VALID(C()));
    }
    /* A TAKEN Bcc discards the queue (spec section 4, the flow row; added at Gate 3 with mutant M1b, recorded in docs/gate3_record.txt: the first
     * version had no taken Bcc). A Bcc.B cannot land on P + 2 (displacement 0 is the word form), so no stale word can be shown executing; the
     * queue state is checked, as for DBcc. The word form lands on its own sequential address: it must not look sequential. */
    {
        static const uint16_t p[] = { 0x6402, OP_MOVEQ_1_D1, OP_MOVEQ_1_D2, OP_NOP };   /* BCC.B *+4: C is clear, taken to X+4 */
        setup_sr(0x2700u);
        prog(X, p, 4);
        CHECK(step() == AM_OK && C()->pc == X + 4u, "BCC.B *+4 taken to X+4");
        CHECK(PQ_VALID(C()) == 0u, "*** T-P5 Bcc.B taken: no word held after it (pq_valid %u)", PQ_VALID(C()));
    }
    {
        static const uint16_t p[] = { 0x6400, 0x0002, OP_MOVEQ_1_D2, OP_NOP };            /* BCC.W *+4: taken to X+4 = P + L */
        setup_sr(0x2700u);
        prog(X, p, 4);
        CHECK(step() == AM_OK && C()->pc == X + 4u, "BCC.W *+4 taken to X+4, its own sequential address");
        CHECK(PQ_VALID(C()) == 0u, "*** T-P5 Bcc.W taken to P+L: no word held, it does not look sequential (pq_valid %u)", PQ_VALID(C()));
    }
}

/* T-P5j: JSR, WinUAE's and the MAME vectors' order (his answer): the target's FIRST word is read BEFORE the push, the second after it. The
 * stack is right above the target, so the push overwrites both of the target's first two words. */
static void t_p5j(void)
{
    static const uint32_t T = 0x2000u;

    printf("T-P5j: JSR whose push overwrites the target (the stack directly above it): the first word is the OLD one, the second the NEW one\n");
    setup_sr(0x2700u);
    seed16(g_m, X, 0x4E90);                 /* JSR (A0) */
    seed16(g_m, T, OP_MOVEQ_1_D1);
    seed16(g_m, T + 2u, OP_MOVEQ_1_D2);
    seed16(g_m, T + 4u, OP_NOP);
    C()->a[0] = T;
    C()->ssp = T + 4u;
    CHECK(step() == AM_OK && C()->pc == T && peek32(g_m, T) == X + 2u, "JSR (A0) pushed the return address $%08X onto the target", (unsigned)(X + 2u));
    (void)step();
    CHECK(cur() == OP_MOVEQ_1_D1, "*** T-P5j: the target's first word is the one read before the push: $7201 executes (executed $%04X; pushed $%04X)",
          cur(), peek16(g_m, T));
    (void)step();
    CHECK(cur() == (unsigned)((X + 2u) & 0xFFFFu), "*** T-P5j: the target's second word is read after the push: $%04X executes (executed $%04X)",
          (unsigned)((X + 2u) & 0xFFFFu), cur());
}

/* T-P6: exception entry and the SR change discard the queue. */
static void t_p6(void)
{
    printf("T-P6: exception entry and status-register change\n");
    /* the frame over the handler at P+L: line A, divide by zero */
    {
        setup_sr(0x2700u);
        seed16(g_m, X, 0xA000);
        seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
        seed16(g_m, X + 4u, OP_MOVEQ_1_D2);
        seed32(g_m, 0x28u, X + 2u);
        C()->ssp = X + 8u;
        CHECK(step() == AM_OK && C()->pc == X + 2u, "line A into X+2, the frame over it");
        (void)step();
        CHECK(cur() == 0x2700u, "*** T-P6 line A: the handler's first word is the frame's (SR $2700), not the held $7201 (executed $%04X)", cur());
    }
    {
        setup_sr(0x2700u);
        seed16(g_m, X, 0x80FC); seed16(g_m, X + 2u, 0x0000);   /* DIVU #0,D0 */
        seed16(g_m, X + 4u, OP_MOVEQ_1_D1);
        seed32(g_m, 0x14u, X + 4u);
        C()->ssp = X + 10u;
        CHECK(step() == AM_OK && C()->pc == X + 4u, "divide by zero into X+4, the frame over it");
        (void)step();
        CHECK(cur() == 0x2700u, "*** T-P6 divide by zero: the handler's first word is the frame's, not the held $7201 (executed $%04X)", cur());
    }
    /* a traced NOP whose trace vector is X+2 */
    {
        setup_sr(0xA700u);
        seed16(g_m, X, OP_NOP);
        seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
        seed32(g_m, 0x24u, X + 2u);
        C()->ssp = X + 8u;
        CHECK(step() == AM_OK && step() == AM_OK && C()->pc == X + 2u, "a traced NOP, then the trace entry into X+2");
        (void)step();
        CHECK(cur() == 0xA700u, "*** T-P6 trace: the handler's first word is the frame's (SR $A700), not the held $7201 (executed $%04X)", cur());
    }
    /* an interrupt whose autovector is the return address: requested after the first instruction, so its entry follows a step that held X+2 */
    {
        unsigned n;
        setup_sr(0x2000u);
        seed16(g_m, X, OP_NOP);
        seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
        seed16(g_m, X + 4u, OP_NOP); seed16(g_m, X + 6u, OP_NOP);
        seed32(g_m, 0x6Cu, X + 2u);
        C()->ssp = X + 8u;
        CHECK(step() == AM_OK && C()->pc == X + 2u, "NOP; the queue holds X+2");
        chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, 0xC020u);
        chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x8020u);
        for (n = 0u; n < 8u && peek16(g_m, X + 2u) == OP_MOVEQ_1_D1; n++) {
            (void)step();
        }
        CHECK(peek16(g_m, X + 2u) != OP_MOVEQ_1_D1 && C()->pc == X + 2u, "the level-3 entry into X+2 after %u step(s), the frame over it (pc $%06X)", n,
              (unsigned)C()->pc);
        chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x0020u);
        chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, 0x0020u);
        (void)step();
        CHECK(cur() == 0x2000u, "*** T-P6 interrupt: the handler's first word is the frame's (SR $2000), not the held $7201 (executed $%04X)", cur());
    }
    /* TRAP #0 whose vector is P+L (the "trap into the next instruction" idiom) is T-P3's W24 case; here without the frame over it */
    {
        setup_sr(0x2700u);
        seed16(g_m, X, 0x4E40);
        seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
        seed32(g_m, 0x80u, X + 2u);
        CHECK(step() == AM_OK && C()->pc == X + 2u, "TRAP #0 into X+2 = P+L");
        CHECK(PQ_VALID(C()) == 0u, "*** T-P6 TRAP to P+L: the entry leaves no word held, it does not look sequential (pq_valid %u)", PQ_VALID(C()));
    }
    /* MOVE <ea>,SR and MOVE <ea>,CCR with no extension word: the next word is re-read after the update (his "SR come WinUAE") */
    {
        static const struct { const char *what; uint16_t op; } c[] = { { "MOVE D3,SR", 0x46C3 }, { "MOVE D3,CCR", 0x44C3 } };
        size_t i;
        for (i = 0u; i < 2u; i++) {
            setup_sr(0x2700u);
            seed16(g_m, X, 0x5250);          /* ADDQ.W #1,(A0), A0 = X+4 */
            seed16(g_m, X + 2u, c[i].op);
            seed16(g_m, X + 4u, OP_MOVEQ_1_D2);
            seed16(g_m, X + 6u, OP_NOP);
            C()->a[0] = X + 4u;
            C()->d[3] = 0x2700u;
            CHECK(step() == AM_OK && step() == AM_OK && C()->pc == X + 4u, "ADDQ.W on X+4, then %s", c[i].what);
            (void)step();
            CHECK(cur() == 0x7402u, "*** T-P6 %s: the word after it is re-read after the update: $7402 executes (executed $%04X)", c[i].what, cur());
        }
    }
    /* RoboCop 3's trace-decrypt shape: SR <- $A700 sets T; a traced NOP; the handler rewrites the word at the stacked PC; RTE refetches it */
    {
        static const uint16_t p[] = { 0x46FC, 0xA700, OP_NOP, OP_MOVEQ_1_D1, OP_NOP };
        static const uint16_t h[] = { 0x266F, 0x0002, 0x36BC, 0x7205, 0x4E73 };   /* MOVEA.L 2(A7),A3 ; MOVE.W #$7205,(A3) ; RTE */
        setup_sr(0x2700u);
        prog(X, p, 5);
        prog(0x2000u, h, 5);
        seed32(g_m, 0x24u, 0x2000u);
        CHECK(step() == AM_OK && C()->sr == 0xA700u, "MOVE #$A700,SR sets T");
        CHECK(step() == AM_OK && step() == AM_OK && C()->pc == 0x2000u, "the traced NOP, then the trace entry");
        CHECK(step() == AM_OK && step() == AM_OK && step() == AM_OK && C()->pc == X + 6u && peek16(g_m, X + 6u) == 0x7205u,
              "the handler rewrote the word at the stacked PC and RTE returned to it");
        (void)step();
        CHECK(cur() == 0x7205u, "*** T-P6 RoboCop 3 trace shape: the word executed after the RTE is the NEW one (executed $%04X)", cur());
    }
}

/* T-P7: reset, and the RESET instruction (the AHRM's ColdReboot: "reset / jmp (a0) ;CPU Prefetch executes this", node02E3). */
static void t_p7(void)
{
    static unsigned char img[0x10000];
    am_cpu_t cpu;
    am_memory_t *mem;

    printf("T-P7: reset, and the RESET instruction keeps its held word across the pulse (ColdReboot)\n");
    memset(&cpu, 0xA5, sizeof cpu);
    CHECK(am_cpu_init(&cpu) == AM_OK && PQ_VALID(&cpu) == 0u, "*** T-P7: am_cpu_init leaves no word held (pq_valid %u)", PQ_VALID(&cpu));
    mem = calloc(1u, sizeof *mem);
    if (mem == NULL) { exit(2); }
    (void)am_memory_init(mem);
    {
        unsigned char v[8];
        rom_vectors(v, R0586_SSP, X);
        (void)am_memory_load_rom(mem, v, 8u);
    }
    PQ_SET(&cpu, X, OP_NOP, OP_NOP, 3u);
    CHECK(am_cpu_reset(&cpu, mem) == AM_OK && PQ_VALID(&cpu) == 0u, "*** T-P7: am_cpu_reset leaves no word held (pq_valid %u)", PQ_VALID(&cpu));
    free(mem);

    /* RESET at $1000, JMP (A0) at $1002; after the pulse the overlay is back and $1002 is ROM ($7E07 = MOVEQ #7,D7) */
    memset(img, 0, sizeof img);
    rom_vectors(img, R0586_SSP, X);
    rom_word(img, 0x1002u, 0x7E07);
    rom_word(img, 0x0010u, OP_NOP);
    setup_sr(0x2700u);
    (void)am_memory_load_rom(&g_m->memory, img, sizeof img);
    seed16(g_m, X, 0x4E70);                 /* RESET */
    seed16(g_m, X + 2u, 0x4ED0);            /* JMP (A0) */
    C()->a[0] = 0xFC0010u;
    C()->d[7] = 0u;
    CHECK(step() == AM_OK && g_m->memory.overlay != 0, "RESET: the CIAs reset, the overlay is back (overlay %d)", g_m->memory.overlay);
    (void)step();
    CHECK(cur() == 0x4ED0u && C()->pc == 0xFC0010u && C()->d[7] == 0u,
          "*** T-P7 ColdReboot: the JMP held across the reset pulse executes (executed $%04X, pc $%06X, D7 $%08X)", cur(), (unsigned)C()->pc,
          (unsigned)C()->d[7]);

    /* The address check (spec section 3; added at Gate 3 with mutant M6): a word held for one address is never used at another. The pc is moved by
     * hand after a NOP has left the queue holding X+2; the instruction at the new pc is read fresh. */
    {
        static const uint16_t p[] = { OP_NOP, OP_MOVEQ_1_D1, OP_NOP };
        setup_sr(0x2700u);
        prog(X, p, 3);
        seed16(g_m, X + 0x100u, OP_MOVEQ_1_D2);
        CHECK(step() == AM_OK && C()->pc == X + 2u, "NOP; the queue holds X+2");
        C()->pc = X + 0x100u;
        (void)step();
        CHECK(cur() == OP_MOVEQ_1_D2, "*** T-P7 the pc moved by hand: the word held for X+2 is not used at X+$100 (executed $%04X)", cur());
    }
}

/* T-P8: the overlay, no special case (his "a: nessun caso speciale (Recommended)"). Code executed from ROM through the overlay dismisses it with a
 * CIA-A port write; the word already held (ROM) executes; the word after it (MOVE: np after) is read in the new map (chip). */
static void t_p8(void)
{
    static unsigned char img[0x10000];

    printf("T-P8: the overlay dismissed by code below $40000: the held word is the OLD (ROM) one, the next comes from the new map\n");
    memset(img, 0, sizeof img);
    rom_vectors(img, R0586_SSP, X);
    rom_word(img, 0x1000u, 0x1283);         /* MOVE.B D3,(A1) - A1 = $BFE001 (CIA-A PRA), D3 = 2: OVL low */
    rom_word(img, 0x1002u, OP_MOVEQ_1_D1);
    rom_word(img, 0x1004u, OP_MOVEQ_1_D2);
    rom_word(img, 0x1006u, OP_NOP);
    if (g_m != NULL) { free(g_m); }
    g_m = new_machine();
    (void)am_memory_load_rom(&g_m->memory, img, sizeof img);
    CHECK(am_machine_reset(g_m) == AM_OK && g_m->memory.overlay != 0 && C()->pc == X, "reset with the overlay up, pc $%06X", (unsigned)C()->pc);
    park_copper(g_m);
    seed16(g_m, 0x1002u, 0x7202);           /* chip RAM under the overlay */
    seed16(g_m, 0x1004u, 0x7402);
    seed16(g_m, 0x1006u, OP_NOP);
    (void)am_memory_write8(&g_m->memory, 0xBFE001u, 0x01u);   /* PRA bit 0 = 1, then DDRA bits 0-1 outputs: OVL stays high */
    (void)am_memory_write8(&g_m->memory, 0xBFE201u, 0x03u);
    CHECK(g_m->memory.overlay != 0, "CIA-A drives OVL high");
    C()->a[1] = 0xBFE001u;
    C()->d[3] = 0x02u;
    CHECK(step() == AM_OK && g_m->memory.overlay == 0, "MOVE.B D3,(A1) dismissed the overlay");
    (void)step();
    CHECK(cur() == OP_MOVEQ_1_D1, "*** T-P8: the held word is the ROM's $7201, not chip's $7202 (executed $%04X)", cur());
    (void)step();
    CHECK(cur() == 0x7402u, "*** T-P8: the word after it is read in the new map: chip's $7402 (executed $%04X)", cur());
}

/* T-P9a: a failed step (status != AM_OK) leaves the queue byte-identical (ADR-0015 D6's retried step). CPU-level: the memory refuses. */
static void t_p9a(void)
{
    am_cpu_t cpu, before;
    am_memory_t *mem = calloc(1u, sizeof *mem);
    am_status_t st;

    printf("T-P9a: a failed step leaves the queue byte-identical\n");
    if (mem == NULL) { exit(2); }
    (void)am_memory_init(mem);
    (void)am_cpu_init(&cpu);
    cpu.pc = X;
    cpu.sr = 0x2700u;
    cpu.ssp = R0586_SSP;
    (void)am_memory_storage_write16(mem, X, OP_NOP);
    (void)am_memory_storage_write16(mem, X + 2u, 0x0643);    /* ADDI.W #1,D3 */
    (void)am_memory_storage_write16(mem, X + 4u, 0x0001);
    CHECK(am_cpu_execute_instruction(&cpu, mem) == AM_OK && cpu.pc == X + 2u, "NOP executes; the queue holds X+2");
    CHECK(PQ_VALID(&cpu) == 3u && PQ_PC(&cpu) == X + 2u, "*** T-P9a: both words held for X+2 (pq_valid %u, pq_pc $%06X)", PQ_VALID(&cpu), PQ_PC(&cpu));
    before = cpu;
    mem->initialized = 0;                    /* the memory refuses: the extension read of ADDI fails */
    st = am_cpu_execute_instruction(&cpu, mem);
    mem->initialized = 1;
    CHECK(st != AM_OK, "the step fails (status %d)", (int)st);
    before.cur_opcode = cpu.cur_opcode;      /* written ahead of dispatch on the base too (R0565, ADR-0011 A1); not the queue */
    CHECK(memcmp(&before, &cpu, sizeof cpu) == 0, "*** T-P9a: the cpu, queue included, is byte-identical after the failed step");
    CHECK(PQ_HAVE && PQ_VALID(&cpu) == 3u && PQ_PC(&cpu) == X + 2u && PQ_W(&cpu, 0) == 0x0643u && PQ_W(&cpu, 1) == 0x0001u,
          "*** T-P9a: the queue is unchanged (pq_valid %u pq_pc $%06X w $%04X $%04X)", PQ_VALID(&cpu), PQ_PC(&cpu), PQ_W(&cpu, 0), PQ_W(&cpu, 1));
    CHECK(am_cpu_execute_instruction(&cpu, mem) == AM_OK && cpu.d[3] == 1u, "the retried step succeeds (D3 $%08X)", (unsigned)cpu.d[3]);
    free(mem);
}

/* T-P9b: an Address Error on an operand is an exception entry: the queue is discarded, the handler's first word read fresh. */
static void t_p9b(void)
{
    printf("T-P9b: an operand Address Error discards the queue\n");
    setup_sr(0x2700u);
    seed16(g_m, X, 0x3083);                 /* MOVE.W D3,(A0), A0 odd */
    seed16(g_m, X + 2u, OP_MOVEQ_1_D1);
    seed32(g_m, 0x0Cu, X + 2u);             /* vector 3 = X+2 */
    C()->a[0] = 0x3001u;
    C()->ssp = X + 16u;                     /* the 7-word group 0 frame over X+2..X+15 */
    unsigned fw;
    CHECK(step() == AM_OK && C()->pc == X + 2u && peek16(g_m, X + 2u) != OP_MOVEQ_1_D1, "the Address Error entry into X+2, the frame over it");
    fw = peek16(g_m, X + 2u);
    (void)step();
    CHECK(cur() == fw, "*** T-P9b: the handler's first word is the frame's $%04X, not the held $7201 (executed $%04X)", fw, cur());
}

/* T-P3f: a word is held only for a storage-class address (spec section 2): at the end of chip RAM's window the word after is in the
 * DEVICE window ($200000) and is not held. */
static void t_p3f(void)
{
    printf("T-P3f: no word is held for an address outside chip, slow and ROM\n");
    setup_sr(0x2700u);
    seed16(g_m, 0x1FFFFAu, OP_NOP);
    seed16(g_m, 0x1FFFFCu, OP_NOP);
    seed16(g_m, 0x1FFFFEu, OP_NOP);
    C()->pc = 0x1FFFFAu;
    CHECK(step() == AM_OK && C()->pc == 0x1FFFFCu, "NOP at $1FFFFA");
    CHECK(PQ_VALID(C()) == 3u, "*** T-P3f: $1FFFFC and $1FFFFE (chip) are held (pq_valid %u)", PQ_VALID(C()));
    CHECK(step() == AM_OK && C()->pc == 0x1FFFFEu, "NOP at $1FFFFC");
    CHECK(PQ_VALID(C()) == 1u && PQ_PC(C()) == 0x1FFFFEu, "*** T-P3f: $1FFFFE is held, $200000 (DEVICE) is not (pq_valid %u pq_pc $%06X)",
          PQ_VALID(C()), PQ_PC(C()));
}

int main(void)
{
    printf("R0586 test_prefetch_queue - %s\n", TREE_NAME);
    t_p1();
    t_p2();
    t_p3();
    t_p3f();
    t_p4();
    t_p5();
    t_p5j();
    t_p6();
    t_p7();
    t_p8();
    t_p9a();
    t_p9b();
    free(g_m);
    return r0586_finish("test_prefetch_queue");
}
