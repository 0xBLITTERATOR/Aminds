/* regions.c - RESEARCH ONLY: prints transitions between 4 KB code regions (PC>>12) with field/line,
 * plus SR interrupt mask, in a field window. */
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0); unsigned sh=argc>5?strtoul(argv[5],0,0):12;
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  uint32_t last=0xFFFFFFFF; unsigned long n=0; uint32_t lf=0; uint16_t lv=0; uint16_t lsr=0;
  while(m.timing.frame<f1){
    uint32_t pc=m.cpu.pc&0xFFFFFF;
    if(m.timing.frame>=f0){
      uint32_t r=(pc>>sh)|((uint32_t)(m.cpu.sr>>8&7)<<24);
      if(r!=last){ if(last!=0xFFFFFFFF) printf("  %06X ipl%u  f=%u v=%u .. f=%u v=%u  n=%lu\n",(last&0xFFFFFF)<<sh,last>>24,lf,lv,m.timing.frame,m.timing.vpos,n); last=r; n=0; lf=m.timing.frame; lv=m.timing.vpos; }
      n++;
    }
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;}
  }
  return 0;
}
