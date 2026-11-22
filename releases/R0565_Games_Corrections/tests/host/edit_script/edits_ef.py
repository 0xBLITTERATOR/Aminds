import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
H = "include/aminds/am_cpu.h"
C = "src/machine/am_cpu.c"
# ---------------- header: the two fields
edit(H, """     * the next execution - the same disclosed bench divergence that
     * covers the harnesses' direct am_memory_set_overlay calls.
     */
    int reset_line;
} am_cpu_t;""", """     * the next execution - the same disclosed bench divergence that
     * covers the harnesses' direct am_memory_set_overlay calls.
     */
    int reset_line;

    /* The opcode word of the instruction being executed (ADR-0011 A1, R0565). Written by am_cpu_execute_instruction
     * immediately before dispatch, read only by am_cpu_raise_address_error's ae_consumed_bytes. 0 after init and reset. */
    uint16_t cur_opcode;

    /* 1 when the instruction now executing began with SR.T set and has not been dropped (ADR-0087 D1-D3, D8);
     * the next machine step takes the trace. Writers: am_cpu_execute_instruction, am_cpu_raise_exception (4, 8, 10, 11),
     * am_cpu_raise_address_error, am_cpu_take_trace, am_cpu_init/reset. The machine loop only reads it. */
    uint8_t trace_pending;
} am_cpu_t;""")
edit(H, """ * disclosed: the TRACE exception's own path out of the stopped state,
 * since trace is not modelled at all.""", """ * disclosed: the TRACE exception's own path out of the stopped state,
 * since trace is not modelled at all. [R0565 (ADR-0087 D6, RATIFIED
 * 2026-11-22): it is now - a STOP that began with T = 1 leaves
 * trace_pending set, and the next machine step's am_cpu_take_trace
 * clears `stopped`. The carrier of that rule is the PRM's STOP page
 * (family text), not the UM, which is silent.]""")
edit(H, """     * NOT modelled here, disclosed: the TRACE exception's own path out
     * of the stopped state (trace is not modelled at all), and the
     * external RESET/HALT lines.
     */
    int stopped;""", """     * NOT modelled here, disclosed: the TRACE exception's own path out
     * of the stopped state (trace is not modelled at all), and the
     * external RESET/HALT lines.
     * [R0565 (ADR-0087 D6): the trace's path out IS modelled - a third
     * writer, am_cpu_take_trace, clears `stopped` when it takes a
     * pending trace; the RESET/HALT lines are still not.]
     */
    int stopped;""")
# the primitive's declaration: am_cpu_take_trace, after am_cpu_raise_address_error's declaration
s = open(root + "/" + H).read()
i = s.index("am_status_t am_cpu_raise_address_error(am_cpu_t *cpu, am_memory_t *memory,")
j = s.index(";", i) + 1
decl = """

/*
 * R0565 (ADR-0087 D4, RATIFIED 2026-11-22) - THE TRACE ENTRY. Takes the trace exception the instruction just executed left
 * pending (cpu->trace_pending, sampled from SR.T at that instruction's start, UM 6.3.8: "If the T bit is set (on) at the
 * beginning of the execution of an instruction, a trace exception is generated after the instruction is completed").
 * Rejects NULL (AM_ERROR_INVALID_ARGUMENT), an uninitialized cpu (AM_ERROR_NOT_INITIALIZED) and an absent pending trace
 * (AM_ERROR_INVALID_ARGUMENT). Then am_cpu_raise_exception(cpu, memory, 9): the short frame (the PC of the next instruction,
 * the SR copy), S set, T cleared, vector 9, Table 8-14's Trace 34(4/3) published EXACT. ONLY ON SUCCESS it clears
 * trace_pending and `stopped` (a traced STOP ends here, D6); on failure it changes neither, so the next step retries the
 * trace entry (the untouched-on-failure contract). The machine calls it as the step's first clause, before the boundary
 * poll (ADR-0087 D4; ADR-0015 D10 as annotated).
 */
am_status_t am_cpu_take_trace(am_cpu_t *cpu, am_memory_t *memory);"""
s = s[:j] + decl + s[j:]
open(root + "/" + H, "w").write(s)
# ---------------- am_cpu.c: the cell table comment and vector 9's cell
edit(C, """ *   - 9 (Trace): no code generates it yet;""", """ *   - 9 (Trace): no code generates it yet; [R0565 (ADR-0087, RATIFIED
 *     2026-11-22): it does now - am_cpu_take_trace - and vector 9 has
 *     its Table 8-14 row, Trace 34(4/3), below]""")
edit(C, """static int timing_exception_entry_cell(uint8_t vector_number, am_cpu_timing_cell_t *out_cell)
{
    if (vector_number >= 32u && vector_number <= 47u) {""", """static int timing_exception_entry_cell(uint8_t vector_number, am_cpu_timing_cell_t *out_cell)
{
    if (vector_number == 9u) {
        out_cell->n = 34u; out_cell->r = 4u; out_cell->w = 3u; /* Trace, Table 8-14 (R0565, ADR-0087 D4) */
        return 1;
    }
    if (vector_number >= 32u && vector_number <= 47u) {""")
# reset: clear the two fields
edit(C, """    cpu->reset_line = 0;
    /* R0326: the field belongs to the commit block, so the failure""", """    cpu->reset_line = 0;
    /* R0565 (ADR-0011 A1, ADR-0087 D1): no instruction is executing and no
     * trace is pending after a reset (the reset exception drops a trace,
     * UM 6.3.8). In the commit block for `stopped`'s reason; am_cpu_init's
     * memset covers both. */
    cpu->cur_opcode = 0u;
    cpu->trace_pending = 0u;
    /* R0326: the field belongs to the commit block, so the failure""")
# raise_exception: D2
edit(C, """    if (timing_exception_entry_cell(vector_number, &entry_cell)) {
        timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, &entry_cell);
    }
    return AM_OK;
}""", """    if (timing_exception_entry_cell(vector_number, &entry_cell)) {
        timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, &entry_cell);
    }
    /* R0565 (ADR-0087 D2): an illegal (4), privileged (8) or line A/F (10,
     * 11) instruction is not traced - "If the instruction is not executed
     * because ... the instruction is illegal or privileged, the trace
     * exception does not occur" (UM 6.3.8; line A/F by UM 6.3.6's
     * "Illegal and Unimplemented Instructions" [inferred]). TRAP, TRAPV,
     * CHK and divide by zero keep it (D3). On success only. */
    if (vector_number == 4u || vector_number == 8u || vector_number == 10u || vector_number == 11u) {
        cpu->trace_pending = 0u;
    }
    return AM_OK;
}

/*
 * R0565 (ADR-0087 D4, RATIFIED 2026-11-22) - the trace entry; the contract is at its declaration in am_cpu.h. The CPU
 * module stays the only writer of CPU state (Manifest Sec 15.6): the machine reads trace_pending and calls this.
 */
am_status_t am_cpu_take_trace(am_cpu_t *cpu, am_memory_t *memory)
{
    am_status_t status;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (cpu->trace_pending == 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_cpu_raise_exception(cpu, memory, 9u);
    if (status != AM_OK) {
        return status;   /* trace_pending and stopped untouched: the next step retries the entry */
    }
    cpu->trace_pending = 0u;
    cpu->stopped = 0;    /* D6: a traced STOP resumes through its trace (PRM STOP, the family text) */
    return AM_OK;
}

/*
 * R0565 (ADR-0011 Amendment A1, RATIFIED 2026-11-22; convention CC-47) - THE BYTES OF THE INSTRUCTION CONSUMED BEFORE A
 * DATA ACCESS FAULTED: 2 (the opcode word) + the extension words read before the faulting access, so that a data-access
 * Address Error stacks X + ae_consumed_bytes (UM 6.3.9.1: "advanced 2-10 bytes beyond the address of the first word of the
 * instruction that made the reference causing the bus error"; 6.3.10: the same for an address error). Extension words are
 * consumed in instruction-stream order, each operand's immediately before its first access, so for every instruction but
 * MOVE this is the instruction's length, and for MOVE a source fault excludes the destination's words. This instruction's
 * own words only (his E-1 a): WinUAE's prefetch adjustments are not followed (R-AE-PREFETCH).
 *
 * Decoded from cpu->cur_opcode, the opcode word am_cpu_execute_instruction stored before dispatch; it reads no memory and
 * costs nothing on the hot path. THE TABLE, in this order (spec section E item 3):
 *   MOVE/MOVEA (lines 1-3)                         2 + src (read) / 2 + src + dst (write); sizes in BYTES (1, 2, 4)
 *   0000 1000 xx eeeeee  static bit ops            2 + 2 + ea
 *   0000 ddd1 xx 001 aaa MOVEP                     2 + 2
 *   0000 ddd1 xx eeeeee  dynamic bit ops           2 + ea
 *   ORI/ANDI/EORI to CCR and SR                    4
 *   0000 xxx0 ss eeeeee  the other immediates      2 + (ss == 10 ? 4 : 2) + ea
 *   0100 1x00 1s eeeeee, mode >= 2  MOVEM          2 + 2 + ea
 *   0100 1110 0101 0rrr  LINK                      4
 *   0100 1110 0111 0010  STOP                      4
 *   0100 1110 01xx xxxx  every other (TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR)   2
 *   0110 cccc dddddddd   Bcc/BSR                   d8 == 0 ? 4 : 2
 *   0101 cccc 11 001 rrr DBcc                      4
 *   1110 xxxx ss xxxxxx, ss != 11  register shifts 2 (bits 5-3 are a count/register and a type, not a mode)
 *   1110 0xxx 11 eeeeee  memory shifts             2 + ea
 *   every other <ea> form (lines 4, 5, 8, 9, B, C, D)   2 + ea, the size from the size field where the <ea> may be #imm
 *   register-only forms (the <ea> mode 0 or 1, the register-pair forms)   2 (ea is 0 for modes 0 and 1)
 * Two lines carry no <ea> in bits 5-0 and the table names no row for them; they are given the opcode word alone, 2, so the
 * function has no undefined input: line 7 (MOVEQ, register-only) and lines A/F (unimplemented, vector 10/11). None of them,
 * nor the register-only forms, the CCR/SR immediates or the register shifts, can reach this function at a data fault.
 */
static uint32_t ea_extension_bytes(uint8_t mode, uint8_t reg, uint8_t size);

static uint32_t ae_consumed_bytes(uint16_t op, uint8_t is_write)
{
    uint8_t mode = (uint8_t)((op >> 3) & 7u);
    uint8_t reg = (uint8_t)(op & 7u);

    switch (op >> 12) {
    case 0x1u: case 0x2u: case 0x3u: {
        /* MOVE/MOVEA: MOVE's size code 1 = byte, 3 = word, 2 = long, converted to BYTES (ea_extension_bytes tests 4) */
        uint8_t nb = (uint8_t)(((op >> 12) == 1u) ? 1u : (((op >> 12) == 3u) ? 2u : 4u));
        uint32_t src = ea_extension_bytes(mode, reg, nb);

        if (is_write == 0u) {
            return 2u + src;
        }
        return 2u + src + ea_extension_bytes((uint8_t)((op >> 6) & 7u), (uint8_t)((op >> 9) & 7u), nb);
    }
    case 0x0u: {
        uint8_t ss = (uint8_t)((op >> 6) & 3u);

        if ((op & 0xFF00u) == 0x0800u) {
            return 2u + 2u + ea_extension_bytes(mode, reg, 1u);           /* static bit ops: the bit-number word */
        }
        if ((op & 0x0138u) == 0x0108u) {
            return 2u + 2u;                                                /* MOVEP: its displacement word */
        }
        if ((op & 0x0100u) != 0u) {
            return 2u + ea_extension_bytes(mode, reg, 1u);                 /* dynamic bit ops */
        }
        if (op == 0x003Cu || op == 0x007Cu || op == 0x023Cu || op == 0x027Cu || op == 0x0A3Cu || op == 0x0A7Cu) {
            return 4u;                                                     /* ORI/ANDI/EORI to CCR and to SR */
        }
        return 2u + ((ss == 2u) ? 4u : 2u)
                  + ea_extension_bytes(mode, reg, (uint8_t)((ss == 0u) ? 1u : ((ss == 1u) ? 2u : 4u)));   /* the immediates */
    }
    case 0x4u:
        if ((op & 0xFB80u) == 0x4880u && mode >= 2u) {
            return 2u + 2u + ea_extension_bytes(mode, reg, 2u);           /* MOVEM: the register mask word */
        }
        if ((op & 0xFFF8u) == 0x4E50u) {
            return 2u + 2u;                                                /* LINK: its displacement word */
        }
        if (op == 0x4E72u) {
            return 2u + 2u;                                                /* STOP: its immediate */
        }
        if ((op & 0xFFC0u) == 0x4E40u) {
            return 2u;                                                     /* TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR */
        }
        return 2u + ea_extension_bytes(mode, reg, 2u);                     /* no line-4 form has a long #imm on a 68000 */
    case 0x5u:
        if ((op & 0x00F8u) == 0x00C8u) {
            return 4u;                                                     /* DBcc: its displacement word */
        }
        return 2u + ea_extension_bytes(mode, reg, 2u);                     /* ADDQ, SUBQ, Scc */
    case 0x6u:
        return ((op & 0x00FFu) == 0u) ? 4u : 2u;                           /* Bcc/BSR: a 16-bit displacement word or none */
    case 0x8u: case 0x9u: case 0xBu: case 0xCu: case 0xDu: {
        uint8_t opmode = (uint8_t)((op >> 6) & 7u);
        uint8_t line = (uint8_t)(op >> 12);
        uint8_t nb = (uint8_t)((opmode == 2u || (opmode == 7u && (line == 0x9u || line == 0xBu || line == 0xDu))) ? 4u : 2u);

        return 2u + ea_extension_bytes(mode, reg, nb);                     /* .L, or ADDA/SUBA/CMPA .L: a long #imm */
    }
    case 0xEu:
        if (((op >> 6) & 3u) != 3u) {
            return 2u;                                                     /* register shifts and rotates */
        }
        return 2u + ea_extension_bytes(mode, reg, 2u);                     /* memory shifts */
    default:
        return 2u;                                                         /* line 7 (MOVEQ), lines A and F */
    }
}""")
# raise_address_error: pushed pc + clear trace_pending on success
edit(C, """    status = am_memory_write32(memory, new_ssp + 10u, cpu->pc);
    if (status != AM_OK) {
        return status; /* cpu AND memory both completely untouched: the pc push failed first */
    }
    status = am_memory_write16(memory, new_ssp + 8u, old_sr);""", """    /* R0565 (ADR-0011 Amendment A1, CC-47): a DATA access stacks X + 2 + the
     * extension bytes consumed before it (ae_consumed_bytes, from the
     * executing opcode; cpu->pc is still X - handlers never advance pc
     * before their accesses succeed). The instruction-fetch case keeps the
     * odd fetch address, out of R0565's scope (R-AE-FETCHPC). */
    pushed_pc = (is_instruction != 0u) ? cpu->pc : cpu->pc + ae_consumed_bytes(cpu->cur_opcode, is_write);
    status = am_memory_write32(memory, new_ssp + 10u, pushed_pc);
    if (status != AM_OK) {
        return status; /* cpu AND memory both completely untouched: the pc push failed first */
    }
    status = am_memory_write16(memory, new_ssp + 8u, old_sr);""")
edit(C, """    uint32_t new_ssp;
    uint16_t old_sr;
    uint16_t status_word;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }""", """    uint32_t new_ssp;
    uint32_t pushed_pc;
    uint16_t old_sr;
    uint16_t status_word;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }""")
edit(C, """    /* Real hardware push order: pc first (highest address, new_ssp+10), sr second
     * (new_ssp+8), ir third (new_ssp+6, disclosed placeholder - see am_cpu_raise_
     * address_error's own doc comment), fault_address fourth (new_ssp+2), status
     * word last (new_ssp+0, the new top of stack). */""", """    /* Real hardware push order: pc first (highest address, new_ssp+10), sr second
     * (new_ssp+8), ir third (new_ssp+6, disclosed placeholder - see am_cpu_raise_
     * address_error's own doc comment), fault_address fourth (new_ssp+2), status
     * word last (new_ssp+0, the new top of stack). [R0565 (ADR-0011 A1): the
     * pc pushed for a DATA access is X + 2 + E, CC-47, below.] */""")
edit(C, """    timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION,
                        &k_timing_address_error_entry);""", """    timing_publish_cell(cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION,
                        &k_timing_address_error_entry);
    /* R0565 (ADR-0087 D2): an instruction aborted by an address error is not
     * traced (UM 6.3.8) - every caller: the data wrappers and the odd-pc
     * fetch check (whose trace D8 has already dropped). On success only. */
    cpu->trace_pending = 0u;""")
# wrappers' comment annotation
edit(C, """ * Only a first representative slice of handlers is converted so far -
 * see ADR-0011's own Consequences for the tracked rollout campaign.
 */
static uint8_t data_access_function_code(const am_cpu_t *cpu)""", """ * Only a first representative slice of handlers is converted so far -
 * see ADR-0011's own Consequences for the tracked rollout campaign.
 *
 * [R0565 (ADR-0011 Amendment A1, RATIFIED 2026-11-22; CC-47): the frame
 * these wrappers raise no longer stacks the faulting instruction's own
 * address - am_cpu_raise_address_error stacks X + 2 + the extension
 * bytes consumed before the access (ae_consumed_bytes). The wrappers
 * themselves are unchanged.]
 */
static uint8_t data_access_function_code(const am_cpu_t *cpu)""")
print("EF ok", root)
