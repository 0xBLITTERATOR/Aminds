#!/usr/bin/env bash
# variant.sh <name> <edit-script-names...> : base 09482676 + the named R0565 edit scripts (src/machine, include/aminds), F Spooky image, then SC1/SC2 vs x1
set -u
V="$1"; shift
H=/home/francesco/aminds-build/r0565-t10-invest; E=/home/francesco/aminds-build/r0565-gate3-wt/releases/R0565_Games_Corrections/tests/host/edit_script
rm -rf "$H/src-$V"; cp -a "$H/src-base" "$H/src-$V"
for s in "$@"; do
  if [ "$s" = g_reindent ]; then
    python3 - "$H/src-$V" <<'PY'
import sys
p = sys.argv[1] + "/src/machine/am_timing.c"
s = open(p).read()
a = s.index("            timing->frame += 1u;\n        /*\n         * THE FIELD FLOP")
b = s.index("            if (timing->lace) {", a)
seg = s[a:b]; head = "            timing->frame += 1u;\n"; body = seg[len(head):]
body = "\n".join(("    " + l if l.strip() else l) for l in body.split("\n")[:-1]) + "\n"
open(p, "w").write(s[:a] + head + body + s[b:])
PY
  else python3 "$E/$s.py" "$H/src-$V" >/dev/null || { echo "edit $s failed"; exit 1; }; fi
done
"$H/bimg.sh" "$H/src-$V" "$H/img-$V" r0565-f || exit 1
export PATH=$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH
aarch64-none-elf-objdump -d "$H/img-$V/aminds_rpi4_boot.elf" > "$H/$V.dis"
python3 /home/francesco/aminds-build/r0563-a3-invest/sdiff.py "$H/x1.dis" "$H/$V.dis" enter_one_cck.part.0 enter_one_cck.lto_priv.0 enter_one_cck.constprop.0 am_bus_settle.constprop.0 am_bus_instruction_boundary.constprop.0 am_memory_read16 am_memory_write16 am_bus_present am_bus_deliver_rows cores_spin.lto_priv.0 bus_den_hand_over.lto_priv.0 guest_run_kickstart.constprop.0 am_bus_cpu_cycle | sed "s/^/  [$V] /"
