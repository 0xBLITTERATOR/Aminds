/* R0531 Gate 0 scratch harness: boot a machine with an ADF, watch DF0's write
 * runs, and at each run end decode the ring independently: for every sync pair
 * report the sector's validity (format, track, checksums), whether the model's
 * span_inside_run accepts it (replicated here from am_drive.c), and whether its
 * words were all written by this run. Compile against either library. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
static am_machine_t m; static am_disk_medium_t med; static uint8_t before[AM_DISK_MEDIUM_BYTES];
static uint8_t rom[262144];
static uint16_t ring[AM_DRIVE_TRACK_WORDS_NTSC]; static uint32_t LEN;
static uint16_t wa(uint32_t p){ return ring[p%LEN]; }
static uint32_t half(uint32_t p){ return ((((uint32_t)wa(p))<<16)|wa(p+1))&0x55555555u; }
static uint32_t lng(uint32_t o,uint32_t e){ return (half(o)<<1)|half(e); }
static int runs=0, losses=0, refused_valid=0;
static int span_inside(uint32_t first,uint32_t wlen,uint32_t last,uint32_t start,uint32_t count){
    uint32_t off=(start+LEN-first)%LEN; if(off+count>wlen) return 0;
    uint32_t seam=(last+LEN-start)%LEN; if(seam+1<count) return 0; return 1; }
static void diff_medium(void){
    int n=0; for(uint32_t b=0;b<1760;b++) if(memcmp(before+b*512,med.bytes+b*512,512)){ printf(" %u",b); n++; }
    memcpy(before,med.bytes,sizeof before); printf("  (%d blocks changed)\n",n); }
static void analyse(uint32_t frame,uint8_t tcyl,uint8_t tside,uint32_t first,uint32_t N,uint32_t last){
    uint32_t wlen = N<LEN?N:LEN;
    runs++;
    printf("RUN %d f=%u trk=%u(c%u h%u) first=%u N=%u last=%u sat=%d crosses0=%d\n",runs,frame,2*tcyl+tside,tcyl,tside,first,N,last,N>=LEN,(first+N)>LEN);
    for(uint32_t i=0;i<LEN;i++){
        if(wa(i)!=0x4489||wa(i+1)!=0x4489||wa(i+LEN-1)==0x4489) continue;
        uint32_t info=lng(i+2,i+4); unsigned fmt=info>>24, trk=(info>>16)&255, sec=(info>>8)&255, togap=info&255;
        uint32_t hck=0; for(int j=0;j<10;j++) hck^=half(i+2+2*j);
        uint32_t dck=0; for(int j=0;j<256;j++) dck^=half(i+30+2*j);
        int hok = lng(i+22,i+24)==hck, dok = lng(i+26,i+28)==dck;
        int valid = fmt==0xFF && trk==(unsigned)(2*tcyl+tside) && sec<11 && hok && dok;
        int acc = span_inside(first,wlen,last,i,542);
        uint32_t off=(i+LEN-first)%LEN; int phys = (N>=LEN) || (off+542<=N);
        /* content check: does the medium already hold this sector's data? */
        int same=1; if(valid){ uint32_t o=((2u*tcyl+tside)*11u+sec)*512u; for(int j=0;j<128;j++){ uint32_t v=lng(i+30+2*j,i+286+2*j);
            if(med.bytes[o+4*j]!=(v>>24)||med.bytes[o+4*j+1]!=((v>>16)&255)||med.bytes[o+4*j+2]!=((v>>8)&255)||med.bytes[o+4*j+3]!=(v&255)){same=0;break;}}}
        const char *tag="";
        if(valid&&phys&&!acc){ tag = same?"  REFUSED-VALID(same content)":"  <<< LOSS: valid, written by this run, refused by the model, medium differs"; refused_valid++; if(!same) losses++; }
        if(valid||acc) printf("   sync@%5u off=%5u sec=%2u togap=%2u fmt=%02X trk=%3u hck=%d dck=%d acc=%d phys=%d same=%d%s\n",i,off,sec,togap,fmt,trk,hok,dok,acc,phys,same,tag);
    }
    printf("  medium changed:"); diff_medium();
}
int main(int argc,char**argv){
    if(argc<5){fprintf(stderr,"lostsector rom adf fields dump [word0]\n");return 2;}
    FILE*f=fopen(argv[1],"rb"); if(!f||fread(rom,1,sizeof rom,f)!=sizeof rom)return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f||fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes)return 2; fclose(f);
    uint32_t NF=atoi(argv[3]); uint32_t word0 = argc>5?atoi(argv[5]):0;
    if(am_machine_init(&m)||am_memory_load_rom(&m.memory,rom,sizeof rom)||am_machine_reset(&m)){puts("setup failed");return 3;}
    m.drive.word=(uint16_t)word0;   /* scratch-only: shift the rotational phase */
    if(am_machine_disk_insert(&m,&med)){puts("insert failed");return 3;}
    memcpy(before,med.bytes,sizeof before);
    LEN=m.drive.trk_len;
    int rec_prev=0; uint32_t first=0,last=0,N=0; uint8_t tcyl=0,tside=0; uint32_t lastcyl=999;
    while(m.timing.frame<NF){
        if(am_machine_step(&m)!=AM_OK){printf("step fail pc=%08X\n",m.cpu.pc);return 4;}
        int rec=m.drive.recording;
        if(rec){
            if(!rec_prev || m.drive.wspan_first!=first){
                if(rec_prev){ memcpy(ring,m.drive.trk,sizeof ring); analyse(m.timing.frame,tcyl,tside,first,N,last); printf("  (note: next run began in the same step)\n"); }
                first=m.drive.wspan_first; last=m.drive.wspan_last; N=((last+LEN-first)%LEN)+1; tcyl=m.drive.trk_cyl; tside=m.drive.trk_side;
            } else { N += (m.drive.wspan_last+LEN-last)%LEN; last=m.drive.wspan_last; }
        } else if(rec_prev){ memcpy(ring,m.drive.trk,sizeof ring); analyse(m.timing.frame,tcyl,tside,first,N,last); }
        rec_prev=rec;
        if(getenv("DRV") && m.drive.cyl!=lastcyl){ printf("field %u cyl %u\n",m.timing.frame,m.drive.cyl); lastcyl=m.drive.cyl; }
    }
    printf("END f=%u runs=%d refused_valid=%d LOSSES=%d gen=%u bad_sectors=%u dirty=%u recording=%u motor=%u\n",m.timing.frame,runs,refused_valid,losses,med.generation,m.drive.bad_sectors,m.drive.trk_dirty,m.drive.recording,m.drive.motor);
    f=fopen(argv[4],"wb"); fwrite(med.bytes,1,sizeof med.bytes,f); fclose(f);
    return 0; }
