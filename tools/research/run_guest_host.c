/*
 * run_guest_host.c - RESEARCH ONLY (Roadmap §6): no Gates, no Freeze, may be
 * discarded. NOT wired into CMake and not part of any build.
 *
 * WHAT IT IS FOR. It boots the real Kickstart on the HOST machine model with a
 * given ADF and reports where the guest ends up: a PC histogram over the second
 * half of the run, the chipset state at the end, the model's own track buffer,
 * and a dump of guest RAM for disassembly. It exists because it turned
 * "Amiga demos stop at their first screen" into an exact diagnosis in one
 * sitting, WITH NO BOARD TIME AT ALL - and Francesco's board sessions are the
 * project's scarcest resource.
 *
 * IT VALIDATES ITSELF. Run it on Wb13_1.adf first: the guest must settle at
 * pc=$00FC0F94 with dmacon=$03F0 and color00=$005A, which is the SAME PC the
 * board's own status line prints. A verdict from an unvalidated instrument is
 * worth nothing.
 *
 * HANDLING. The ROM and the ADF are read IN PLACE from paths given on the
 * command line. Neither is ever copied into the tree, neither is committed, and
 * no byte of either content is printed.
 *
 * BUILD:
 *   gcc -O2 -I include -o /tmp/run_guest_host tools/research/run_guest_host.c \
 *       build_verify/libaminds_machine.a
 * USE:
 *   run_guest_host <kickstart.rom> <disk.adf> <millions-of-steps>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"

static am_machine_t m;
static am_disk_medium_t med;
static uint8_t rom[262144];

/* A tiny PC histogram: a hung guest revisits a handful of addresses. */
#define NBUCK 4096
static struct { uint32_t pc; uint64_t n; } h[NBUCK];
static void note(uint32_t pc){
    unsigned i = (pc >> 1) & (NBUCK-1), k;
    for (k=0;k<NBUCK;k++){ unsigned j=(i+k)&(NBUCK-1);
        if (h[j].n==0){h[j].pc=pc;h[j].n=1;return;}
        if (h[j].pc==pc){h[j].n++;return;} }
}
static int cmp(const void*a,const void*b){
    const typeof(h[0]) *x=a,*y=b; return (y->n>x->n)-(y->n<x->n); }

int main(int argc,char**argv){
    FILE*f; size_t got; uint64_t steps, budget;
    if(argc<4){fprintf(stderr,"usage: %s <rom> <adf> <Msteps> [dump-base]\n",argv[0]);return 2;}
    f=fopen(argv[1],"rb"); if(!f){perror("rom");return 2;}
    got=fread(rom,1,sizeof rom,f); fclose(f);
    if(got!=sizeof rom){fprintf(stderr,"rom is %zu bytes, expected %zu\n",got,sizeof rom);return 2;}
    f=fopen(argv[2],"rb"); if(!f){perror("adf");return 2;}
    got=fread(med.bytes,1,sizeof med.bytes,f); fclose(f);
    if(got!=sizeof med.bytes){fprintf(stderr,"adf is %zu bytes, expected %zu\n",got,sizeof med.bytes);return 2;}
    med.generation=0u;
    budget=(uint64_t)atoll(argv[3])*1000000ull;

    if(am_machine_init(&m)!=AM_OK){puts("init failed");return 3;}
    if(am_memory_load_rom(&m.memory,rom,(uint32_t)sizeof rom)!=AM_OK){puts("rom load failed");return 3;}
    if(am_machine_reset(&m)!=AM_OK){puts("reset failed");return 3;}
    if(am_machine_disk_insert(&m,&med)!=AM_OK){puts("insert failed");return 3;}
    printf("booting: reset PC=$%08X\n",m.cpu.pc);

    for(steps=0;steps<budget;steps++){
        am_status_t st;
        if(steps>(budget/2)) note(m.cpu.pc);   /* sample the SECOND half only */
        st=am_machine_step(&m);
        if(st!=AM_OK){
            printf("\n*** am_machine_step -> %d at PC=$%08X step %llu frame %u cck %llu\n",
                   (int)st,m.cpu.pc,(unsigned long long)steps,m.timing.frame,
                   (unsigned long long)m.timing.cck);
            return 4;
        }
        if((steps%20000000ull)==0ull)
            printf("  step %9llu  frame %6u  pc=$%08X dmacon=$%04X bplcon0=$%04X color00=$%04X intena=$%04X\n",
                   (unsigned long long)steps,m.timing.frame,m.cpu.pc,
                   m.chipset.dmacon,m.chipset.bplcon0,m.chipset.den_color[0],m.chipset.intena);
    }
    printf("\nfinal: frame=%u cck=%llu pc=$%08X dmacon=$%04X bplcon0=$%04X intena=$%04X intreq=$%04X\n",
           m.timing.frame,(unsigned long long)m.timing.cck,m.cpu.pc,
           m.chipset.dmacon,m.chipset.bplcon0,m.chipset.intena,m.chipset.intreq);
    {   /* dump the guest's own code around the hot PC, for disassembly */
        FILE *o=fopen("guest.bin","wb");
        uint32_t a; for(a=(argc>4?(uint32_t)strtoul(argv[4],0,0):0x400u); a<(argc>4?(uint32_t)strtoul(argv[4],0,0)+0x1000u:0x4200u); a+=2){ uint16_t w=0;
            (void)am_memory_read16(&m.memory,a,&w);
            fputc((w>>8)&0xFF,o); fputc(w&0xFF,o); }
        fclose(o); puts("guest code $400-$13FF dumped");
    }
    {   unsigned i,n=0; 
        printf("\nDRIVE: trk_valid=%u cyl=%u side=%u trk_len=%u motor=%u\n",
               m.drive.trk_valid,m.drive.trk_cyl,m.drive.trk_side,m.drive.trk_len,m.drive.motor);
        for(i=0;i<m.drive.trk_len;i++) if(m.drive.trk[i]==0x4489u) n++;
        printf("$4489 words in the MODEL'S OWN track buffer: %u\n",n);
        printf("ADKCON=$%04X (WORDSYNC bit10 = %s)  DSKSYNC=$%04X\n", m.chipset.adkcon, (m.chipset.adkcon & 0x0400u)?"SET":"clear", m.chipset.dsk_sync);
        for(i=0;i<8;i++) printf("  trk[%u]=$%04X",i,m.drive.trk[i]);
        puts("");
    }
    qsort(h,NBUCK,sizeof h[0],cmp);
    puts("\nwhere the guest actually was (top PCs, second half of the run):");
    for(int i=0;i<12 && h[i].n;i++) printf("  $%08X  %llu\n",h[i].pc,(unsigned long long)h[i].n);
    return 0;
}
