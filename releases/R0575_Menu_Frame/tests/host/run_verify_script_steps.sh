#!/usr/bin/env bash
# run_verify_script_steps.sh - R0575 Gate 3, as R0573's Gate 3b did: BEFORE the full verify, the script steps of the verify chain that need no build tree, run one by one from the SOURCE dir (the repository
# root). Reads the `verify` target of CMakeLists.txt, takes every `COMMAND bash|python3 <script> ...` that names no $<TARGET_FILE:..> and no CMAKE_BINARY_DIR, resolves ${CMAKE_SOURCE_DIR} and the R05xx_TESTS variables,
# runs each (output to <out-dir>/NNN.log) and prints one line: its number, its exit status, the command. Usage: bash run_verify_script_steps.sh <repo-root> <out-dir>       exit 0 iff every step exits 0
set -u
R="$(cd "${1:?usage: run_verify_script_steps.sh <repo-root> <out-dir>}" && pwd)"; mkdir -p "${2:?usage}"; O="$(cd "$2" && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
python3 -I - "${R}" "${O}" <<'PY'
import re, subprocess, sys, os
R, O = sys.argv[1], sys.argv[2]
cm = open(os.path.join(R, 'CMakeLists.txt')).read()
vars_ = {'CMAKE_SOURCE_DIR': R}
for m in re.finditer(r'^\s*set\((\w+)\s+([^\n)]*)\)', cm, re.M):
    vars_[m.group(1)] = m.group(2).strip()
def expand(s):
    for _ in range(6):
        s = re.sub(r'\$\{(\w+)\}', lambda m: vars_.get(m.group(1), m.group(0)), s)
    return s
a = cm.index('add_custom_target(verify')
b = cm.index('\n)', a)
steps = []
for line in cm[a:b].split('\n'):
    m = re.match(r'\s*COMMAND\s+(bash|python3|sh)\s+(.*)$', line)
    if not m or '$<' in line or 'CMAKE_BINARY_DIR' in line:
        continue
    steps.append(m.group(1) + ' ' + expand(m.group(2)))
bad = 0
for i, cmd in enumerate(steps, 1):
    p = subprocess.run(cmd, shell=True, cwd=R, stdout=open(os.path.join(O, '%03d.log' % i), 'wb'), stderr=subprocess.STDOUT)
    print('%03d EXIT %d  %s' % (i, p.returncode, cmd[:150]), flush=True)
    if p.returncode != 0:
        bad += 1
print('steps: %d run, %d nonzero' % (len(steps), bad))
sys.exit(1 if bad else 0)
PY
