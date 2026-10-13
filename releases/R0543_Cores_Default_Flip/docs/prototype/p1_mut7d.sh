#!/usr/bin/env bash
# p1_mut7d.sh - row (7d) mutants (prototype, scratch only). Each mutant is applied to a copy of the flip tree; (7c) and (7d) are reported.
HERE=$(cd "$(dirname "$0")" && pwd)
mut() { n=$1; f=$2; py=$3
  d=$HERE/mut/$n; rm -rf $d; mkdir -p $d; for x in src include tools tests; do cp -r $HERE/tree-flip/$x $d/; done
  python3 - "$d/$f" <<PY
import sys
p=sys.argv[1]; s=open(p).read(); n0=s
$py
assert s!=n0, "mutant did not change the file"
open(p,'w').write(s)
PY
  r=$(bash $d/tests/check_component_observation.sh 2>&1 | grep -E "^\s+\[(PASS|FAIL)\] \(7[cd]\)" | sed -E 's/^\s+\[(PASS|FAIL)\] \((7[cd])\).*/\2=\1/' | tr '\n' ' ')
  detail=$(bash $d/tests/check_component_observation.sh 2>&1 | grep -E "\[FAIL\] \(7d\)" | cut -c1-330)
  echo "$n: $r"; [ -n "$detail" ] && echo "     $detail"; rm -rf $d; }
G=src/hal/rpi4/guest.c; K=tests/check_component_observation.sh
mut m0_unmutated $G "s=s"  2>/dev/null || true
mut m1_widen_cores_block $G 's=s.replace("#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)\n","#ifdef AM_CORES\n",1)'
mut m2_new_read_under_AM_CORES $G 's=s.replace("        if (am_machine_cores_start(m, &clk) != AM_OK) {","        { unsigned long zz = m->bus.den_serial; (void)zz; }\n        if (am_machine_cores_start(m, &clk) != AM_OK) {",1)'
mut m3_quiesce_guard_narrowed $G 'i=s.index("am_bus_cores_quiesce"); k=s.rindex("#ifdef AM_CORES\n",0,i); s=s[:k]+"#ifdef AM_CORES_SWITCH\n"+s[k+len("#ifdef AM_CORES\n"):]'
mut m4_new_bare_m_call $G 's=s.replace("        if (am_machine_cores_start(m, &clk) != AM_OK) {","        (void)am_machine_cores_peek(m);\n        if (am_machine_cores_start(m, &clk) != AM_OK) {",1)'
mut m5_window_skip_in_C src/hal/rpi4/main.c 's=s.replace("#ifndef AM_CORES_FRAME_HASH   /* R0542","#ifndef AM_CORES   /* R0542",1)'
mut m6_view_has_switch $K 's=s.replace("C => { AM_CORES => 1 }","C => { AM_CORES => 1, AM_CORES_SWITCH => 1 }",1)'
mut m7_view_has_framehash $K 's=s.replace("C => { AM_CORES => 1 }","C => { AM_CORES => 1, AM_CORES_FRAME_HASH => 1 }",1)'
mut m8_view_empty $K 's=s.replace("C => { AM_CORES => 1 }","C => { }",1)'
mut m9_declared_item_removed $K 's=s.replace("\"bus in \x27if (am_bus_cores_quiesce(&m->bus) != AM_OK)\x27\"\n            => [1,","\"bus in \x27if (am_bus_cores_quiesce_X(&m->bus) != AM_OK)\x27\"\n            => [1,",1)'
