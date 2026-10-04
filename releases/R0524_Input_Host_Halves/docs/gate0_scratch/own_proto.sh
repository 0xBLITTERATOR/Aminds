#!/usr/bin/env bash
# R0524 Gate 0 SCRATCH: a prototype of tests/check_component_observation.sh's
# field-ownership rule for the input port (not the check). Usage: own_proto.sh FILE.c
# Prints every (function, field) pair where the host group names a machine-owned
# field or the machine group names a host-owned one. On HEAD's am_input_port.c:
# FAIL with 7 pairs, all in am_input_port_boundary (R0523 F13); on the patched
# file (am_input_port_take.patch): PASS. The group of each function is hard-coded
# here; the check reads it from a table and fails on an unclassified function.
# prototype of the L1 field-ownership rule for the input port (scratch)
f=$1
HOST='q tail head count refused recovering down refused_make reset_pending dev_pending'
MACH='kbd ptr observer observer_ctx on_machine_reset reset_ctx record record_ctx'
cc -fpreprocessed -dD -E "$f" 2>/dev/null | grep -v '^#' | awk -v host="$HOST" -v mach="$MACH" '
BEGIN { n=split(host,h," "); for(i=1;i<=n;i++) H[h[i]]=1; n=split(mach,m," "); for(i=1;i<=n;i++) M[m[i]]=1
  # group of each function
  G["am_input_port_push_key"]="host"; G["am_input_port_push_reset"]="host"; G["am_input_port_push_pointing"]="host"; G["am_input_port_take"]="host"
  G["port_closed"]="host"; G["port_refuse"]="host"; G["port_enqueue"]="host"; G["bit_get"]="host"; G["bit_set"]="host"; G["bit_clr"]="host"
  G["port_record"]="mach"; G["port_key"]="mach"; G["port_reset"]="mach"; G["port_pointing"]="mach"; G["am_input_port_boundary"]="mach"; G["am_input_port_init"]="wire" }
/^[a-zA-Z_].*\(/ && !/;[ \t]*$/ { fn=$0; sub(/\(.*/,"",fn); k=split(fn,a,/[ *]+/); fn=a[k]; grp=(fn in G)?G[fn]:"UNCLASSIFIED" }
{ s=$0; while (match(s,/(port|p)->[a-z_]+/)) { fld=substr(s,RSTART,RLENGTH); sub(/^[a-z]+->/,"",fld);
    if (grp=="host" && (fld in M)) bad[fn": host group names machine-owned ->"fld]++
    if (grp=="mach" && (fld in H)) bad[fn": machine group names host-owned ->"fld]++
    s=substr(s,RSTART+RLENGTH) } }
END { c=0; for (k in bad) { print "  VIOLATION " k " x" bad[k]; c++ } print (c? "FAIL":"PASS") " (" c " violating (function,field) pairs)" }'
