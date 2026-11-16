/* pchist.c - RESEARCH ONLY: per-field histogram of executed instruction PCs by 256-byte page,
 * plus a list of 'first seen' PCs (entry points) per field in a window. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static uint32_t seen[(1<<20)/32];
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0); uint32_t mark=argc>5?strtoul(argv[5],0,0):0xFFFFFFFF;
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  static unsigned long h[65536]; uint32_t cur=0xFFFFFFFF;
  while(m.timing.frame<f1){
    uint32_t pc=m.cpu.pc&0xFFFFFF, fr=m.timing.frame;
    if(fr!=cur){ if(cur!=0xFFFFFFFF && cur>=f0){ printf("F %u:",cur); for(int i=0;i<65536;i++) if(h[i]>200) printf(" %04X00:%lu",i,h[i]); printf("\n"); } memset(h,0,sizeof h); cur=fr; }
    if(fr>=f0){ h[pc>>8]++; 
      uint32_t idx=(pc>>1)&((1<<20)-1);
      if(fr>=mark && !(seen[idx>>5]&(1u<<(idx&31)))){ seen[idx>>5]|=1u<<(idx&31); printf("NEW f=%u v=%u pc=%06X\n",fr,m.timing.vpos,pc);} 
      else if(fr<mark) seen[idx>>5]|=1u<<(idx&31);
    }
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;}
  }
  return 0;
}
