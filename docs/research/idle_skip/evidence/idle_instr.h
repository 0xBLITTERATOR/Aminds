#ifndef IDLE_INSTR_H
#define IDLE_INSTR_H
extern unsigned long long g_seg_id, g_reg_id; extern int g_origin, idle_active;
void idle_note(int origin, unsigned hpos, const int *ev, int evother, int lend, int tap, unsigned long long seg, unsigned long long reg, unsigned vpos);
#endif
