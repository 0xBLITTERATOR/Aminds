import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
M = "src/machine/am_machine.c"
edit(M, """     *     accumulating the previous attempt's cycles.
     */
    machine->bus.cpu_word_cycles = 0u;
""", """     *     accumulating the previous attempt's cycles.
     */
    machine->bus.cpu_word_cycles = 0u;

    /*
     * (1b) THE TRACE ENTRY, R0565 (ADR-0087 D4, RATIFIED 2026-11-22;
     *      convention CC-48 (2)): when the instruction the previous step
     *      executed began with SR.T set and was not dropped (D2, D8), THIS
     *      STEP IS ITS TRACE - "After the execution of the instruction is
     *      complete and before the start of the next instruction, exception
     *      processing for a trace begins" (UM 6.3.8) - and it is taken
     *      BEFORE the boundary poll below, because "Within group 1, trace
     *      has priority over external interrupts" (UM 6.2.3): a pending
     *      interrupt is taken at the next step's poll, its frame above the
     *      trace frame, and its handler returns to the trace handler.
     *      Placed immediately after clause (1)'s zeroing, so the trace step
     *      never charges the previous step's word cycles to its own
     *      boundary. The entry's vector read and pushes are timed bus cycles
     *      (CC-41's next sample is its last, D5); the boundary charges the
     *      published Trace 34(4/3) exactly as clause (ii) charges the
     *      interrupt's cell; the step-end stamp follows (R0563 D-A2.2). A
     *      failure follows clause (ii)'s contract: settle, return the
     *      status; am_cpu_take_trace left the trace pending, so the next
     *      step retries it. The flag is READ here and written nowhere in
     *      this file: the CPU module is its only writer (Sec 15.6).
     */
    if (machine->cpu.trace_pending) {
        status = am_cpu_take_trace(&machine->cpu, &machine->memory);
        if (status != AM_OK) {
            settle_status = am_bus_settle(&machine->bus, &machine->memory);
            if (settle_status != AM_OK) {
                return settle_status;
            }
            return status;
        }
        status = am_bus_instruction_boundary(&machine->bus,
                                             machine->cpu.last_instruction_timing.n,
                                             &machine->memory);
        machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 (ADR-0023 A2, D-A2.2): the step-end stamp */
        return status;
    }
""")
edit(M, """     *     boundary-pending source (trace, or an external reset) must
     *     implement Table 6-3's ordering at this point and must not
     *     assume this code already does.""", """     *     boundary-pending source (trace, or an external reset) must
     *     implement Table 6-3's ordering at this point and must not
     *     assume this code already does.
     *     [R0565 (ADR-0087 D4): DISCHARGED FOR TRACE - a pending trace is
     *     the step's clause (1b) above, taken before this poll, so trace
     *     precedes the interrupt as Table 6-3 and UM 6.2.3 order them. The
     *     external reset stays named.]""")
edit(M, """         *     The flag is READ here and written nowhere in this file.
         *     Its two writers are handle_stop and
         *     am_cpu_request_autovector_interrupt, both inside the CPU
         *     module (Manifest Sec 15.6, ADR-0015 Decision 10).""", """         *     The flag is READ here and written nowhere in this file.
         *     Its two writers are handle_stop and
         *     am_cpu_request_autovector_interrupt, both inside the CPU
         *     module (Manifest Sec 15.6, ADR-0015 Decision 10).
         *     [R0565 (ADR-0087 D6): a third, am_cpu_take_trace - a STOP
         *     that began with T = 1 leaves the stopped state through
         *     clause (1b)'s trace entry, not through clause (ii).]""")
print("F machine ok", root)
