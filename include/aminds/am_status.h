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
    AM_ERROR_ALREADY_INITIALIZED
} am_status_t;

#endif /* AMINDS_AM_STATUS_H */
