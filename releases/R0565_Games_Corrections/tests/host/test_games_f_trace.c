/*
 * test_games_f_trace.c - R0565 F (Last Ninja 3): the MC68000 trace exception. T is sampled at an instruction's start; the
 * trace is taken as its own machine step after the instruction, before the boundary poll (ADR-0087 D1-D8, CC-48, RATIFIED
 * 2026-11-22; releases/R0565_Games_Corrections/specs/spec.md section F).
 *
 * A composed machine stepped by am_machine_step, synthetic memory. The common setup (spec F): X = $001000, SSP = $004000,
 * SR = $A000 (T, S, IPL 0); vector 9 at $024 = $002000, vector 32 at $080 = $003000, the level-3 autovector at $06C =
 * $005000, vector 5 at $014 = $006000, vector 6 at $018 = $006100, vector 7 at $01C = $006200; NOP at $2000, $3000, $6000,
 * $6100, $6200; RTE at $5000. Vectors 3, 4 and 10 (not named by the spec) point at NOPs at $6300, $6400 and $6500 so T-F5,
 * T-F8 and T-F10 can step into their handlers.
 *
 * Fail-first: T-F1..T-F4, T-F6, T-F6b, T-F7, T-F9, T-F12, T-F14, T-F15 FAIL on the base; T-F5, T-F8, T-F10, T-F11 and T-F13
 * are regression-shaped (they pass on the base, and fail on a mutant).
 */
#include "r0565_common.h"

#define X 0x00001000u
#define OP_NOP 0x4E71u
#define OP_RTE 0x4E73u

static am_machine_t *g_m;

static void setup(uint16_t sr)
{
    if (g_m != NULL) {
        free(g_m);
    }
    g_m = new_machine();
    seed32(g_m, 0x024u, 0x2000u);
    seed32(g_m, 0x080u, 0x3000u);
    seed32(g_m, 0x06Cu, 0x5000u);
    seed32(g_m, 0x014u, 0x6000u);
    seed32(g_m, 0x018u, 0x6100u);
    seed32(g_m, 0x01Cu, 0x6200u);
    seed32(g_m, 0x00Cu, 0x6300u);
    seed32(g_m, 0x010u, 0x6400u);
    seed32(g_m, 0x028u, 0x6500u);
    seed16(g_m, 0x2000u, OP_NOP); seed16(g_m, 0x2002u, OP_NOP);
    seed16(g_m, 0x3000u, OP_NOP); seed16(g_m, 0x3002u, OP_NOP);
    seed16(g_m, 0x5000u, OP_RTE);
    seed16(g_m, 0x6000u, OP_NOP); seed16(g_m, 0x6100u, OP_NOP); seed16(g_m, 0x6200u, OP_NOP);
    seed16(g_m, 0x6300u, OP_NOP); seed16(g_m, 0x6400u, OP_NOP); seed16(g_m, 0x6500u, OP_NOP);
    if (reset_to(g_m, R0565_SSP, X) != AM_OK) {
        fprintf(stderr, "reset failed\n");
        exit(2);
    }
    park_copper(g_m);
    g_m->cpu.sr = sr;
}

static void prog(uint32_t at, const uint16_t *w, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        seed16(g_m, at + 2u * i, w[i]);
    }
}

static am_status_t step(void) { return am_machine_step(g_m); }

/* The short frame at `sp`: SR at sp, PC at sp + 2. */
static uint16_t fsr(uint32_t sp) { return peek16(g_m, sp); }
static uint32_t fpc(uint32_t sp) { return peek32(g_m, sp + 2u); }

static void t_f1(void)
{
    static const uint16_t p[] = { OP_NOP, OP_NOP, OP_NOP };
    uint64_t c0;
    const am_cpu_instruction_timing_t *cell;

    printf("T-F1: a traced NOP\n");
    setup(0xA000u);
    prog(X, p, 3);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1002u, "step 1 executes the NOP");
    CHECK(CPU_TRACE_PENDING(&g_m->cpu) == 1u, "*** T-F1: trace_pending is 1 after the traced instruction");
    c0 = g_m->timing.cck;
    CHECK(step() == AM_OK, "step 2");
    CHECK(g_m->cpu.pc == 0x2000u && g_m->cpu.sr == 0x2000u && g_m->cpu.ssp == 0x3FFAu,
          "*** T-F1: step 2 is the trace entry: PC $%06X SR $%04X SSP $%06X (expected $002000 $2000 $003FFA)",
          (unsigned)g_m->cpu.pc, g_m->cpu.sr, (unsigned)g_m->cpu.ssp);
    CHECK(fsr(0x3FFAu) == 0xA000u && fpc(0x3FFAu) == 0x1002u, "*** T-F1: the frame holds SR $%04X and PC $%08X (expected $A000, $00001002)",
          fsr(0x3FFAu), (unsigned)fpc(0x3FFAu));
    cell = &g_m->cpu.last_instruction_timing;
    CHECK(cell->n == 34u && cell->r == 4u && cell->w == 3u && cell->kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT,
          "*** T-F1: step 2 published Trace 34(4/3) EXACT (n %u r %u w %u kind %u)", cell->n, cell->r, cell->w, cell->kind);
    CHECK(g_m->timing.cck - c0 == 17u, "*** T-F1: the trace step took 17 CCK, 34 clocks (%llu)",
          (unsigned long long)(g_m->timing.cck - c0));
    CHECK(CPU_TRACE_PENDING(&g_m->cpu) == 0u, "the trace is no longer pending");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2002u, "the trace handler runs, untraced (T cleared by the entry)");
}

static void t_f2(void)
{
    static const uint16_t p[] = { 0x46FCu, 0xA000u, OP_NOP, OP_NOP };

    printf("T-F2: MOVE #$A000,SR from T = 0 is not traced; the next instruction is\n");
    setup(0x2000u);
    prog(X, p, 4);
    CHECK(step() == AM_OK && g_m->cpu.sr == 0xA000u && g_m->cpu.pc == 0x1004u, "step 1 sets T");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1006u, "*** T-F2: step 2 executes the NOP (no trace after the MOVE) (pc $%06X)",
          (unsigned)g_m->cpu.pc);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fpc(0x3FFAu) == 0x1006u,
          "*** T-F2: step 3 is the NOP's trace, stacking $001006 (pc $%06X, stacked $%08X)", (unsigned)g_m->cpu.pc,
          (unsigned)fpc(0x3FFAu));
}

static void t_f3(void)
{
    static const uint16_t p[] = { 0x027Cu, 0x7FFFu, OP_NOP };

    printf("T-F3: ANDI #$7FFF,SR from T = 1 is traced\n");
    setup(0xA000u);
    prog(X, p, 3);
    CHECK(step() == AM_OK && g_m->cpu.sr == 0x2000u, "step 1 clears T");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fsr(0x3FFAu) == 0x2000u && fpc(0x3FFAu) == 0x1004u
              && g_m->cpu.sr == 0x2000u,
          "*** T-F3: step 2 is the trace: stacked SR $%04X PC $%08X (expected $2000, $00001004), handler SR $%04X",
          fsr(0x3FFAu), (unsigned)fpc(0x3FFAu), g_m->cpu.sr);
}

static void t_f4(void)
{
    static const uint16_t p[] = { 0x4E40u, OP_NOP };

    printf("T-F4: a traced TRAP #0 gives the TRAP frame, then the trace frame stacking the TRAP handler\n");
    setup(0xA000u);
    prog(X, p, 2);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x3000u && fsr(0x3FFAu) == 0xA000u && fpc(0x3FFAu) == 0x1002u,
          "step 1: the TRAP frame at $3FFA (SR $A000, PC $1002); PC $3000");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && g_m->cpu.ssp == 0x3FF4u && fsr(0x3FF4u) == 0x2000u
              && fpc(0x3FF4u) == 0x3000u,
          "*** T-F4: step 2: the trace frame at $3FF4, SR $%04X PC $%08X (expected $2000, $00003000); PC $%06X", fsr(0x3FF4u),
          (unsigned)fpc(0x3FF4u), (unsigned)g_m->cpu.pc);
}

static void t_f5(void)
{
    printf("T-F5: a traced illegal opcode, and a traced odd-address TST.L, give no trace frame\n");
    {
        static const uint16_t p[] = { 0x4AFCu };

        setup(0xA000u);
        prog(X, p, 1);
        CHECK(step() == AM_OK && g_m->cpu.pc == 0x6400u && CPU_TRACE_PENDING(&g_m->cpu) == 0u, "*** T-F5: the illegal frame; trace_pending 0");
        CHECK(step() == AM_OK && g_m->cpu.pc == 0x6402u && g_m->cpu.ssp == 0x3FFAu,
              "*** T-F5: step 2 executes the handler's NOP, no trace frame (pc $%06X, ssp $%06X)", (unsigned)g_m->cpu.pc,
              (unsigned)g_m->cpu.ssp);
    }
    {
        static const uint16_t p[] = { 0x4AB8u, 0x0001u };

        setup(0xA000u);
        prog(X, p, 2);
        CHECK(step() == AM_OK && g_m->cpu.pc == 0x6300u && CPU_TRACE_PENDING(&g_m->cpu) == 0u, "*** T-F5: the AE frame; trace_pending 0");
        CHECK(step() == AM_OK && g_m->cpu.pc == 0x6302u && g_m->cpu.ssp == 0x3FF2u,
              "*** T-F5: step 2 executes the AE handler's NOP, no trace frame (pc $%06X, ssp $%06X)", (unsigned)g_m->cpu.pc,
              (unsigned)g_m->cpu.ssp);
    }
}

static void t_f6(void)
{
    static const uint16_t p[] = { 0x46FCu, 0xA000u, OP_NOP };

    printf("T-F6: a traced MOVE #$A000,SR unmasks an already-pending level 3: the trace first, then the interrupt\n");
    setup(0xA300u);
    prog(X, p, 3);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, 0xC020u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x8020u);
    /* "Beforehand" means before CC-41's window closes: the two writes are register writes, so their level is hidden from any sample
     * earlier than their CCK + 3 (ADR-0023 A2). Without this wait the sample of step 2's poll (step 1's last bus cycle) still falls
     * inside the window, the correct machine and F-M1 both take the interrupt at step 3, and F-M1 survives (Gate 3 test-authoring bug 4,
     * found by the mutant run). */
    CHECK(elapse(g_m, 20u), "twenty colour clocks pass: the window of the two writes is over");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1004u && g_m->cpu.sr == 0xA000u, "step 1: level 3 not taken (mask 3); the MOVE executes");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && g_m->cpu.ssp == 0x3FFAu && fsr(0x3FFAu) == 0xA000u
              && fpc(0x3FFAu) == 0x1004u && g_m->cpu.sr == 0x2000u,
          "*** T-F6: step 2 is the trace entry (frame SR $%04X PC $%08X; SR $%04X; pc $%06X)", fsr(0x3FFAu),
          (unsigned)fpc(0x3FFAu), g_m->cpu.sr, (unsigned)g_m->cpu.pc);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x5000u && g_m->cpu.ssp == 0x3FF4u && fsr(0x3FF4u) == 0x2000u
              && fpc(0x3FF4u) == 0x2000u,
          "*** T-F6: step 3 is the interrupt, its frame above the trace frame (SR $%04X PC $%08X; pc $%06X)", fsr(0x3FF4u),
          (unsigned)fpc(0x3FF4u), (unsigned)g_m->cpu.pc);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x0020u);   /* acknowledge, so the RTE does not re-enter */
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u, "*** T-F6: the RTE at $5000 returns into the trace handler at $2000 (pc $%06X)",
          (unsigned)g_m->cpu.pc);
}

/* T-F6b and T-F11: the traced instruction raises the request by a register write. */
static void t_f6b_f11(void)
{
    static const uint16_t p[] = { 0x33FCu, 0x8020u, 0x00DFu, 0xF09Cu, OP_NOP };
    am_bus_trace_record_t rec[64];
    am_bus_trace_t tr;
    uint64_t write_cck = 0u;
    uint64_t step2_start;
    uint64_t req_after2;
    uint64_t last_cycle_cck = 0u;
    uint32_t i;
    unsigned s;
    unsigned int_step = 0u;

    printf("T-F6b / T-F11: a traced MOVE.W #$8020,INTREQ: the trace frame first; the interrupt when CC-41 lets it be seen\n");
    setup(0xA000u);
    prog(X, p, 5);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, 0xC020u);
    memset(&tr, 0, sizeof(tr));
    (void)am_bus_trace_attach(&g_m->bus, &tr, rec, 64u);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1008u, "step 1: the write executes");
    for (i = 0u; i < tr.count; i++) {
        if (rec[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE && rec[i].is_write && (rec[i].address & 0x00FFFFFFu) == 0x00DFF09Cu) {
            write_cck = rec[i].cck;
        }
    }
    tr.count = 0u;
    step2_start = g_m->timing.cck;
    /* The frame's SR is $A008, not the spec's "$A000": MOVE.W #$8020 sets N ("N - Set if the result is negative", PRM MOVE),
     * and the trace copies the SR after the instruction (UM 6.3.8). A slip in the spec's test value, not a rule; recorded as a
     * Gate 3 deviation. */
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fsr(0x3FFAu) == 0xA008u && fpc(0x3FFAu) == 0x1008u,
          "*** T-F6b: step 2 is the trace entry (frame SR $%04X PC $%08X)", fsr(0x3FFAu), (unsigned)fpc(0x3FFAu));
    for (i = 0u; i < tr.count; i++) {
        if (rec[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE) {
            last_cycle_cck = rec[i].cck;
        }
    }
    (void)am_bus_trace_detach(&g_m->bus);
    req_after2 = g_m->bus.cpu_req_cck;
    CHECK(g_m->bus.cpu_req_end == g_m->timing.cck, "T-F11: cpu_req_end after the trace step = timing.cck after it (D5)");
    CHECK(req_after2 > step2_start && req_after2 <= last_cycle_cck,
          "T-F11: the next poll's sample is the trace entry's last bus cycle (request $%llu in the step [%llu, its last cycle %llu])",
          (unsigned long long)req_after2, (unsigned long long)step2_start, (unsigned long long)last_cycle_cck);
    for (s = 3u; s <= 8u && int_step == 0u; s++) {
        uint32_t ssp = g_m->cpu.ssp;

        if (step() != AM_OK) {
            break;
        }
        if (g_m->cpu.pc == 0x5000u) {
            int_step = s;
            CHECK(g_m->cpu.ssp == ssp - 6u && ssp == 0x3FFAu, "*** T-F6b: the interrupt frame lands above the trace frame");
        }
    }
    /* CC-41: the sample of step 3's poll is req_after2; the write is seen when the sample is >= write_cck + 3. */
    CHECK(int_step == ((req_after2 >= write_cck + 3u) ? 3u : 4u),
          "*** T-F6b: the interrupt at step %u (write at %llu, step 3's sample %llu)", int_step, (unsigned long long)write_cck,
          (unsigned long long)req_after2);
}

static void t_f7(void)
{
    static const uint16_t p[] = { 0x4E72u, 0xA000u, OP_NOP };

    printf("T-F7: a traced STOP is ended by its trace\n");
    setup(0xA000u);
    prog(X, p, 3);
    CHECK(step() == AM_OK && g_m->cpu.stopped == 1 && g_m->cpu.sr == 0xA000u, "step 1: stopped, SR $A000");
    CHECK(step() == AM_OK && g_m->cpu.stopped == 0 && g_m->cpu.pc == 0x2000u && fsr(0x3FFAu) == 0xA000u
              && fpc(0x3FFAu) == 0x1004u,
          "*** T-F7: step 2: stopped 0, frame SR $%04X PC $%08X, pc $%06X", fsr(0x3FFAu), (unsigned)fpc(0x3FFAu),
          (unsigned)g_m->cpu.pc);
}

static void t_f8(void)
{
    static const uint16_t p[] = { 0x4EF8u, 0x1001u };

    printf("T-F8 (CC-48 (1)): a traced JMP to an odd address: no trace, then the fetch Address Error\n");
    setup(0xA000u);
    prog(X, p, 2);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1001u, "step 1: the JMP");
    CHECK(CPU_TRACE_PENDING(&g_m->cpu) == 0u, "*** T-F8: no trace pending after an instruction that leaves an odd pc (D8)");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x6300u && g_m->cpu.ssp == 0x3FF2u && peek32(g_m, 0x3FFCu) == 0x1001u,
          "*** T-F8: step 2 is the instruction-fetch Address Error, stacking $001001, and no trace frame (pc $%06X ssp $%06X)",
          (unsigned)g_m->cpu.pc, (unsigned)g_m->cpu.ssp);
}

static void t_f9(void)
{
    printf("T-F9: RTE is traced iff T was set at its start\n");
    setup(0x2000u);
    seed16(g_m, X, OP_RTE);
    seed16(g_m, 0x1010u, OP_NOP);
    seed16(g_m, 0x1012u, OP_NOP);
    g_m->cpu.ssp = 0x3FFAu;
    seed16(g_m, 0x3FFAu, 0xA000u);
    seed32(g_m, 0x3FFCu, 0x1010u);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1010u && g_m->cpu.sr == 0xA000u, "step 1: the RTE loads SR $A000, PC $1010");
    CHECK(CPU_TRACE_PENDING(&g_m->cpu) == 0u && step() == AM_OK && g_m->cpu.pc == 0x1012u,
          "*** T-F9: the RTE (T clear at its start) is not traced: step 2 executes the NOP at $1010");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fpc(0x3FFAu) == 0x1012u,
          "*** T-F9: the instruction after the RTE is traced (stacked $%08X)", (unsigned)fpc(0x3FFAu));
    setup(0xA000u);
    seed16(g_m, X, OP_RTE);
    seed16(g_m, 0x1010u, OP_NOP);
    g_m->cpu.ssp = 0x3FFAu;
    seed16(g_m, 0x3FFAu, 0x2000u);
    seed32(g_m, 0x3FFCu, 0x1010u);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1010u && g_m->cpu.sr == 0x2000u, "step 1: the RTE (T set at its start) loads SR $2000");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fpc(0x3FFAu) == 0x1010u && fsr(0x3FFAu) == 0x2000u,
          "*** T-F9: the RTE itself is traced: stacked PC $%08X SR $%04X", (unsigned)fpc(0x3FFAu), fsr(0x3FFAu));
}

static void t_f10(void)
{
    static const uint16_t p[] = { 0xA000u };

    printf("T-F10 (guard): a traced line-A opcode is not traced\n");
    setup(0xA000u);
    prog(X, p, 1);
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x6500u && CPU_TRACE_PENDING(&g_m->cpu) == 0u, "*** T-F10: the line-A frame; no trace pending");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x6502u, "*** T-F10: step 2 executes the handler's NOP");
}

static void t_f12_14_15(void)
{
    /* The stacked SR is the post-entry SR with the instruction's own flags: CHK with Dn < 0 sets N ("N - Set if Dn < 0", PRM
     * CHK) and TRAPV leaves the CCR as it found it (V set). The spec states the SR for T-F12 only ($2000). */
    static const struct { const char *id; uint16_t w[2]; unsigned n; uint16_t sr; uint32_t d0, d1; uint32_t handler; uint16_t tsr; } k[] = {
        { "T-F12 DIVU #0,D0", { 0x80FCu, 0x0000u }, 2, 0xA000u, 1u, 0u, 0x6000u, 0x2000u },
        { "T-F14 CHK D1,D0 (D0 negative)", { 0x4181u, 0 }, 1, 0xA000u, 0xFFFFu, 0x10u, 0x6100u, 0x2008u },
        { "T-F15 TRAPV with V set", { 0x4E76u, 0 }, 1, 0xA002u, 0u, 0u, 0x6200u, 0x2002u },
    };
    unsigned i;

    printf("T-F12 / T-F14 / T-F15 (D3): an instruction's own exception keeps the trace: its frame, then the trace frame\n");
    for (i = 0u; i < 3u; i++) {
        setup(k[i].sr);
        prog(X, k[i].w, k[i].n);
        g_m->cpu.d[0] = k[i].d0;
        g_m->cpu.d[1] = k[i].d1;
        CHECK(step() == AM_OK && g_m->cpu.pc == k[i].handler, "%s: step 1 enters its handler $%06X", k[i].id, (unsigned)k[i].handler);
        CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fpc(0x3FF4u) == k[i].handler && fsr(0x3FF4u) == k[i].tsr,
              "*** %s: step 2 is the trace, stacking the handler $%08X and SR $%04X", k[i].id, (unsigned)fpc(0x3FF4u),
              fsr(0x3FF4u));
    }
}

static void t_f13(void)
{
    static const uint16_t p[] = { OP_NOP, OP_NOP };
    am_cpu_t before;
    am_status_t st;

    printf("T-F13: a traced NOP whose execution fails leaves no trace pending; the retry is traced\n");
    setup(0xA000u);
    prog(X, p, 2);
    before = g_m->cpu;
    g_m->memory.initialized = 0;
    st = step();
    g_m->memory.initialized = 1;
    CHECK(st != AM_OK, "the step fails (memory not initialized: the opcode read is refused)");
    CHECK(CPU_TRACE_PENDING(&g_m->cpu) == 0u && memcmp(&before, &g_m->cpu, sizeof(before)) == 0,
          "*** T-F13: after the failure trace_pending is 0 and the CPU untouched");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x1002u && CPU_TRACE_PENDING(&g_m->cpu) == 1u,
          "*** T-F13: the retried step executes the NOP and sets trace_pending");
    CHECK(step() == AM_OK && g_m->cpu.pc == 0x2000u && fpc(0x3FFAu) == 0x1002u, "*** T-F13: the following step takes the trace");
}

int main(void)
{
    printf("R0565 F - the trace exception (ADR-0087, CC-48), %s\n", TREE_NAME);
    t_f1();
    t_f2();
    t_f3();
    t_f4();
    t_f5();
    t_f6();
    t_f6b_f11();
    t_f7();
    t_f8();
    t_f9();
    t_f10();
    t_f12_14_15();
    t_f13();
    free(g_m);
    return r0565_finish("test_games_f_trace");
}
