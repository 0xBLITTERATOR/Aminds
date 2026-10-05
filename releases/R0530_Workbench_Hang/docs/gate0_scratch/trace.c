#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
int main(int argc,char**argv){
 FILE*f=fopen(argv[1],"rb"); if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2; fclose(f);
 f=fopen(argv[2],"rb"); if(fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes)return 2; fclose(f);
 uint32_t F0=atoi(argv[3]),F1=atoi(argv[4]);
 am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&med);
 am_cia_t *a=&m.chipset.cia_a;
 uint8_t pirq=0,pmask=0,pdata=0; uint16_t pintreq=0,pintena=0; uint8_t pcrb=0;
 uint32_t ppc=0;
 while(m.timing.frame<F1){
   if(m.timing.frame>=F0){
     int ports=(m.chipset.intreq>>3)&1, pports=(pintreq>>3)&1;
     if(a->irq_line!=pirq||a->icr_mask!=pmask||a->icr_data!=pdata||ports!=pports||a->crb!=pcrb||((m.chipset.intena^pintena)&0x4008))
       printf("f%u v%u h%u pc=%08X(prev %08X) irqA=%u mask=%02X data=%02X PORTS=%u intena=%04X crbA=%02X tbA=%04X/%04X sr=%04X\n",m.timing.frame,m.timing.vpos,m.timing.hpos,m.cpu.pc,ppc,a->irq_line,a->icr_mask,a->icr_data,ports,m.chipset.intena,a->crb,a->tb.counter,a->tb.latch,m.cpu.sr);
   }
   pirq=a->irq_line;pmask=a->icr_mask;pdata=a->icr_data;pintreq=m.chipset.intreq;pintena=m.chipset.intena;pcrb=a->crb;ppc=m.cpu.pc;
   am_machine_step(&m);
 }
 return 0;}
