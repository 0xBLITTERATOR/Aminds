/*
 * am_status.h
 *
 * Shared status/error type used across every Aminds module, as required
 * by releases/R0001_Project_Foundation/specs/coding_standard.md ("no
 * silent failure: every non-void return value that indicates an error
 * must be checked at the call site").
 *
 * Introduced in R0002 - Machine Skeleton, since R0001 had no code that
 * needed it.
 */
#ifndef AMINDS_AM_STATUS_H
#define AMINDS_AM_STATUS_H

typedef enum am_status {
    AM_OK = 0,
    AM_ERROR_INVALID_ARGUMENT,
    AM_ERROR_NOT_INITIALIZED,
    AM_ERROR_ALREADY_INITIALIZED,
    /*
     * Introduced in R0004 - CPU Instruction Cycle. Reported when a
     * fetched opcode has no decode entry yet. Deliberately NOT named
     * "illegal instruction": most rejected opcodes are legally defined
     * MC68000 instructions Aminds has simply not decoded yet, not
     * opcodes the real hardware would fault on (Manifest Sec 20.2,
     * Sec 4.2). Reserve "illegal instruction" for when the real
     * MC68000 Illegal Instruction exception (vector 4) is modeled.
     */
    AM_ERROR_OPCODE_NOT_IMPLEMENTED,
    /* R0518 (ADR-0066 R-DN1): a bounded record or ring is full - never a
     * dropped entry; the step reports it. */
    AM_ERROR_CAPACITY
#ifdef AM_CORES
    ,
    /* R0541 (ADR-0080 D6.3, D10.4, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): a core-0 wait on the
     * worker expired - Delta (or Delta_lock) passed with no progress; the bus's stall record names the wait. The step returns it before
     * the capacity status. Under AM_CORES only; the enumerator's value is R0542's to pin in the FATAL grammar (SPEC 11.4). */
    AM_ERROR_WORKER_STALLED
#endif
} am_status_t;

#endif /* AMINDS_AM_STATUS_H */
