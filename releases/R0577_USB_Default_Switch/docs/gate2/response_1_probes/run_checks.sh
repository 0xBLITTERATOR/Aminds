#!/usr/bin/env bash
# R0577 Gate 2 response: run the named repository checks on the patched git tree (label $1) - scratch only
set -u
P=/home/francesco/aminds-build/r0577-probe/g2resp
L="$1"; G="$P/gtree"
export TMPDIR=/home/francesco/aminds-build/tmp
cd "$G"
run() { local n="$1"; shift; ( "$@" ) > "$P/out/$n.$L.out" 2>&1; echo "$n rc=$?" >> "$P/out/summary.$L.txt"; }
mkdir -p "$P/out"; : > "$P/out/summary.$L.txt"
run check_smp_barrier bash tests/check_smp_barrier.sh
run check_smp_flip bash tests/check_smp_flip.sh
run check_smp_release bash tests/check_smp_release.sh
run check_usbh_structure bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh
run check_usbp_structure bash releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh
run check_cores_default bash tests/check_cores_default.sh
run check_usbh_refusals bash releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh "$G"
run check_ext_drives_default env XD_ROOT="$G" bash releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh
run check_usbp_refusals bash releases/R0567_USB_Board_Probe/tests/host/check_usbp_refusals.sh
run mutate_default_flip bash releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh "$G"
