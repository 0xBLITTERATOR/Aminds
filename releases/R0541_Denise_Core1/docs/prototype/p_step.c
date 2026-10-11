/* C5 scratch: lines closed per am_machine_step for run B and a 4-channel recipe */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "synth_rom.h"
static am_machine_t M; static am_present_log_t LOG; static unsigned char ROM[262144];
static void on_line(void *c, const am_display_line_t *l){(void)c;(void)l;}
static void on_frame(void *c){(void)c;}
static void on_sample(void *c,int16_t l,int16_t r){(void)c;(void)l;(void)r;}
static am_display_sink_t DS; static am_audio_sink_t AS;
static void set(asm_t*a,uint16_t reg,uint16_t v){w16(a,0x3D7C);w16(a,v);w16(a,reg);}
static void setl(asm_t*a,uint16_t reg,uint32_t v){w16(a,0x2D7C);w32(a,v);w16(a,reg);}
static void rom_blit4(asm_t *a, uint16_t con0, uint16_t bltsize, uint16_t dmacon_extra)
{
    set(a,0x0096,(uint16_t)(0x8640|dmacon_extra));
    set(a,0x0040,con0); set(a,0x0042,0); set(a,0x0044,0xFFFF); set(a,0x0046,0xFFFF);
    set(a,0x0060,0); set(a,0x0062,0); set(a,0x0064,0); set(a,0x0066,0);
    setl(a,0x0048,0x00050000u); setl(a,0x004C,0x00030000u); setl(a,0x0050,0x00010000u); setl(a,0x0054,0x00020000u);
    set(a,0x0058,bltsize);
    w16(a,0x33C0); w32(a,0x00030000u);
}
int main(int argc,char**argv)
{
    const char *v = argc>1?argv[1]:"run_b"; asm_t a; unsigned fields = argc>2?(unsigned)atoi(argv[2]):12;
    if(!strcmp(v,"run_b")) rom_run_b(ROM);
    else { rom_init(&a,ROM); rom_delay(&a,14000u);
        if(!strcmp(v,"abcd")) rom_blit4(&a,0x0FCA,0x0000,0);
        else if(!strcmp(v,"abcd_bpl")) { /* plus bitplane DMA: BPLCON0 1 plane lores, DIWSTRT/STOP, DDFSTRT/STOP, BPLxPT */
            set(&a,0x0100,0x1200); set(&a,0x008E,0x2C81); set(&a,0x0090,0x2CC1); set(&a,0x0092,0x0038); set(&a,0x0094,0x00D0);
            setl(&a,0x00E0,0x00060000u); rom_blit4(&a,0x0FCA,0x0000,0x0100); }
        rom_park(&a); }
    memset(&M,0,sizeof M);
    if(am_machine_init(&M)||am_memory_load_rom(&M.memory,ROM,sizeof ROM)||am_machine_reset(&M)){puts("setup");return 2;}
    DS.on_line=on_line;DS.on_frame=on_frame;AS.on_sample=on_sample;
    am_machine_attach_display_sink(&M,&DS);am_machine_attach_audio_sink(&M,&AS);
    if(am_machine_present_start(&M,&LOG)){puts("ps");return 2;}
    uint64_t steps=0,mx=0,mxstep=0;
    while(M.bus.fields_closed<fields&&steps<30000000ull){
        uint64_t s0=M.bus.den_serial;
        if(am_machine_step(&M)){printf("step failed %llu\n",(unsigned long long)steps);return 2;}
        uint64_t d=M.bus.den_serial-s0; if(d>mx){mx=d;mxstep=steps;} steps++; }
    printf("%s fields=%u steps=%llu max_lines_in_one_step=%llu at_step=%llu\n",v,fields,(unsigned long long)steps,(unsigned long long)mx,(unsigned long long)mxstep);
    return 0;
}
