# R0451 Gate 0: turns the verify target into a runner that runs EVERY command and records each exit code
# (verify itself stops at the first failure). Input: <dir>/verify_target.txt = the add_custom_target(verify ...)
# block of CMakeLists.txt, extracted with:  awk '/^add_custom_target\(verify/{f=1} f{print} f&&/^\)/{exit}' CMakeLists.txt
# usage: gen_runner.py <dir>; then run_verify.sh <tree> <build-dir> <log-dir>
import re, sys
W = sys.argv[1]
lines = open(W + '/verify_target.txt').read().split('\n')
cmds = []
for l in lines:
    l = l.strip()
    if not l.startswith('COMMAND '): continue
    c = l[8:]
    if '-E echo' in c: continue
    m = re.match(r'\$<TARGET_FILE:(\w+)>\s*$', c)
    if m: cmds.append((m.group(1), '$B/' + m.group(1))); continue
    c = c.replace('${CMAKE_SOURCE_DIR}', '$T').replace('${CMAKE_COMMAND} -E env ', '')
    name = re.sub(r'.*/', '', c.split()[-1])
    cmds.append((name, c))
out = ['#!/bin/bash', '# usage: run_verify.sh <tree> <build> <logdir>', 'T=$1; B=$2; L=$3; mkdir -p $L; cd $T', ': > $L/summary.txt']
for n, c in cmds:
    out.append('s=$(date +%s%N); ( ' + c + ' ) > $L/' + n + '.log 2>&1; rc=$?; e=$(date +%s%N); echo "' + n + ' rc=$rc ms=$(( (e - s) / 1000000 ))" >> $L/summary.txt')
out.append('rm -rf $T/build_verify $T/build_verify_*.log')
open(W + '/run_verify.sh', 'w').write('\n'.join(out) + '\n')
print(len(cmds))
