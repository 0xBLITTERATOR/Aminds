import sys
W=sys.argv[1]
src=open(W+'/base/tests/machine/test_machine_boundary_poll.c').read()
lines=src.split('\n')
ins={471:'before',689:'before_entry',740:'before',765:'before',786:'before',796:'before'}
out=[]
for i,l in enumerate(lines,1):
    if i in ins:
        v=ins[i]
        out.append('    printf("  PROBE line %d: start cck=%%llu (mod5=%%llu) delta=%%llu CCK\\n", (unsigned long long)%s, (unsigned long long)(%s %% 5u), (unsigned long long)(m.timing.cck - %s));' % (i, v, v, v))
    if i==495:
        out.append('    printf("  PROBE line 495: granted word cycles=%u\\n", (unsigned)probe.bus.cpu_word_cycles);')
    if i==500:
        out.append('    printf("  PROBE line 500: probe start cck=%llu (mod5=%llu) real bus time=%llu CCK\\n", (unsigned long long)probe_before, (unsigned long long)(probe_before % 5u), (unsigned long long)(probe.timing.cck - probe_before));')
    if i==551:
        out.append('    printf("  PROBE line 551: granted=%u\\n", (unsigned)granted);')
    out.append(l)
open(W+'/probe/tbp_probe.c','w').write('\n'.join(out))
