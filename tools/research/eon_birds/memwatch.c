/* memwatch.c - RESEARCH ONLY: prints, at line 0 of every field in a window, the long words at the given addresses. */
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static uint16_t rd(uint32_t a){ uint16_t w=0; am_memory_storage_read16(&m.memory,a,&w); return w; }
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0); int na=argc-5; uint32_t ad[16]; for(int i=0;i<na&&i<16;i++) ad[i]=strtoul(argv[5+i],0,0);
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  uint32_t lastf=0xFFFFFFFF;
  while(m.timing.frame<f1){
    if(m.timing.frame>=f0 && m.timing.frame!=lastf){ lastf=m.timing.frame; printf("%u",lastf); for(int i=0;i<na;i++) printf(" %08X",((uint32_t)rd(ad[i])<<16)|rd(ad[i]+2)); printf("\n"); }
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;}
  }
  return 0;
}
