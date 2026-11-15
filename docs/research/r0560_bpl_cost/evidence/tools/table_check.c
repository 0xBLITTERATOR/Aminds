/* R0560 Gate 0: the 16-cell table against the R0556 remap, for every 16-bit BPLCON0 value (65,536). Same expressions as src/machine/am_chipset.c. */
#include <stdio.h>
#include <stdint.h>
static const uint8_t k_bpl_bpu_eff[16] = { 0,1,2,3,4,5,6,4, 0,1,2,3,4,5,6,7 };
int main(void){ unsigned v, bad=0;
  for (v=0; v<65536u; v++){ uint16_t b=(uint16_t)v; int hires=(b&0x8000u)!=0u; uint8_t bpu=(uint8_t)((b>>12)&7u);
    if (bpu==7u && !hires) bpu=4u;
    if (k_bpl_bpu_eff[(b>>12)&15u]!=bpu) bad++;
    /* am_ep_bpl_class's old gate form against the new: nonzero and not the hires-7 shut case */
    { uint8_t raw=(uint8_t)((b>>12)&7u); int old=(raw!=0u && (raw!=7u || !hires)); uint8_t e=k_bpl_bpu_eff[(b>>12)&15u]; int nw=(e!=0u && e!=7u); if(old!=nw) bad++; } }
  printf("values 65536 mismatches %u\n",bad); return bad!=0; }
