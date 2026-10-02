/* Scratch instrument (not repository code): counts CPU accesses to custom
 * registers over a Reference run, per title, from the bus trace. */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static am_machine_t g_m; static unsigned char g_rom[262144]; static am_disk_medium_t g_med;
static am_bus_trace_record_t g_rec[400000]; static am_bus_trace_t g_tr;
static unsigned long long rd[512], wr[512], cyc=0, chip_cyc=0; static unsigned fields=0, want=0; static int done=0;
static void on_line(void *c, const am_display_line_t *l){(void)c;(void)l;}
static void on_frame(void *c){(void)c; fields++; if(fields>=want) done=1;}
static int load(const char*p,unsigned char*b,size_t cap,size_t*got){FILE*f=fopen(p,"rb");if(!f)return -1;*got=fread(b,1,cap,f);fclose(f);return 0;}
int main(int argc,char**argv){
  size_t n; am_display_sink_t ds; memset(&ds,0,sizeof ds);
  if(argc<4){fprintf(stderr,"rom adf fields\n");return 2;}
  want=(unsigned)atoi(argv[3]);
  if(am_machine_init(&g_m)!=AM_OK)return 3;
  if(load(argv[1],g_rom,sizeof g_rom,&n))return 2; if(am_memory_load_rom(&g_m.memory,g_rom,(uint32_t)n)!=AM_OK)return 3;
  if(am_machine_reset(&g_m)!=AM_OK)return 3;
  if(load(argv[2],g_med.bytes,sizeof g_med.bytes,&n))return 2; if(am_machine_disk_insert(&g_m,&g_med)!=AM_OK)return 3;
  ds.on_line=on_line; ds.on_frame=on_frame; ds.ctx=NULL; am_machine_attach_display_sink(&g_m,&ds);
  if(am_bus_trace_attach(&g_m.bus,&g_tr,g_rec,400000u)!=AM_OK)return 4;
  while(!done){
    uint32_t i;
    if(am_machine_step(&g_m)!=AM_OK)return 5;
    for(i=0;i<g_tr.count;i++){ const am_bus_trace_record_t*r=&g_rec[i]; if(r->kind!=AM_BUS_TRACE_CYCLE)continue; cyc++;
      if((r->address&0xFFF000u)==0xDFF000u){ unsigned reg=(r->address&0x1FFu)>>1; if(r->is_write)wr[reg]++; else rd[reg]++; }
      if(r->address<0x200000u||(r->address>=0xC00000u&&r->address<0xC80000u))chip_cyc++; }
    if(g_tr.dropped){fprintf(stderr,"dropped %u\n",(unsigned)g_tr.dropped);return 6;}
    g_tr.count=0;
  }
  printf("fields %u cpu_cycles %llu chip_or_slow %llu\n",fields,cyc,chip_cyc);
  { static const struct{unsigned reg;const char*nm;int w;}L[]={
    {0x002/2,"DMACONR",0},{0x004/2,"VPOSR",0},{0x006/2,"VHPOSR",0},{0x00E/2,"CLXDAT",0},{0x01A/2,"DSKBYTR",0},{0x01E/2,"INTREQR",0},{0x018/2,"SERDATR",0},
    {0x080/2,"COP1LCH",1},{0x082/2,"COP1LCL",1},{0x084/2,"COP2LCH",1},{0x086/2,"COP2LCL",1},{0x088/2,"COPJMP1",1},{0x08A/2,"COPJMP2",1},{0x02E/2,"COPCON",1},
    {0x096/2,"DMACON",1},{0x09A/2,"INTENA",1},{0x09C/2,"INTREQ",1},{0x100/2,"BPLCON0",1},{0x092/2,"DDFSTRT",1},{0x094/2,"DDFSTOP",1},{0x08E/2,"DIWSTRT",1},{0x090/2,"DIWSTOP",1},
    {0x058/2,"BLTSIZE",1},{0x024/2,"DSKLEN",1},{0x09E/2,"ADKCON",1},{0x0A0/2,"AUD0LCH",1},{0x0A6/2,"AUD0PER",1},{0x0A8/2,"AUD0VOL",1},{0x0B6/2,"AUD1PER",1},{0x0C6/2,"AUD2PER",1},{0x0D6/2,"AUD3PER",1}};
    unsigned k; unsigned long long audw=0; for(k=0x0A0/2;k<0x0E0/2;k++)audw+=wr[k];
    for(k=0;k<sizeof L/sizeof L[0];k++){ unsigned long long v=L[k].w?wr[L[k].reg]:rd[L[k].reg]; printf("%-8s %s %12llu  per_field %.3f\n",L[k].nm,L[k].w?"W":"R",v,(double)v/fields); }
    printf("AUDx*    W %12llu  per_field %.3f\n",audw,(double)audw/fields);
    { unsigned long long colw=0; for(k=0x180/2;k<0x1C0/2;k++)colw+=wr[k]; printf("COLORxx  W %12llu  per_field %.3f\n",colw,(double)colw/fields); }
    { unsigned long long sprw=0; for(k=0x120/2;k<0x180/2;k++)sprw+=wr[k]; printf("SPRx*    W %12llu  per_field %.3f\n",sprw,(double)sprw/fields); }
    { unsigned long long bplp=0; for(k=0x0E0/2;k<0x0F8/2;k++)bplp+=wr[k]; printf("BPLxPT   W %12llu  per_field %.3f\n",bplp,(double)bplp/fields); }
  }
  return 0; }
