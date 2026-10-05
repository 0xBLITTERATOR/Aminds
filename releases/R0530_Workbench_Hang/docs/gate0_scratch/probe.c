/* R0530 Gate 0 research probe (scratch only): boot the Frozen Reference with an
 * ADF to field N, PC histogram over the last W fields, dump RAM, drive state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
#define NB 65536
static struct { uint32_t pc; uint64_t n; } h[NB];
static void note(uint32_t pc){ unsigned i=(pc>>1)&(NB-1),k; for(k=0;k<NB;k++){unsigned j=(i+k)&(NB-1);
 if(!h[j].n){h[j].pc=pc;h[j].n=1;return;} if(h[j].pc==pc){h[j].n++;return;}} }
static int cmp(const void*a,const void*b){const typeof(h[0])*x=a,*y=b;return (y->n>x->n)-(y->n<x->n);}
int main(int argc,char**argv){
 if(argc<6){fprintf(stderr,"probe rom adf fields window dumpfile\n");return 2;}
 FILE*f=fopen(argv[1],"rb"); if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2; fclose(f);
 f=fopen(argv[2],"rb"); if(fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes)return 2; fclose(f);
 uint32_t N=atoi(argv[3]), W=atoi(argv[4]);
 if(am_machine_init(&m)||am_memory_load_rom(&m.memory,rom,sizeof rom)||am_machine_reset(&m)||am_machine_disk_insert(&m,&med)){puts("setup failed");return 3;}
 uint32_t lastcyl=999, lastmotor=9;
 while(m.timing.frame<N){
   if(m.timing.frame>=N-W) note(m.cpu.pc);
   if(m.drive.cyl!=lastcyl||m.drive.motor!=lastmotor){ if(getenv("DRV")) printf("field %u cyl %u side %u motor %u\n",m.timing.frame,m.drive.cyl,m.drive.side,m.drive.motor); lastcyl=m.drive.cyl; lastmotor=m.drive.motor;}
   if(am_machine_step(&m)!=AM_OK){printf("step fail pc=%08X\n",m.cpu.pc);return 4;}
 }
 printf("field %u pc=%08X sr=%04X usp=%08X ssp=%08X\n",m.timing.frame,m.cpu.pc,m.cpu.sr,m.cpu.usp,m.cpu.ssp);
 for(int i=0;i<8;i++)printf(" d%d=%08X",i,m.cpu.d[i]); puts("");
 for(int i=0;i<7;i++)printf(" a%d=%08X",i,m.cpu.a[i]); puts("");
 printf("stopped=%d dmacon=%04X intena=%04X intreq=%04X dsklen=%04X adkcon=%04X\n",m.cpu.stopped,m.chipset.dmacon,m.chipset.intena,m.chipset.intreq,m.chipset.dsk_len,m.chipset.adkcon);
 printf("drive cyl=%u side=%u motor=%u chng=%u trk_valid=%u trk_cyl=%u trk_side=%u dirty=%u bad_sectors=%u\n",m.drive.cyl,m.drive.side,m.drive.motor,m.drive.chng,m.drive.trk_valid,m.drive.trk_cyl,m.drive.trk_side,m.drive.trk_dirty,m.drive.bad_sectors);
 for(int c=0;c<2;c++){am_cia_t*x=c?&m.chipset.cia_b:&m.chipset.cia_a;
  printf("CIA-%c ta=%04X/%04X tb=%04X/%04X cra=%02X crb=%02X icr_data=%02X icr_mask=%02X irq=%u tod=%06X alarm=%06X tod_running=%u\n",c?'B':'A',x->ta.counter,x->ta.latch,x->tb.counter,x->tb.latch,x->cra,x->crb,x->icr_data,x->icr_mask,x->irq_line,x->tod,x->alarm,x->tod_running);}
 FILE*o=fopen(argv[5],"wb");
 for(uint32_t a=0;a<0x80000;a++){uint8_t b=0;am_memory_read8(&m.memory,a,&b);fputc(b,o);}
 for(uint32_t a=0xC00000;a<0xC80000;a++){uint8_t b=0;am_memory_read8(&m.memory,a,&b);fputc(b,o);}
 fclose(o);
 qsort(h,NB,sizeof h[0],cmp); unsigned long long tot=0; for(int i=0;i<NB;i++)tot+=h[i].n;
 printf("top PCs over last %u fields (%llu samples):\n",W,tot);
 for(int i=0;i<25&&h[i].n;i++)printf("  %08X %llu\n",h[i].pc,(unsigned long long)h[i].n);
 return 0;}
