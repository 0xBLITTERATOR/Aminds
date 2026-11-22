/*
 * test_games_e_ae_pc.c - R0565 E (Shinobi): a data-access Address Error stacks, as its program counter, the address of the
 * first instruction word not yet consumed - X + 2 + E, E the extension bytes consumed before the faulting access (ADR-0011
 * Amendment A1, CC-47, RATIFIED 2026-11-22; his E-1 a; releases/R0565_Games_Corrections/specs/spec.md section E).
 *
 * A CPU bench: am_cpu_t and a bare am_memory_t (no bus), the shape of tests/machine/test_cpu_address_error.c. X = $001000,
 * SSP = $004000, every vector v at $6000 + 4v (vector 3, the Address Error, at $0C = $0000600C), so an exception taken is
 * identified by the pc it leaves. The frame after the fault: SSP = $003FF2; SSW at $3FF2, access address $3FF4, IR $3FF8,
 * SR $3FFA, PC $3FFC.
 *
 * THREE PARTS:
 *   T-E1..T-E16 and the companion: the spec's table, each case's stacked PC, SSW, address and IR.
 *   T-E-LEN: every opcode 0..$FFFF that this classifier (written from the MC68000 opcode map, PRM/UM; the classes below)
 *     puts in the set that CAN raise a data Address Error, and that the dispatcher decodes (an execution that raises vector 4
 *     is "not decoded", except $4AFC), executed once with every operand even: ae_consumed_bytes(op, 1) equals cpu.pc - X for
 *     every non-flow-control opcode; for MOVE/MOVEA ae_consumed_bytes(op, 0) equals 2 + the source operand's extension
 *     bytes; flow-control opcodes are checked against the table's explicit lengths. ae_consumed_bytes is static in am_cpu.c:
 *     it is read through the primitive, by a direct am_cpu_raise_address_error with cur_opcode = op and pc = X (stacked PC -
 *     X), which is exactly the value the frame carries.
 *   T-E-PREMISE: every opcode of the set executed with its ACCESSED memory operand odd (or the stack pointer odd, in user
 *     mode with an even SSP, for the implicit stack forms; MOVE/MOVEA an odd source and, for MOVE, an odd destination): the
 *     Address Error is raised; the stacked PC is X + ae_consumed_bytes(op, is_write) with is_write = ((SSW & $10) == 0); and
 *     the SSW and the access address equal the BASE tree's for the same case, field by field. The base's frames are the
 *     recorded file e_premise_base.txt, produced by THIS SOURCE built with -DR0565_BASE against the base library
 *     (`test_games_e_ae_pc premise-dump`); see the header of that file.
 *
 * Fail-first: every table case but T-E14 FAILS on the base (it stacks X); T-E-LEN fails on the base (the direct call stacks
 * X + 0). T-E-PREMISE holds on the base too, as a premise about the code should: there the stacked PC is X and the direct
 * call's X + 0 agrees; its record IS the base's frames.
 */
#include "r0565_common.h"

#define X        0x00001000u
#define SSP0     0x00004000u
#define USP0     0x00005000u
#define HV(v)    (0x00006000u + 4u * (uint32_t)(v))

static am_cpu_t g_cpu;
static am_memory_t g_mem;

static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_mem, a, v); }
static void w32(uint32_t a, uint32_t v) { (void)am_memory_storage_write32(&g_mem, a, v); }
static uint16_t r16(uint32_t a) { uint16_t v = 0xEEEEu; (void)am_memory_storage_read16(&g_mem, a, &v); return v; }
static uint32_t r32(uint32_t a) { uint32_t v = 0xEEEEEEEEu; (void)am_memory_storage_read32(&g_mem, a, &v); return v; }

static void fill(uint32_t from, uint32_t to, uint16_t v)
{
    uint32_t a;

    for (a = from; a < to; a += 2u) {
        w16(a, v);
    }
}

/* The bench, re-seeded for every case: vectors, the stack and data regions, the program. */
static void bench(uint16_t fillv)
{
    unsigned v;

    if (!g_mem.initialized) {
        (void)am_memory_init(&g_mem);
        (void)am_memory_set_overlay(&g_mem, 0);
    }
    for (v = 2u; v < 256u; v++) {
        w32(4u * v, HV(v));
    }
    fill(0x0000u, 0x0008u, fillv);          /* abs.W $0002's word (vector 0/1, never taken here) */
    fill(X, X + 0x40u, fillv);
    fill(0x2F00u, 0x3120u, fillv);
    fill(0x3F00u, 0x4020u, fillv);
    fill(0x4F00u, 0x5020u, fillv);
    fill(0x10000u, 0x10020u, fillv);
    fill(0x20000u, 0x20020u, fillv);
    memset(&g_cpu, 0, sizeof(g_cpu));
    (void)am_cpu_init(&g_cpu);
    g_cpu.pc = X;
    g_cpu.sr = 0x2700u;
    g_cpu.ssp = SSP0;
    g_cpu.usp = USP0;
}

typedef struct { uint16_t ssw; uint32_t addr; uint16_t ir; uint16_t sr; uint32_t pc; int taken; uint32_t ssp; } frame_t;

static frame_t frame(void)
{
    frame_t f;

    memset(&f, 0, sizeof(f));
    f.taken = (g_cpu.pc == HV(3));
    f.ssp = g_cpu.ssp;
    f.ssw = r16(g_cpu.ssp);
    f.addr = r32(g_cpu.ssp + 2u);
    f.ir = r16(g_cpu.ssp + 6u);
    f.sr = r16(g_cpu.ssp + 8u);
    f.pc = r32(g_cpu.ssp + 10u);
    return f;
}

static frame_t run_prog(const uint16_t *words, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        w16(X + 2u * i, words[i]);
    }
    (void)am_cpu_execute_instruction(&g_cpu, &g_mem);
    return frame();
}

/* ae_consumed_bytes(op, is_write), read through the primitive: a direct data-access raise at pc = X. */
static int ae_bytes(uint16_t op, int is_write)
{
    am_cpu_t save = g_cpu;
    uint32_t pc;

    g_cpu.pc = X;
    g_cpu.ssp = SSP0;
    g_cpu.sr = 0x2700u;
    SET_CPU_CUR_OPCODE(&g_cpu, op);
    (void)am_cpu_raise_address_error(&g_cpu, &g_mem, 0x00001001u, 5u, (uint8_t)(is_write ? 1u : 0u), 0u);
    pc = r32(SSP0 - 14u + 10u);
    g_cpu = save;
    return (int)(pc - X);
}

/* ================================================================ the table */
static void tcase(const char *id, const uint16_t *wds, unsigned n, uint32_t a0, uint32_t a1, uint16_t sr, uint32_t usp,
                  uint32_t want_pc, int want_ssw, int want_addr)
{
    frame_t f;

    bench(0x0002u);
    g_cpu.a[0] = a0;
    g_cpu.a[1] = a1;
    g_cpu.sr = sr;
    if (usp != 0u) {
        g_cpu.usp = usp;
    }
    f = run_prog(wds, n);
    CHECK(f.taken && f.ssp == 0x3FF2u, "%s: the Address Error is taken, SSP $%06X (pc $%06X)", id, (unsigned)f.ssp,
          (unsigned)g_cpu.pc);
    CHECK(f.pc == want_pc, "*** %s: stacked PC $%06X (expected $%06X)", id, (unsigned)f.pc, (unsigned)want_pc);
    CHECK(f.ir == 0x0000u, "%s: IR is the placeholder $0000", id);
    if (want_ssw >= 0) {
        CHECK(f.ssw == (uint16_t)want_ssw, "%s: SSW $%04X (expected $%04X)", id, f.ssw, (unsigned)want_ssw);
    }
    if (want_addr >= 0) {
        CHECK(f.addr == (uint32_t)want_addr, "%s: access address $%08X (expected $%08X)", id, (unsigned)f.addr,
              (unsigned)want_addr);
    }
}

static void t_table(void)
{
    printf("T-E1..T-E16: the stacked PC of the spec's table\n");
    { static const uint16_t p[] = { 0x4AB8u, 0x0001u };
      tcase("T-E1 TST.L $0001.W", p, 2, 0x3000u, 0x3000u, 0x2700u, 0u, 0x1004u, 0x0015, 0x00000001); }
    { static const uint16_t p[] = { 0x4A79u, 0x0000u, 0x1001u };
      tcase("T-E2 TST.W $00001001.L", p, 3, 0x3000u, 0x3000u, 0x2700u, 0u, 0x1006u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x4A50u };
      tcase("T-E3 TST.W (A0)", p, 1, 0x1001u, 0x3000u, 0x2700u, 0u, 0x1002u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x4A68u, 0x0000u };
      tcase("T-E4 TST.W (d16,A0)", p, 2, 0x1001u, 0x3000u, 0x2700u, 0u, 0x1004u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x4A70u, 0x0000u };
      bench(0x0002u);
      tcase("T-E5 TST.W (d8,A0,D0.W)", p, 2, 0x1001u, 0x3000u, 0x2700u, 0u, 0x1004u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0xB07Au, 0x0001u };
      tcase("T-E6 CMP.W (d16,PC),D0", p, 2, 0x3000u, 0x3000u, 0x2700u, 0u, 0x1004u, 0x0016, 0x00001003); }
    { static const uint16_t p[] = { 0x2379u, 0x0000u, 0x1001u, 0x0010u };
      tcase("T-E7 MOVE.L $00001001.L,(d16,A1) source fault", p, 4, 0x3000u, 0x3000u, 0x2700u, 0u, 0x1006u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x2340u, 0x0000u };
      tcase("T-E8 MOVE.L D0,(d16,A1)", p, 2, 0x3000u, 0x1001u, 0x2700u, 0u, 0x1004u, 0x0005, 0x00001001); }
    { static const uint16_t p[] = { 0x23F9u, 0x0000u, 0x2000u, 0x0000u, 0x1001u };
      tcase("T-E9 MOVE.L $00002000.L,$00001001.L dest fault (the 10-byte case)", p, 5, 0x3000u, 0x3000u, 0x2700u, 0u, 0x100Au,
            0x0005, 0x00001001); }
    { static const uint16_t p[] = { 0x4CE8u, 0x00FFu, 0x0000u };
      tcase("T-E10 MOVEM.L (d16,A0),D0-D7", p, 3, 0x1001u, 0x3000u, 0x2700u, 0u, 0x1006u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x4E90u };
      tcase("T-E11 JSR (A0), user mode, USP odd", p, 1, 0x2000u, 0x3000u, 0x0000u, 0x4001u, 0x1002u, 0x0001, -1); }
    { static const uint16_t p[] = { 0x4E75u };
      tcase("T-E11 RTS, user mode, USP odd", p, 1, 0x3000u, 0x3000u, 0x0000u, 0x4001u, 0x1002u, 0x0011, 0x00004001); }
    { static const uint16_t p[] = { 0x4868u, 0x0000u };
      tcase("T-E12 PEA (d16,A0), user mode, USP odd", p, 2, 0x3000u, 0x3000u, 0x0000u, 0x4001u, 0x1004u, 0x0001, -1); }
    { static const uint16_t p[] = { 0x4E56u, 0xFFFCu };
      tcase("T-E12 LINK A6,#-4, user mode, USP odd", p, 2, 0x3000u, 0x3000u, 0x0000u, 0x4001u, 0x1004u, 0x0001, -1); }
    { static const uint16_t p[] = { 0x6100u, 0x0010u };
      tcase("T-E12 BSR.W, user mode, USP odd", p, 2, 0x3000u, 0x3000u, 0x0000u, 0x4001u, 0x1004u, 0x0001, -1); }
    { static const uint16_t p[] = { 0xB348u };
      tcase("T-E13 CMPM.W (A0)+,(A1)+, A1 odd", p, 1, 0x3000u, 0x1001u, 0x2700u, 0u, 0x1002u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0xD348u };
      tcase("T-E13 ADDX.W -(A0),-(A1), A0 odd", p, 1, 0x1003u, 0x3000u, 0x2700u, 0u, 0x1002u, 0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x0690u, 0x0000u, 0x0001u };
      tcase("T-E16 ADDI.L #1,(A0), A0 odd (the immediates row's long case)", p, 3, 0x1001u, 0x3000u, 0x2700u, 0u, 0x1006u,
            0x0015, 0x00001001); }
    { static const uint16_t p[] = { 0x2300u };
      tcase("companion MOVE.L D0,-(A1), A1 = $1003 (R0382's +2 address rule unchanged)", p, 1, 0x3000u, 0x1003u, 0x2700u, 0u,
            0x1002u, 0x0005, 0x00001001); }
    {
        static const uint16_t p[] = { 0x4EF8u, 0x1001u };
        frame_t f;

        printf("T-E14: JMP $1001.W, then the next execution (the instruction-fetch case, unchanged)\n");
        bench(0x0002u);
        f = run_prog(p, 2);
        CHECK(g_cpu.pc == 0x1001u, "the JMP executes to $1001");
        (void)am_cpu_execute_instruction(&g_cpu, &g_mem);
        f = frame();
        /* SSW $001E: R/W = 1 (a read), I/N = 1 (an instruction fetch), FC 6. (Gate 3 test-authoring bug 3: the first draft
         * expected $000E, forgetting the read bit.) */
        CHECK(f.taken && f.pc == 0x1001u && f.ssw == 0x001Eu,
              "T-E14: the fetch fault stacks $%06X (expected $001001, today's value, R-AE-FETCHPC), SSW $%04X", (unsigned)f.pc,
              f.ssw);
    }
    {
        frame_t f;

        printf("T-E15: a direct bench call after am_cpu_init (cur_opcode 0 = ORI.B #imm,D0) with pc $1000\n");
        bench(0x0002u);
        CHECK(CPU_CUR_OPCODE(&g_cpu) == 0u, "cur_opcode is 0 after am_cpu_init");
        (void)am_cpu_raise_address_error(&g_cpu, &g_mem, 0x00001001u, 5u, 0u, 0u);
        f = frame();
        CHECK(f.pc == 0x1004u, "*** T-E15: stacked PC $%06X (expected $001004: ORI.B's immediate word)", (unsigned)f.pc);
    }
}

/* ================================================================ the classifier (the MC68000 opcode map) */
enum {
    C_REG = 0,      /* no memory operand: register-only, or no operand (excluded) */
    C_BYTE,         /* byte-only memory forms (excluded) */
    C_MOVEP,        /* MOVEP: byte accesses (excluded) */
    C_CCRSR,        /* the CCR/SR immediates (excluded) */
    C_SHIFTREG,     /* the line-E register shifts (excluded) */
    C_COMPUTED,     /* LEA: computed, not accessed (excluded) */
    C_MEM,          /* a word or long memory operand */
    C_STACK,        /* an implicit stack access, not flow control: PEA, LINK, UNLK */
    C_FLOW,         /* flow control: Bcc, BSR, DBcc, JMP, JSR, RTS, RTE, RTR, TRAP, TRAPV, CHK, STOP, illegal, line A/F */
    C_COUNT
};
static const char *k_cls_name[C_COUNT] = {
    "register-only / no operand", "byte-only memory", "MOVEP", "CCR/SR immediate", "register shift", "LEA (computed)",
    "word/long memory operand", "implicit stack (PEA/LINK/UNLK)", "flow control"
};

typedef struct {
    int cls;
    int mode, reg;      /* the memory operand (MOVE: the source) */
    int size;           /* bytes */
    int pre;            /* extension bytes before the <ea>'s own (immediate, mask, bit number) */
    int is_move, dmode, dreg;
    int priv;           /* needs supervisor mode */
    int stack;          /* 1 = the access is the stack (push/pop through A7) */
} op_t;

static int ea_ext(int mode, int reg, int size)
{
    if (mode == 5 || mode == 6) return 2;
    if (mode == 7) {
        if (reg == 0 || reg == 2 || reg == 3) return 2;
        if (reg == 1) return 4;
        if (reg == 4) return (size == 4) ? 4 : 2;
    }
    return 0;
}

static int is_mem(int mode, int reg) { return mode >= 2 && !(mode == 7 && reg == 4); }

static op_t classify(uint16_t op)
{
    op_t o;
    int line = op >> 12;
    int mode = (op >> 3) & 7;
    int reg = op & 7;
    int ss = (op >> 6) & 3;
    int opmode = (op >> 6) & 7;

    memset(&o, 0, sizeof(o));
    o.cls = C_REG;
    o.mode = mode;
    o.reg = reg;
    switch (line) {
    case 0x0:
        if (op == 0x003Cu || op == 0x007Cu || op == 0x023Cu || op == 0x027Cu || op == 0x0A3Cu || op == 0x0A7Cu) {
            o.cls = C_CCRSR;
        } else if ((op & 0x0138u) == 0x0108u) {
            o.cls = C_MOVEP;
        } else if ((op & 0x0100u) != 0u || (op & 0xFF00u) == 0x0800u) {
            o.cls = is_mem(mode, reg) ? C_BYTE : C_REG;   /* bit ops: byte on memory, long on Dn */
        } else if (is_mem(mode, reg)) {
            o.size = (ss == 0) ? 1 : (ss == 1) ? 2 : 4;
            o.pre = (ss == 2) ? 4 : 2;
            o.cls = (o.size == 1) ? C_BYTE : C_MEM;
        }
        break;
    case 0x1: case 0x2: case 0x3: {
        int dmode = (op >> 6) & 7;
        int dreg = (op >> 9) & 7;

        o.size = (line == 1) ? 1 : (line == 3) ? 2 : 4;
        o.is_move = 1;
        o.dmode = dmode;
        o.dreg = dreg;
        if (is_mem(mode, reg) || is_mem(dmode, dreg)) {
            o.cls = (o.size == 1) ? C_BYTE : C_MEM;
        }
        break;
    }
    case 0x4:
        if (op == 0x4AFCu || (op & 0xFFF0u) == 0x4E40u || op == 0x4E72u || op == 0x4E73u || op == 0x4E75u || op == 0x4E76u
                || op == 0x4E77u || (op & 0xFF80u) == 0x4E80u || (op & 0xF1C0u) == 0x4180u) {
            o.cls = C_FLOW;
            o.priv = (op == 0x4E72u || op == 0x4E73u);
            o.stack = (op == 0x4E73u || op == 0x4E75u || op == 0x4E77u || (op & 0xFFC0u) == 0x4E80u);
            o.size = 2;
        } else if ((op & 0xFFF8u) == 0x4E50u) {
            o.cls = C_STACK; o.stack = 1; o.size = 4;
        } else if ((op & 0xFFF8u) == 0x4E58u) {
            o.cls = C_STACK; o.size = 4; o.mode = 2;   /* UNLK An: the access is (An), the frame */
        } else if ((op & 0xFFC0u) == 0x4840u && mode >= 2) {
            o.cls = C_STACK; o.stack = 1; o.size = 4;  /* PEA */
        } else if ((op & 0xF1C0u) == 0x41C0u) {
            o.cls = C_COMPUTED;
        } else if ((op & 0xFB80u) == 0x4880u && mode >= 2) {
            o.cls = C_MEM; o.size = (op & 0x0040u) ? 4 : 2; o.pre = 2;   /* MOVEM */
        } else if ((op & 0xFFC0u) == 0x4800u) {
            o.cls = is_mem(mode, reg) ? C_BYTE : C_REG;   /* NBCD */
        } else if ((op & 0xFFC0u) == 0x4AC0u) {
            o.cls = is_mem(mode, reg) ? C_BYTE : C_REG;   /* TAS */
        } else if ((op & 0xFFC0u) == 0x40C0u || (op & 0xFFC0u) == 0x44C0u || (op & 0xFFC0u) == 0x46C0u) {
            o.size = 2;                                    /* MOVE from SR, to CCR, to SR */
            o.priv = ((op & 0xFFC0u) == 0x46C0u);
            o.cls = is_mem(mode, reg) ? C_MEM : C_REG;
        } else if ((op & 0xF900u) == 0x4000u && ss != 3) {
            o.size = (ss == 0) ? 1 : (ss == 1) ? 2 : 4;    /* NEGX, CLR, NEG, NOT */
            o.cls = !is_mem(mode, reg) ? C_REG : (o.size == 1) ? C_BYTE : C_MEM;
        } else if ((op & 0xFF00u) == 0x4A00u && ss != 3) {
            o.size = (ss == 0) ? 1 : (ss == 1) ? 2 : 4;    /* TST */
            o.cls = !is_mem(mode, reg) ? C_REG : (o.size == 1) ? C_BYTE : C_MEM;
        }
        break;
    case 0x5:
        if ((op & 0x00F8u) == 0x00C8u) {
            o.cls = C_FLOW;                                /* DBcc */
        } else if (ss == 3) {
            o.cls = is_mem(mode, reg) ? C_BYTE : C_REG;   /* Scc */
        } else {
            o.size = (ss == 0) ? 1 : (ss == 1) ? 2 : 4;    /* ADDQ, SUBQ */
            o.cls = !is_mem(mode, reg) ? C_REG : (o.size == 1) ? C_BYTE : C_MEM;
        }
        break;
    case 0x6:
        o.cls = C_FLOW;
        o.stack = ((op & 0x0F00u) == 0x0100u);            /* BSR */
        break;
    case 0x7:
        break;                                             /* MOVEQ */
    case 0x8: case 0x9: case 0xB: case 0xC: case 0xD:
        if ((line == 0x8 || line == 0xC) && (op & 0x01F0u) == 0x0100u) {
            o.cls = (mode & 1) ? C_BYTE : C_REG;           /* SBCD, ABCD: byte (-(An) form) or register */
        } else if (line == 0xC && (opmode == 5 || opmode == 6) && (mode == 0 || mode == 1)
                   && ((op & 0x01F8u) == 0x0140u || (op & 0x01F8u) == 0x0148u || (op & 0x01F8u) == 0x0188u)) {
            o.cls = C_REG;                                 /* EXG */
        } else if ((line == 0x9 || line == 0xD) && (opmode == 4 || opmode == 5 || opmode == 6) && (mode == 0 || mode == 1)) {
            o.size = 1 << (opmode - 4);                    /* ADDX, SUBX */
            o.cls = (mode == 0) ? C_REG : (o.size == 1) ? C_BYTE : C_MEM;
            o.mode = 4;                                    /* -(Ay),-(Ax) */
        } else if (line == 0xB && (opmode == 4 || opmode == 5 || opmode == 6) && mode == 1) {
            o.size = 1 << (opmode - 4);                    /* CMPM (Ay)+,(Ax)+ */
            o.cls = (o.size == 1) ? C_BYTE : C_MEM;
            o.mode = 3;
        } else if (opmode == 3 || opmode == 7) {
            o.size = (opmode == 7 && (line == 0x9 || line == 0xB || line == 0xD)) ? 4 : 2;   /* xxxA, DIVx, MULx */
            o.cls = is_mem(mode, reg) ? C_MEM : C_REG;
        } else {
            o.size = 1 << (opmode & 3);
            o.cls = !is_mem(mode, reg) ? C_REG : (o.size == 1) ? C_BYTE : C_MEM;
        }
        break;
    case 0xE:
        if (ss != 3) {
            o.cls = C_SHIFTREG;
        } else {
            o.size = 2;
            o.cls = is_mem(mode, reg) ? C_MEM : C_REG;
        }
        break;
    default:
        o.cls = C_FLOW;                                    /* lines A and F */
        break;
    }
    return o;
}

/* The table's explicit lengths for the flow-control opcodes. */
static int flow_len(uint16_t op)
{
    int mode = (op >> 3) & 7;
    int reg = op & 7;

    if ((op >> 12) == 0x6) return ((op & 0xFFu) == 0u) ? 4 : 2;            /* Bcc, BSR */
    if ((op & 0xF0F8u) == 0x50C8u) return 4;                                /* DBcc */
    if ((op & 0xFF80u) == 0x4E80u) return 2 + ea_ext(mode, reg, 2);          /* JSR, JMP */
    if ((op & 0xF1C0u) == 0x4180u) return 2 + ea_ext(mode, reg, 2);          /* CHK */
    if (op == 0x4E72u) return 4;                                             /* STOP */
    return 2;   /* RTS, RTE, RTR, TRAP, TRAPV, illegal $4AFC, lines A and F */
}

/* ================================================================ T-E-LEN */
static int g_counts[C_COUNT];
static int g_set_counts[C_COUNT];
static int g_not_decoded;

/* Places op at X with every extension word `extv`, the registers set so every operand is even. Returns the handler vector
 * taken (-1 = none). */
static int exec_even(uint16_t op, int user)
{
    unsigned i;
    unsigned r;

    bench(0x0002u);
    w16(X, op);
    for (i = 1u; i < 8u; i++) {
        w16(X + 2u * i, 0x0002u);
    }
    for (r = 0u; r < 8u; r++) {
        g_cpu.d[r] = (r == 0u) ? 0u : 2u;
    }
    for (r = 0u; r < 7u; r++) {
        g_cpu.a[r] = 0x3000u;
    }
    if (user) {
        g_cpu.sr = 0x0000u;
    }
    (void)am_cpu_execute_instruction(&g_cpu, &g_mem);
    if (g_cpu.pc >= HV(0) && g_cpu.pc < HV(256) && ((g_cpu.pc - HV(0)) & 3u) == 0u) {
        return (int)((g_cpu.pc - HV(0)) / 4u);
    }
    return -1;
}

static void t_len(void)
{
    uint32_t op;
    int mism_len = 0;
    int mism_move = 0;
    int mism_flow = 0;
    int unexpected_exc = 0;
    int shown = 0;

    printf("T-E-LEN: the decoder against the handlers, every opcode of the set\n");
    for (op = 0u; op <= 0xFFFFu; op++) {
        op_t o = classify((uint16_t)op);
        int vec;
        int in_set = (o.cls == C_MEM || o.cls == C_STACK || o.cls == C_FLOW);

        g_counts[o.cls]++;
        if (!in_set) {
            continue;
        }
        vec = exec_even((uint16_t)op, 0);
        if (vec == 4 && op != 0x4AFCu) {
            g_not_decoded++;   /* the dispatcher has no row: an encoding the 68000 does not have */
            continue;
        }
        g_set_counts[o.cls]++;
        if (o.cls == C_FLOW) {
            int want = flow_len((uint16_t)op);
            int got = ae_bytes((uint16_t)op, 1);

            if (got != want) {
                mism_flow++;
                if (shown++ < 12) printf("      flow $%04X: ae %d, table %d\n", (unsigned)op, got, want);
            }
            continue;
        }
        if (vec >= 0) {
            unexpected_exc++;
            if (shown++ < 12) printf("      $%04X raised vector %d in the even run\n", (unsigned)op, vec);
            continue;
        }
        {
            int adv = (int)(g_cpu.pc - X);
            int got = ae_bytes((uint16_t)op, 1);

            if (got != adv) {
                mism_len++;
                if (shown++ < 12) printf("      $%04X: ae(op,1) %d, pc advance %d\n", (unsigned)op, got, adv);
            }
            if (o.is_move) {
                int want = 2 + ea_ext(o.mode, o.reg, o.size);
                int g0 = ae_bytes((uint16_t)op, 0);

                if (g0 != want) {
                    mism_move++;
                    if (shown++ < 12) printf("      MOVE $%04X: ae(op,0) %d, 2 + src ext %d\n", (unsigned)op, g0, want);
                }
            }
        }
    }
    {
        int c;

        printf("      the classes over all 65,536 opcodes (set members, decoded, in brackets):\n");
        for (c = 0; c < C_COUNT; c++) {
            printf("        %-34s %6d  [%d]\n", k_cls_name[c], g_counts[c], g_set_counts[c]);
        }
        printf("        in the set but not decoded (vector 4): %d\n", g_not_decoded);
    }
    CHECK(unexpected_exc == 0, "T-E-LEN: no non-flow opcode of the set raised an exception with every operand even (%d)",
          unexpected_exc);
    CHECK(mism_len == 0, "*** T-E-LEN: ae_consumed_bytes(op, 1) == the handler's pc advance, every non-flow opcode (%d mismatches)",
          mism_len);
    CHECK(mism_move == 0, "*** T-E-LEN: MOVE/MOVEA ae_consumed_bytes(op, 0) == 2 + the source's extension bytes (%d mismatches)",
          mism_move);
    CHECK(mism_flow == 0, "*** T-E-LEN: flow-control opcodes against the table's explicit lengths (%d mismatches)", mism_flow);
}

/* ================================================================ T-E-PREMISE */
/* One case: `kind` 'S' (source / the operand), 'D' (MOVE's destination), 'K' (the stack). Lays the program, makes the one
 * accessed operand odd, runs. Returns 0 if the case cannot be built (recorded as skipped), 1 if run. */
typedef struct { uint16_t op; char kind; int skipped_why; frame_t f; int ran; } pcase_t;

static void set_ext(uint16_t op, const op_t *o, char kind)
{
    /* every extension word even ($0002) unless it belongs to the operand made odd ($0001) */
    unsigned i;
    int src_ext = o->is_move ? ea_ext(o->mode, o->reg, o->size) : 0;
    int pre = o->pre;

    for (i = 1u; i < 8u; i++) {
        w16(X + 2u * i, 0x0002u);
    }
    if (o->is_move) {
        int dst_ext = ea_ext(o->dmode, o->dreg, o->size);
        int k;

        if (kind == 'S') {
            for (k = 0; k < src_ext; k += 2) w16(X + 2u + (uint32_t)k, (src_ext == 4 && k == 0) ? 0x0000u : 0x0001u);
        } else {
            for (k = 0; k < dst_ext; k += 2) {
                w16(X + 2u + (uint32_t)src_ext + (uint32_t)k, (dst_ext == 4 && k == 0) ? 0x0000u : 0x0001u);
            }
        }
        return;
    }
    if (kind == 'S') {
        int e = ea_ext(o->mode, o->reg, o->size);
        int k;

        for (k = 0; k < e; k += 2) w16(X + 2u + (uint32_t)pre + (uint32_t)k, (e == 4 && k == 0) ? 0x0000u : 0x0001u);
    }
    (void)op;
}

static int run_premise(uint16_t op, const op_t *o, char kind, frame_t *out)
{
    unsigned r;
    int mode = (kind == 'D') ? o->dmode : o->mode;
    int reg = (kind == 'D') ? o->dreg : o->reg;
    int user = !o->priv;

    bench(0x0002u);
    w16(X, op);
    set_ext(op, o, kind);
    for (r = 0u; r < 8u; r++) {
        g_cpu.d[r] = (r == 0u) ? 0u : 2u;
    }
    for (r = 0u; r < 7u; r++) {
        g_cpu.a[r] = 0x3000u;
    }
    g_cpu.sr = user ? 0x0000u : 0x2700u;
    if (kind == 'K') {
        if (!user) return 0;                    /* an odd SSP is the double fault (R-AE-DOUBLE) */
        g_cpu.usp = USP0 + 1u;
    } else if (mode >= 2 && mode <= 4) {
        if (reg == 7) {
            if (!user) return 0;
            g_cpu.usp = USP0 + 1u;
        } else {
            g_cpu.a[reg] = 0x3001u;
        }
        if (o->is_move && kind == 'D' && o->mode >= 2 && o->mode <= 4 && o->reg == reg) {
            return 0;                           /* the source shares the register: it would fault first */
        }
        if (o->is_move && kind == 'S' && o->dmode >= 2 && o->dmode <= 4 && o->dreg == reg) {
            /* the destination shares the register: the source faults first anyway */
        }
    } else if (!(mode >= 5 && mode <= 7)) {
        return 0;
    }
    if (o->is_move && kind == 'D' && o->mode >= 2 && o->mode <= 4 && o->reg != 7) {
        g_cpu.a[o->reg] = 0x3000u;             /* the source register stays even */
    }
    (void)am_cpu_execute_instruction(&g_cpu, &g_mem);
    *out = frame();
    return 1;
}

static FILE *g_dump;

/* The next data line of the record: comment lines ('#') and any other line not starting with a hex digit are skipped. */
static int next_rec(FILE *f, char *line, int n)
{
    while (fgets(line, n, f) != NULL) {
        char c = line[0];

        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) {
            return 1;
        }
    }
    return 0;
}

static void t_premise(const char *recorded)
{
    uint32_t op;
    int cases = 0;
    int skipped = 0;
    int not_taken = 0;
    int bad_pc = 0;
    int bad_rec = 0;
    int missing_rec = 0;
    int shown = 0;
    FILE *rf = NULL;
    char line[128];

    printf("%sT-E-PREMISE: every opcode of the set with its accessed operand odd\n", g_dump != NULL ? "# " : "");
    if (g_dump == NULL) {
        rf = fopen(recorded, "r");
        CHECK(rf != NULL, "the base tree's recorded frames are readable (%s)", recorded);
        if (rf == NULL) return;
    }
    for (op = 0u; op <= 0xFFFFu; op++) {
        op_t o = classify((uint16_t)op);
        char kinds[3];
        int nk = 0;
        int k;
        int vec;

        if (!(o.cls == C_MEM || o.cls == C_STACK || o.cls == C_FLOW)) continue;
        vec = exec_even((uint16_t)op, 0);
        if (vec == 4 && op != 0x4AFCu) continue;   /* not decoded */
        if (o.cls == C_FLOW) {
            if (o.stack && op != 0x4E73u) kinds[nk++] = 'K';                     /* JSR, BSR, RTS, RTR (RTE: R-AE-DOUBLE) */
            else if ((op & 0xF1C0u) == 0x4180u && is_mem(o.mode, o.reg)) { o.size = 2; kinds[nk++] = 'S'; }   /* CHK */
        } else if (o.cls == C_STACK) {
            if ((op & 0xFFF8u) == 0x4E58u) { o.mode = 2; kinds[nk++] = 'S'; }   /* UNLK: (An) */
            else kinds[nk++] = 'K';                                               /* LINK, PEA */
        } else if (o.is_move) {
            if (is_mem(o.mode, o.reg)) kinds[nk++] = 'S';
            if (is_mem(o.dmode, o.dreg)) kinds[nk++] = 'D';
        } else {
            kinds[nk++] = 'S';
        }
        for (k = 0; k < nk; k++) {
            frame_t f;

            if (!run_premise((uint16_t)op, &o, kinds[k], &f)) {
                skipped++;
                continue;
            }
            cases++;
            if (g_dump != NULL) {
                fprintf(g_dump, "%04X %c %d %04X %08X\n", (unsigned)op, kinds[k], f.taken, f.ssw, (unsigned)f.addr);
                continue;
            }
            if (!f.taken) {
                not_taken++;
                if (shown++ < 12) printf("      $%04X %c: no Address Error (pc $%06X)\n", (unsigned)op, kinds[k], (unsigned)g_cpu.pc);
                continue;
            }
            {
                int is_write = ((f.ssw & 0x0010u) == 0u);
                int want = ae_bytes((uint16_t)op, is_write);

                if (f.pc != X + (uint32_t)want) {
                    bad_pc++;
                    if (shown++ < 12) printf("      $%04X %c: stacked PC $%06X, X + ae %d\n", (unsigned)op, kinds[k],
                                             (unsigned)f.pc, want);
                }
            }
            {
                unsigned rop = 0u, rt = 0u, rssw = 0u, raddr = 0u;
                char rk = 0;

                if (!next_rec(rf, line, sizeof(line))
                        || sscanf(line, "%x %c %u %x %x", &rop, &rk, &rt, &rssw, &raddr) != 5) {
                    missing_rec++;
                } else if (rop != op || rk != kinds[k] || rt != 1u || rssw != f.ssw || raddr != f.addr) {
                    bad_rec++;
                    if (shown++ < 12) printf("      $%04X %c: SSW $%04X addr $%08X; base %04X %c %u $%04X $%08X\n", (unsigned)op,
                                             kinds[k], f.ssw, (unsigned)f.addr, rop, rk, rt, rssw, raddr);
                }
            }
        }
    }
    if (g_dump != NULL) {
        printf("# %d cases dumped, %d skipped\n", cases, skipped);
        return;
    }
    if (next_rec(rf, line, sizeof(line))) {
        missing_rec++;   /* the record has more cases than this run */
    }
    fclose(rf);
    printf("      %d cases run, %d skipped (an odd SSP would be the double fault, or MOVE's source shares the register)\n", cases,
           skipped);
    CHECK(not_taken == 0, "*** T-E-PREMISE: every case raises the Address Error (%d did not)", not_taken);
    CHECK(bad_pc == 0, "*** T-E-PREMISE: stacked PC == X + ae_consumed_bytes(op, is_write), is_write = ((SSW & $10) == 0) (%d not)",
          bad_pc);
    CHECK(bad_rec == 0 && missing_rec == 0,
          "*** T-E-PREMISE: the SSW and the access address equal the base tree's recorded frame, case by case (%d differ, %d "
          "missing/extra)", bad_rec, missing_rec);
}

int main(int argc, char **argv)
{
    const char *rec = (argc > 1) ? argv[1] : "e_premise_base.txt";

    if (argc > 1 && strcmp(argv[1], "premise-dump") == 0) {
        g_dump = stdout;
        printf("# R0565 T-E-PREMISE: the BASE tree's frames (SSW and access address; the PC excluded), one line per case:\n");
        printf("# opcode kind taken ssw address. Generated by test_games_e_ae_pc.c built with -DR0565_BASE against the base\n");
        printf("# library (main at 09482676, before R0565), `premise-dump`, %s.\n", TREE_NAME);
        t_premise(NULL);
        return 0;
    }
    printf("R0565 E - the Address Error's stacked PC (ADR-0011 A1, CC-47), %s\n", TREE_NAME);
    t_table();
    t_len();
    t_premise(rec);
    return r0565_finish("test_games_e_ae_pc");
}
