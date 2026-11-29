/*
 * test_fr_geom_twin.c - R0575 T-FR-GEOM (spec 1.3 (b), 14.1): the HOST TWIN of main.c's two _Static_asserts (main.c is not compiled on the host): the same expressions over the same two headers.
 * run_fr_tests.sh also greps main.c and requires its assert text to equal the copy below, so the twin cannot drift; mutant M15 changes AM_DM_COLS in a scratch header and requires THIS unit to fail.
 */
#include <stdint.h>
#include "am_fb_rpi4.h"
#include "am_disk_menu.h"
_Static_assert(AM_DM_COLS == AM_FB_PANEL_COLS && AM_DM_ROWS == AM_FB_PANEL_ROWS && AM_DM_PAGE == AM_FB_PANEL_ROWS - 6u,
               "the menu's grid is the panel's (spec C-11)");
_Static_assert(AM_DM_ATTR_TEXT == AM_FB_PANEL_ATTR_TEXT && AM_DM_ATTR_BAR == AM_FB_PANEL_ATTR_BAR
               && AM_DM_ATTR_RULE == AM_FB_PANEL_ATTR_RULE, "the composer's attributes are the panel's");
int main(void) { return 0; }
