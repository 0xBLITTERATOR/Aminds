import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
C = "src/machine/am_cpu.c"
edit(C, """     * across a failed execution would let one RESET be consumed twice.
     */
    cpu->reset_line = 0;

    if ((cpu->pc & 1u) != 0u) {
        /* R0310/ADR-0010: instruction-fetch Address Error - checked BEFORE the opcode
         * read is even attempted, since the odd pc itself is the fault. function_code
         * 6=supervisor program, 2=user program (standard MC68000 function-code
         * encoding); is_write=0 (a read); is_instruction=1. */
        uint8_t function_code = ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) ? 6u : 2u;
        return am_cpu_raise_address_error(cpu, memory, cpu->pc, function_code, 0u, 1u);
    }""", """     * across a failed execution would let one RESET be consumed twice.
     */
    cpu->reset_line = 0;
    /*
     * R0565 (ADR-0087 D1, RATIFIED 2026-11-22) - T IS SAMPLED AT THE
     * INSTRUCTION'S START: "If the T bit is set (on) at the beginning of
     * the execution of an instruction, a trace exception is generated
     * after the instruction is completed" (UM 6.3.8). Beside reset_line,
     * before the odd-pc check (so a fetch Address Error drops it through
     * the primitive, D2) and before dispatch (so an SR write inside the
     * instruction moves nothing it began with, D7). The same stated
     * deviation from untouched-on-failure as reset_line: a transient report
     * about the instruction now executing. On ANY failed return it is
     * cleared again below (ADR-0015 D6's retry samples T at its own top).
     */
    cpu->trace_pending = (uint8_t)((cpu->sr & AM_CPU_SR_TRACE) != 0u);

    if ((cpu->pc & 1u) != 0u) {
        /* R0310/ADR-0010: instruction-fetch Address Error - checked BEFORE the opcode
         * read is even attempted, since the odd pc itself is the fault. function_code
         * 6=supervisor program, 2=user program (standard MC68000 function-code
         * encoding); is_write=0 (a read); is_instruction=1. */
        uint8_t function_code = ((cpu->sr & AM_CPU_SR_SUPERVISOR) != 0u) ? 6u : 2u;
        status = am_cpu_raise_address_error(cpu, memory, cpu->pc, function_code, 0u, 1u);
        if (status != AM_OK) {
            cpu->trace_pending = 0u;   /* R0565 (ADR-0087 D1): a failed execution leaves no trace pending */
        }
        return status;
    }""")
edit(C, """    status = am_memory_prefetch_read16(memory, cpu->pc, &opcode);
    if (status != AM_OK) {
        return status; /* cpu untouched */
    }""", """    status = am_memory_prefetch_read16(memory, cpu->pc, &opcode);
    if (status != AM_OK) {
        cpu->trace_pending = 0u;   /* R0565 (ADR-0087 D1): as it was before this call - the sample is undone */
        return status; /* cpu untouched */
    }""")
edit(C, """         * of them rather than deferring them.
         */
        return am_cpu_raise_exception(cpu, memory, 4u);
    }

    entry = &k_opcode_table[row - 1u];
    status = entry->handler(cpu, memory, opcode);""", """         * of them rather than deferring them.
         */
        cpu->cur_opcode = opcode;   /* R0565 (ADR-0011 A1): the field always names the opcode being executed */
        status = am_cpu_raise_exception(cpu, memory, 4u);
        if (status != AM_OK) {
            cpu->trace_pending = 0u;   /* R0565 (ADR-0087 D1) */
        }
        return status;
    }

    entry = &k_opcode_table[row - 1u];
    /* R0565 (ADR-0011 Amendment A1, CC-47): the executing opcode, read by
     * am_cpu_raise_address_error's ae_consumed_bytes if a data access of
     * this instruction faults. Immediately before dispatch; nothing else
     * writes it (A1.2 item 6: the second write ahead of dispatch, after
     * reset_line, on the same argument). */
    cpu->cur_opcode = opcode;
    status = entry->handler(cpu, memory, opcode);""")
edit(C, """    if (status == AM_OK && cpu->stopped == 0 && (cpu->pc & 1u) == 0u) {
        uint16_t ahead;
        (void)am_memory_read16(memory, cpu->pc, &ahead);
    }
    return status;
}""", """    if (status == AM_OK && cpu->stopped == 0 && (cpu->pc & 1u) == 0u) {
        uint16_t ahead;
        (void)am_memory_read16(memory, cpu->pc, &ahead);
    }
    /*
     * R0565 (ADR-0087 D8, CC-48 (1), decided by his answer within "a: tutte
     * raccomandate (Recommended)"): an instruction that completes with an
     * odd pc is not traced - the Address Error of the next fetch, raised as
     * today at the next execution's top, belongs to this instruction (UM
     * 6.3.8's "aborted by ... address error" [inferred]). Next to the
     * fetch-ahead's own pc test so the compiler shares it.
     */
    if (status == AM_OK && (cpu->pc & 1u) != 0u) {
        cpu->trace_pending = 0u;
    }
    /* R0565 (ADR-0087 D1, Gate 2 condition 7): a failed execution is retried
     * as the same work (ADR-0015 D6), and the retry samples T at its own
     * top; a flag left set would make the next step take a trace instead. */
    if (status != AM_OK) {
        cpu->trace_pending = 0u;
    }
    return status;
}""")
print("EF2 ok", root)
