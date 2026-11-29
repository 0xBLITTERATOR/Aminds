/*
 * ref_base_wrap.c - R0575 T-FR-ROWS's reference (specs/menu_frame.txt 12.0): main 77355793's menu unit VERBATIM (ref/base/am_disk_menu.c, its own header beside it: ref/base/am_disk_menu.h, so the
 * pinned composer composes at 80 cells whatever the live header says), compiled in its OWN translation unit with its public symbols renamed, in the shape the test binary is built for
 * (WRAP_EXT: the AM_EXT_DRIVES shape, the shipped image's; else the non-EXT shape, R0573's images'). The test code calls it through r0575_base_row_text, with `const void *` for the types of the
 * pinned header, whose layout this release does not change: sizeof and offsetof of every member are asserted below against the live header's, with the values written out.
 */
#ifdef WRAP_EXT
#define AM_EXT_DRIVES 1
#else
#undef AM_EXT_DRIVES
#endif
#define am_disk_menu_init             r0575b_am_disk_menu_init
#define am_disk_menu_filter_key       r0575b_am_disk_menu_filter_key
#define am_disk_menu_filter_pointing  r0575b_am_disk_menu_filter_pointing
#define am_disk_menu_reset            r0575b_am_disk_menu_reset
#define am_disk_menu_host             r0575b_am_disk_menu_host
#define am_disk_menu_host_step        r0575b_am_disk_menu_host_step
#define am_disk_menu_counters         r0575b_am_disk_menu_counters
#define am_disk_menu_drv_poll         r0575b_am_disk_menu_drv_poll
#define am_disk_menu_drv_view         r0575b_am_disk_menu_drv_view
#define am_disk_menu_drv_outcome      r0575b_am_disk_menu_drv_outcome
#define am_disk_menu_drv_answered     r0575b_am_disk_menu_drv_answered
#define am_dm_row_text                r0575b_am_dm_row_text
#define am_dm_light_form              r0575b_am_dm_light_form
#include "ref/base/am_disk_menu.c"
#include <stddef.h>
_Static_assert(AM_DM_COLS == 80u, "the pinned header is the base's: 80 cells");
#ifdef WRAP_EXT
_Static_assert(sizeof(am_dm_hostview_t) == 14 && offsetof(am_dm_hostview_t, status) == 1 && offsetof(am_dm_hostview_t, awaiting) == 2 && offsetof(am_dm_hostview_t, cursor) == 4
               && offsetof(am_dm_hostview_t, req_seq) == 6 && offsetof(am_dm_hostview_t, req_index_plus1) == 8 && offsetof(am_dm_hostview_t, pending) == 10
               && offsetof(am_dm_hostview_t, tab) == 11 && offsetof(am_dm_hostview_t, req_unit) == 12, "am_dm_hostview_t layout (EXT)");
_Static_assert(sizeof(am_dm_view_t) == 42 && offsetof(am_dm_view_t, place) == 2 && offsetof(am_dm_view_t, current) == 4 && offsetof(am_dm_view_t, drive) == 6 && offsetof(am_dm_view_t, busy) == 7
               && offsetof(am_dm_view_t, pend_unit) == 8 && offsetof(am_dm_view_t, u) == 10, "am_dm_view_t layout (EXT)");
unsigned r0575_base_row_text(const void *hv, const void *v, unsigned answered, unsigned aux, const void *names, unsigned row, char out[80], unsigned span[2])
{
    am_dm_span_t sp; unsigned a;
    a = r0575b_am_dm_row_text((const am_dm_hostview_t *)hv, (const am_dm_view_t *)v, (am_dm_outcome_t)answered, aux, (const am_dm_names_t *)names, row, out, &sp);
    span[0] = sp.c0; span[1] = sp.c1;
    return a;
}
#else
_Static_assert(sizeof(am_dm_hostview_t) == 12 && offsetof(am_dm_hostview_t, status) == 1 && offsetof(am_dm_hostview_t, awaiting) == 2 && offsetof(am_dm_hostview_t, cursor) == 4
               && offsetof(am_dm_hostview_t, req_seq) == 6 && offsetof(am_dm_hostview_t, req_index_plus1) == 8 && offsetof(am_dm_hostview_t, pending) == 10, "am_dm_hostview_t layout (non-EXT)");
_Static_assert(sizeof(am_dm_view_t) == 8 && offsetof(am_dm_view_t, place) == 2 && offsetof(am_dm_view_t, current) == 4 && offsetof(am_dm_view_t, drive) == 6 && offsetof(am_dm_view_t, busy) == 7, "am_dm_view_t layout (non-EXT)");
unsigned r0575_base_row_text(const void *hv, const void *v, unsigned answered, unsigned aux, const void *names, unsigned row, char out[80], unsigned span[2])
{
    unsigned a;
    (void)aux;
    a = r0575b_am_dm_row_text((const am_dm_hostview_t *)hv, (const am_dm_view_t *)v, (am_dm_outcome_t)answered, (const am_dm_names_t *)names, row, out);
    span[0] = span[1] = 0u;
    return a;
}
#endif
_Static_assert(sizeof(am_dm_names_t) == 24 && offsetof(am_dm_names_t, ctx) == 8 && offsetof(am_dm_names_t, foreign) == 16, "am_dm_names_t layout");
