/*
 * am_disk_swap.c - R0529 (ADR-0071): the countdown of a disk swap that takes
 * Amiga time. See include/aminds/am_disk_swap.h; spec specs/swap_interval.md
 * Sec 2.
 *
 * This unit counts and calls nothing: no machine, no am_disk_io, no card, no
 * UART, no clock. Its five members are [driver], written and read only by
 * these functions on the bus thread.
 */
#include "aminds/am_disk_swap.h"

int am_disk_swap_init(am_disk_swap_t *sw, uint32_t interval)
{
    if (sw == NULL) { return AM_DISK_SWAP_ERR_ARG; }
    sw->interval = 0u;
    sw->fields = 0u;
    sw->elapsed = 0u;
    sw->ejected_at = 0u;
    sw->name = NULL;
    if (interval < AM_DISK_SWAP_FLOOR_FIELDS) { return AM_DISK_SWAP_ERR_FLOOR; }
    sw->interval = interval;
    return AM_DISK_SWAP_OK;
}

uint32_t am_disk_swap_interval(const am_disk_swap_t *sw)
{
    return (sw != NULL) ? sw->interval : 0u;
}

int am_disk_swap_busy(const am_disk_swap_t *sw)
{
    return (sw != NULL && sw->name != NULL) ? 1 : 0;
}

uint32_t am_disk_swap_fields(const am_disk_swap_t *sw)
{
    return (sw != NULL) ? sw->fields : 0u;
}

uint32_t am_disk_swap_due_field(const am_disk_swap_t *sw)
{
    return (sw != NULL) ? (uint32_t)(sw->ejected_at + sw->interval) : 0u;
}

const char *am_disk_swap_name(const am_disk_swap_t *sw)
{
    return (sw != NULL) ? sw->name : NULL;
}

int am_disk_swap_begin(am_disk_swap_t *sw, const char *name)
{
    if (sw == NULL || name == NULL) { return AM_DISK_SWAP_ERR_ARG; }
    if (sw->name != NULL) { return AM_DISK_SWAP_ERR_BUSY; }
    if (sw->interval < AM_DISK_SWAP_FLOOR_FIELDS) { return AM_DISK_SWAP_ERR_FLOOR; }
    sw->elapsed = 0u;
    sw->ejected_at = sw->fields;
    sw->name = name;
    return AM_DISK_SWAP_OK;
}

int am_disk_swap_boundary(am_disk_swap_t *sw, const char **name_out)
{
    if (sw == NULL) { return AM_DISK_SWAP_IDLE; }
    sw->fields++;
    if (sw->name == NULL) { return AM_DISK_SWAP_IDLE; }
    sw->elapsed++;
    if (sw->elapsed < sw->interval) { return AM_DISK_SWAP_WAIT; }
    if (name_out != NULL) { *name_out = sw->name; }
    sw->name = NULL;
    return AM_DISK_SWAP_DUE;
}
