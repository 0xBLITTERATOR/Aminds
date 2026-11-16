/* cpu_probe.c - RESEARCH ONLY. Finds the CPU code that writes a memory range
 * (bus trace), and traces instructions (PC, opcode words, registers) in a PC
 * range, inside a field window. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_bus.h"
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
static am_bus_trace_record_t trec[512]; static am_bus_trace_t tr;
static uint16_t rd(uint32_t a){ uint16_t w=0; am_memory_storage_read16(&m.memory,a&0xFFFFFEu,&w); return w; }
int main(int argc,char**argv){
  if(argc<9){fprintf(stderr,"rom adf f0 f1 wlo whi pclo pchi [maxtrace]\n");return 2;}
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0),wlo=strtoul(argv[5],0,0),whi=strtoul(argv[6],0,0),plo=strtoul(argv[7],0,0),phi=strtoul(argv[8],0,0);
  long maxt = argc>9? strtol(argv[9],0,0) : 200000;
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  am_bus_trace_attach(&m.bus,&tr,trec,512);
  static unsigned long long wcount[1<<16]; static uint32_t wpc[1<<16]; int nw=0;
  while(m.timing.frame<f1){
    uint32_t pc=m.cpu.pc; uint32_t fr=m.timing.frame; uint16_t v=m.timing.vpos;
    int in = fr>=f0;
    if(in && pc>=plo && pc<phi && maxt>0){
      maxt--;
      printf("I f=%u v=%u pc=%06X op=%04X %04X %04X d=%08X %08X %08X %08X %08X %08X %08X %08X a=%08X %08X %08X %08X %08X %08X %08X sr=%04X\n",fr,v,pc,rd(pc),rd(pc+2),rd(pc+4),
        m.cpu.d[0],m.cpu.d[1],m.cpu.d[2],m.cpu.d[3],m.cpu.d[4],m.cpu.d[5],m.cpu.d[6],m.cpu.d[7],m.cpu.a[0],m.cpu.a[1],m.cpu.a[2],m.cpu.a[3],m.cpu.a[4],m.cpu.a[5],m.cpu.a[6],m.cpu.sr);
    }
    tr.count=0; tr.dropped=0;
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;}
    if(!in) continue;
    for(unsigned k=0;k<tr.count;k++){ const am_bus_trace_record_t*r=&trec[k]; uint32_t a=r->address&0xFFFFFFu;
      if(r->kind==AM_BUS_TRACE_CYCLE && r->is_write && a>=wlo && a<whi){
        int j; for(j=0;j<nw;j++) if(wpc[j]==pc) break; if(j==nw && nw<65535){wpc[nw++]=pc;} wcount[j]++;
      }}
  }
  for(int j=0;j<nw;j++) printf("WPC %06X %llu\n",wpc[j],wcount[j]);
  return 0;
}
