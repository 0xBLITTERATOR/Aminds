#include <stdio.h>
#include <stdint.h>
#include "aminds/am_chipset.h"
static uint16_t g_old_lut[64];   /* (cpf<<4)|sp -> CLXDAT bits; clxcon-independent */
static int g_old_ready = 0;

/* Build g_old_lut once: ADR-0039 step 4, over the 2-bit cpf and 4-bit sp
 * domain. Pure combination logic, no clxcon term - built once, shared. */
static void old_build(void)
{
    unsigned idx;

    if (g_old_ready) {
        return;
    }
    for (idx = 0u; idx < 64u; idx++) {
        int cpf1 = (int)((idx >> 5) & 1u);   /* index = (cpf1<<5)|(cpf2<<4)|sp */
        int cpf2 = (int)((idx >> 4) & 1u);
        int sp[4];
        uint16_t hits = 0u;
        unsigned k;

        for (k = 0u; k < 4u; k++) {
            sp[k] = (int)((idx >> k) & 1u);
        }
        if (cpf1 && cpf2) {
            hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_PF1_PF2);
        }
        for (k = 0u; k < 4u; k++) {
            if (sp[k]) {
                if (cpf1) {
                    hits = (uint16_t)(hits | (uint16_t)(AM_CHIPSET_CLXDAT_PF1_SP01 << k));
                }
                if (cpf2) {
                    hits = (uint16_t)(hits | (uint16_t)(AM_CHIPSET_CLXDAT_PF2_SP01 << k));
                }
            }
        }
        if (sp[0] && sp[1]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP23); }
        if (sp[0] && sp[2]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP45); }
        if (sp[0] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP67); }
        if (sp[1] && sp[2]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP23_SP45); }
        if (sp[1] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP23_SP67); }
        if (sp[2] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP45_SP67); }
        g_old_lut[idx] = hits;
    }
    g_old_ready = 1;
}

#define HB_(i,k) (((i) >> (k)) & 1u)
#define HK_(i,k) ((uint16_t)(((HB_(i,k) && HB_(i,5)) ? (AM_CHIPSET_CLXDAT_PF1_SP01 << (k)) : 0u) | ((HB_(i,k) && HB_(i,4)) ? (AM_CHIPSET_CLXDAT_PF2_SP01 << (k)) : 0u)))
#define HITS_(i) ((uint16_t)( ((HB_(i,5) && HB_(i,4)) ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u) \
    | HK_(i,0) | HK_(i,1) | HK_(i,2) | HK_(i,3) \
    | ((HB_(i,0) && HB_(i,1)) ? AM_CHIPSET_CLXDAT_SP01_SP23 : 0u) | ((HB_(i,0) && HB_(i,2)) ? AM_CHIPSET_CLXDAT_SP01_SP45 : 0u) \
    | ((HB_(i,0) && HB_(i,3)) ? AM_CHIPSET_CLXDAT_SP01_SP67 : 0u) | ((HB_(i,1) && HB_(i,2)) ? AM_CHIPSET_CLXDAT_SP23_SP45 : 0u) \
    | ((HB_(i,1) && HB_(i,3)) ? AM_CHIPSET_CLXDAT_SP23_SP67 : 0u) | ((HB_(i,2) && HB_(i,3)) ? AM_CHIPSET_CLXDAT_SP45_SP67 : 0u) ))
#define H4_(n) HITS_(n), HITS_((n)+1), HITS_((n)+2), HITS_((n)+3)
#define H16_(n) H4_(n), H4_((n)+4), H4_((n)+8), H4_((n)+12)
static const uint16_t g_clx_hits_lut[64] = { H16_(0), H16_(16), H16_(32), H16_(48) };

int main(void){unsigned i,bad=0; old_build(); for(i=0;i<64;i++) if(g_old_lut[i]!=g_clx_hits_lut[i]){bad++;printf("idx %u old %04x new %04x\n",i,g_old_lut[i],g_clx_hits_lut[i]);} printf("LUT entries compared 64, differing %u\n",bad); return bad!=0;}
