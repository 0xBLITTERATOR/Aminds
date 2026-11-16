/* pcprof.c - RESEARCH ONLY: exact per-PC instruction counts in a PC range and field window, top N. */
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static unsigned long long cnt[1<<19]; static unsigned long long cck[1<<19];
static uint16_t rd(uint32_t a){ uint16_t w=0; am_memory_storage_read16(&m.memory,a,&w); return w; }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0),lo=strtoul(argv[5],0,0),hi=strtoul(argv[6],0,0); int top=atoi(argv[7]);
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  while(m.timing.frame<f1){
    uint32_t pc=m.cpu.pc&0xFFFFFF; uint32_t t0=(uint32_t)m.timing.vpos*227u+m.timing.hpos; uint32_t fr=m.timing.frame;
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;}
    if(fr>=f0 && pc>=lo && pc<hi && ((pc-lo)>>1) < (1u<<19)){ uint32_t t1=(uint32_t)m.timing.vpos*227u+m.timing.hpos; if(m.timing.frame!=fr) t1+=312u*227u; cnt[(pc-lo)>>1]++; cck[(pc-lo)>>1]+=t1-t0; }
  }
  for(int k=0;k<top;k++){ unsigned long long best=0; int bi=-1; for(int i=0;i<(1<<19);i++) if(cck[i]>best){best=cck[i];bi=i;} if(bi<0)break;
    uint32_t pc=lo+2*bi; printf("%06X n=%llu cck=%llu cck/n=%.2f op=%04X %04X %04X\n",pc,cnt[bi],cck[bi],(double)cck[bi]/cnt[bi],rd(pc),rd(pc+2),rd(pc+4)); cck[bi]=0; }
  return 0;
}
