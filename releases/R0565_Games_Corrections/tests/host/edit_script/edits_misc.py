# The edits made by hand after the scripted ones, restated as a script so they apply to any base sequence.
import sys, os
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
C = "src/machine/am_cpu.c"
edit(C, """        if ((op & 0xFFC0u) == 0x4E40u) {
            return 2u;                                                     /* TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR */
        }
        return 2u + ea_extension_bytes(mode, reg, 2u);                     /* no line-4 form has a long #imm on a 68000 */""", """        if ((op & 0xFFC0u) == 0x4E40u) {
            return 2u;                                                     /* TRAP, UNLK, MOVE USP, RESET, NOP, RTE, RTS, TRAPV, RTR */
        }
        if (op == 0x4AFCu) {
            return 2u;   /* ILLEGAL: no <ea> (its bits 5-0 are not an operand); vector 4, never a data fault */
        }
        return 2u + ea_extension_bytes(mode, reg, 2u);                     /* no line-4 form has a long #imm on a 68000 */""")
edit(C, """ * Two lines carry no <ea> in bits 5-0 and the table names no row for them; they are given the opcode word alone, 2, so the
 * function has no undefined input: line 7 (MOVEQ, register-only) and lines A/F (unimplemented, vector 10/11). None of them,""",
""" * Two lines and one opcode carry no <ea> in bits 5-0 and the table names no row for them; they are given the opcode word
 * alone, 2, so the function has no undefined input: line 7 (MOVEQ, register-only), lines A/F (unimplemented, vector 10/11)
 * and ILLEGAL $4AFC (whose bits 5-0 would otherwise decode as TAS #imm; found by T-E-LEN at Gate 3). None of them,""")
if os.path.exists(root + "/include/aminds/am_denise.h"):
    edit("include/aminds/am_denise.h", "#define AM_DEN_LAND_CAP  64u     /* the fetch-cell bound (49 in a hires line)       */",
         "#define AM_DEN_LAND_CAP  64u     /* the fetch-cell bound (49 in a hires line)       */  /* R0565 (ADR-0026 A3): 50 at hires $18/$D8; 64 still covers it */")
M = root + "/src/machine/am_machine.c"
s = open(M).read()
a = """    LH(x->icr_data); LH(x->icr_mask); LH(x->irq_line); LH(x->port_a_input); LH(x->port_b_input);
#undef LH"""
if a in s:
    edit("src/machine/am_machine.c", a, """    LH(x->icr_data); LH(x->icr_mask); LH(x->irq_line); LH(x->port_a_input); LH(x->port_b_input);
    LH(x->sdr_out_left); LH(x->sdr_out_pending);                        /* R0565 (ADR-0022 A2): the output-mode transmission */
#undef LH""")
    edit("src/machine/am_machine.c", """    LH(c->last_instruction_timing.r); LH(c->last_instruction_timing.w);
    g[2] = h;""", """    LH(c->last_instruction_timing.r); LH(c->last_instruction_timing.w);
    LH(c->cur_opcode); LH(c->trace_pending);                            /* R0565 (ADR-0011 A1, ADR-0087 D1) */
    g[2] = h;""")
print("misc ok", root)
