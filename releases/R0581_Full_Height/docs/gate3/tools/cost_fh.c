/* R0581 Gate 3 cost measurement (relative, host): the REAL fb_on_line over one field, tall frame vs the 512 frame, WIDE margin, LACE clear. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { (void)s; }
#include "fh_oracle.h"
static inline uint64_t now(void){uint64_t t;__asm__ volatile("isb\n\tmrs %0, cntvct_el0":"=r"(t)::"memory");return t;}
int main(void){
  am_fb_rpi4_t fb; static am_display_line_t L[313]; static uint16_t C[313][4096];
  const geo_t gt = {72u,784u,572u,3136u,1u}, g5 = {72u,784u,512u,3136u,0u};
  if (fw_map()) return 1;
  { fw_step_t st[1] = {{FW_GRANT,784u,572u,3000u}}; fw_reset(st,1); if (am_fb_rpi4_init(&fb)) return 1; }
  for (uint32_t w=0; w<313; w++){ for(uint32_t u=0;u<4096;u++) C[w][u]=col_of(w,u); memset(&L[w],0,sizeof L[w]); L[w].colour=C[w]; L[w].vpos=(uint16_t)w; L[w].units=908; }
  uint64_t tt=0, t5=0; int N=300;
  for (int k=0;k<N;k++){
    const geo_t *gs[2]={&gt,&g5}; uint64_t *acc[2]={&tt,&t5};
    for (int j=0;j<2;j++){ int i=(k&1)?1-j:j; mkfb(&fb,gs[i],0,0,580u); am_display_sink_t s=am_fb_rpi4_sink(&fb); uint64_t a=now(); for(uint32_t w=0;w<313;w++) s.on_line(s.ctx,&L[w]); *acc[i]+=now()-a; }
  }
  printf("fb_on_line, one field: tall %.1f us, 512 %.1f us; tall/512 = %.3f (spec's store ratio 427,076 / 385,024 = %.3f)\n", tt/(double)N/24.0, t5/(double)N/24.0, tt/(double)t5, 427076.0/385024.0);
  return 0; }
