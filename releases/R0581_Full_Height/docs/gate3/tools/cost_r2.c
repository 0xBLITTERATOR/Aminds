/* cost_r2.c - R0581 Gate 3 ROUND 2 cost measurement (his "Q-1 (b) alleggerisci", 2026-12-06; docs/gate3/round2_design.txt section 5). Model in force: Opus 5.5.
 * RELATIVE, HOST ONLY: the REAL fb_on_line (through am_fb_rpi4_sink) over whole fields - the tall frame (784 x 572) and the 512 frame (784 x 512), WIDE margin,
 * LACE clear and LACE set, every line 908 units (the full head) - timed with CNTVCT (24 MHz on this host), the four kinds interleaved so drift spreads evenly.
 * Built once against round 1's driver (tests/host/r2/am_fb_rpi4_round1.c.txt) and once against the tree's by run_cost_r2.sh, the same flags; the ratio
 * round 2 / round 1 is the instrument. THE LIMIT: this host's memory system is not the board's (section 5): the board decides at S2. round 1's cost_fh.c is
 * this file's shape (not edited). Usage: cost_r2 [fields per kind, default 300]   prints ns per field for each kind */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { (void)s; }
#include "fh_oracle.h"
static inline uint64_t now(void){uint64_t t;__asm__ volatile("isb\n\tmrs %0, cntvct_el0":"=r"(t)::"memory");return t;}
int main(int argc, char **argv){
  am_fb_rpi4_t fb; static am_display_line_t L[313]; static uint16_t C[313][4096];
  const geo_t gt = {72u,784u,572u,3136u,1u}, g5 = {72u,784u,512u,3136u,0u};
  int N = argc > 1 ? atoi(argv[1]) : 300;
  if (fw_map()) return 1;
  { fw_step_t st[1] = {{FW_GRANT,784u,572u,3000u}}; fw_reset(st,1); if (am_fb_rpi4_init(&fb)) return 1; }
  for (uint32_t w=0; w<313; w++){ for(uint32_t u=0;u<4096;u++) C[w][u]=col_of(w,u); memset(&L[w],0,sizeof L[w]); L[w].colour=C[w]; L[w].vpos=(uint16_t)w; L[w].units=908; }
  uint64_t acc[4] = {0,0,0,0}; const geo_t *gs[4] = {&gt,&g5,&gt,&g5}; unsigned lc[4] = {0,0,1,1};
  for (int k=0;k<N;k++) for (int j=0;j<4;j++){ int i=(j+k)&3; mkfb(&fb,gs[i],lc[i],(unsigned)(k&1),580u); am_display_sink_t s=am_fb_rpi4_sink(&fb); uint64_t a=now(); for(uint32_t w=0;w<313;w++) s.on_line(s.ctx,&L[w]); acc[i]+=now()-a; }
  printf("ns/field: tall %llu  512 %llu  tall-LACE %llu  512-LACE %llu\n", (unsigned long long)(acc[0]*1000ull/24ull/(unsigned)N), (unsigned long long)(acc[1]*1000ull/24ull/(unsigned)N),
         (unsigned long long)(acc[2]*1000ull/24ull/(unsigned)N), (unsigned long long)(acc[3]*1000ull/24ull/(unsigned)N));
  return 0; }
