#!/usr/bin/env python3
# R0565 Gate 3 - THE GOLDENS' SCRATCH INSTRUMENT, applied to a scratch copy of the repository (never to the repository): (1) at the top of
# the Reference's path_word_write, a hook for every CPU word write to $DFF02A ($DFF02A/$DFF02B), logging field, beam, CCK, value, the writer's
# pc (handlers never advance pc before the access) and the ROM opcode there; (2) at every field close of refexport, a P line with the pc,
# LOF, LACE and the clock's frame counter; (3) R0565_DUMP=<field>: chip and slow RAM written at that field's close; (4) R0565_ALLOC=1: the
# entries of exec's Allocate ($FC16D8) and Deallocate ($FC1740) in Kickstart 1.3, with D0, A0, A1, the return address and, for 18-byte
# requests, 24 longwords of the stack. Output to the file named by R0565_LOG. Usage: instrument.py <scratch-tree-root>
import sys
R = sys.argv[1]
def rep(p, old, new):
    s = open(p).read()
    if s.count(old) != 1:
        raise SystemExit("instrument: anchor %d times in %s" % (s.count(old), p))
    open(p, "w").write(s.replace(old, new))
rep(R + "/reference/src/machine/am_memory.c",
    "static void path_word_write(am_memory_t *memory, uint32_t address, uint16_t value,\n                            int timed)\n{\n    uint8_t reg = 0u;\n    uint8_t cls = 0u;\n",
    "static void path_word_write(am_memory_t *memory, uint32_t address, uint16_t value,\n                            int timed)\n{\n    uint8_t reg = 0u;\n    uint8_t cls = 0u;\n"
    "    { extern void r0565_vposw_hook(uint32_t a, uint16_t v, int timed); if ((address & 0x00FFFFFEu) == 0x00DFF02Au) r0565_vposw_hook(address, value, timed); } /* R0565 GATE 3 SCRATCH INSTRUMENT */\n")
p = R + "/tools/refexport/refexport.c"
rep(p, "static rx_state_t g_state;", """static rx_state_t g_state;
/* R0565 GATE 3 SCRATCH INSTRUMENT (never committed as code) */
static FILE *g_r0565_f;
static void r0565_open(void){ if(!g_r0565_f){ const char *e=getenv("R0565_LOG"); g_r0565_f = e ? fopen(e,"w") : stderr; } }
void r0565_vposw_hook(uint32_t a, uint16_t v, int timed){ const am_machine_t *m=&g_state.m; uint32_t pc=m->cpu.pc; unsigned op=0; if(pc>=0xfc0000u) op=(unsigned)((m->memory.rom[(pc-0xfc0000u)&0x3ffffu]<<8)|m->memory.rom[(pc-0xfc0000u+1u)&0x3ffffu]);
  r0565_open(); fprintf(g_r0565_f,"VPOSW field %u vpos %u hpos %u cck %llu addr %06x value %04x timed %d pc %06x op %04x lof_before %u lace %u\\n",(unsigned)g_state.field,(unsigned)m->timing.vpos,(unsigned)m->timing.hpos,(unsigned long long)m->timing.cck,(unsigned)a,(unsigned)v,timed,(unsigned)pc,op,(unsigned)m->timing.lof,(unsigned)m->timing.lace); }
static void r0565_field_pc(void){ r0565_open(); fprintf(g_r0565_f,"P %u pc %06x vpos %u lines %u lof %u lace %u tframe %u\\n",(unsigned)g_state.field,(unsigned)g_state.m.cpu.pc,(unsigned)g_state.m.timing.vpos,(unsigned)g_state.frame_lines,(unsigned)g_state.m.timing.lof,(unsigned)g_state.m.timing.lace,(unsigned)g_state.m.timing.frame); }""")
rep(p, "            if (opt->frames_dir && opt->frames_every && (s->field % opt->frames_every) == 0u) write_ppm(s, opt->frames_dir, s->field);\n",
    "            if (opt->frames_dir && opt->frames_every && (s->field % opt->frames_every) == 0u) write_ppm(s, opt->frames_dir, s->field);\n"
    "            r0565_field_pc();\n"
    "            { const char *e = getenv(\"R0565_DUMP\"); if (e && (unsigned)atoi(e) == (unsigned)s->field) { char pth[512]; FILE *df; snprintf(pth, sizeof pth, \"%s.chip\", getenv(\"R0565_LOG\")); df = fopen(pth, \"wb\"); if (df) { fwrite(s->m.memory.chip, 1, sizeof s->m.memory.chip, df); fclose(df); } snprintf(pth, sizeof pth, \"%s.slow\", getenv(\"R0565_LOG\")); df = fopen(pth, \"wb\"); if (df) { fwrite(s->m.memory.slow, 1, sizeof s->m.memory.slow, df); fclose(df); } } }\n")
rep(p, '        if (am_machine_step(&s->m) != AM_OK) { fprintf(out, "ERROR machine step failed at field %u\\n", (unsigned)s->field); break; }\n',
    '        if (am_machine_step(&s->m) != AM_OK) { fprintf(out, "ERROR machine step failed at field %u\\n", (unsigned)s->field); break; }\n'
    '''        if (getenv("R0565_ALLOC") && (s->m.cpu.pc == 0xFC16D8u || s->m.cpu.pc == 0xFC1740u)) {
            uint32_t sp = (s->m.cpu.sr & 0x2000u) ? s->m.cpu.ssp : s->m.cpu.usp; uint32_t ret = 0; uint16_t w0 = 0, w1 = 0;
            r0565_open();
            (void)am_memory_storage_read16(&s->m.memory, sp, &w0); (void)am_memory_storage_read16(&s->m.memory, sp + 2u, &w1); ret = ((uint32_t)w0 << 16) | w1;
            if (s->m.cpu.d[0] == 18u) { unsigned k; fprintf(g_r0565_f, "S %u v %u stack", (unsigned)s->field, (unsigned)s->m.timing.vpos); for (k = 0; k < 24u; k++) { uint16_t hi = 0, lo = 0; (void)am_memory_storage_read16(&s->m.memory, sp + 4u * k, &hi); (void)am_memory_storage_read16(&s->m.memory, sp + 4u * k + 2u, &lo); fprintf(g_r0565_f, " %08x", ((unsigned)hi << 16) | lo); } fprintf(g_r0565_f, "\\n"); }
            fprintf(g_r0565_f, "A %u v %u %s size %u hdr %06x blk %06x ret %06x\\n", (unsigned)s->field, (unsigned)s->m.timing.vpos, s->m.cpu.pc == 0xFC16D8u ? "Allocate" : "Deallocate", (unsigned)s->m.cpu.d[0], (unsigned)s->m.cpu.a[0], (unsigned)s->m.cpu.a[1], (unsigned)ret);
        }
''')
print("instrumented", R)
