R0578 Gate 3 - THE TESTS FIRST, RUN ON THE BASE (2026-12-03). The base tree: a clone of def277c3 (branch r0578-gate0 before Gate 3: main 16762947 merged into R0578's Gate 0-2 documents;
its src/, include/, tools/ and firmware/ are 5af848a1's, the spec's base B) with the Gate 3 tests (releases/R0578_USB_Two_Players/tests/), the amended checks, the declared patch,
the frozen-view layer (tests/r0542_frozen_view.py) and the root CMakeLists registration OVERLAID; src/ and include/ are the base's ("src/ and include/ differ in: 0"). Script: run_base.sh below.
HONEST ORDER: the implementation was drafted in the working tree alongside the tests (uncommitted); the tests are committed first, with these runs on the base's src/, and the code after.
The form is R0577's (releases/R0577_USB_Default_Switch/docs/gate3/base_fail/README_base_fail.txt).

build r0578_test_tp_model: rc=2, 100 compiler errors ('am_pointing_model_t' has no member named 'sw2'): T-MODEL, T-WIREBITS, T-PORT, T-MENU, T-REC, T-HASH (b) cannot run
build r0578_test_tp_assign: rc=2, 86 errors (the pad slot has no member 'ord'): T-ASSIGN cannot run
build r0578_test_tp_e2e:    rc=2, 96 errors (the same): T-E2E cannot run
build r0578_test_tp_hash_default, r0578_test_tp_hash_tp: rc=0 (the stream driver names nothing new)
t_hash (compare_tp_hash.py on those two): rc=1 - T-HASH (a) FAIL: the TP bridge's gap clear is BTN 0, SW 0 without SW 0x40 (TP-6.1); its equality row PASSES on the base BY DESIGN
                                          (the base's model has no new member: the equality is the property the candidate must keep)
t_opt (check_tp_options.sh):     rc=1 [PASS] 15 [FAIL] 9  (P-TEXT, the default, the typed spellings, the refusal R0578-1: no option AMINDS_USB_PAD2 on the base)
t_fw (check_tp_firmware.sh S, --no-build): rc=0 [PASS] 2 - PASSES ON THE BASE BY DESIGN: FW-1 (firmware/ not edited) and FWBITS (no Pico emitter sets bit 6 or bit 3) are identity guards
                                          of frozen bytes, not tests of the change; T-FW's object identity (FW-2, the build) is run on the candidate
s5_injections_stub (inject_s5.py with read_s5's R0578 rows removed, R0576's reader alone): 38 rows, 23 classified as declared, 15 WRONG - every R0578 row (P2-SPURIOUS x4, RANK-LOST x2,
                                          NOTE-M, FLUSH-UNPAIRED, DROP x2, GAP, PX2-ABSENT, DEAD by FATAL, ORDER, REAL-FMT) is missed without them
t_id_base (build_identity_r0578.sh def277c3 def277c3 --only "F HU2"): rc=1 [PASS] 3 [FAIL] 4 (no pad2 witness, the default does not change, HU2 does not change as TP-3.5 says)
component_observation:  rc=1 [PASS] 22 [FAIL] 1  (row 21, R4a: the menu's members without sw2_wire)
cores_default:          rc=1 [PASS] 5 [FAIL] 2   (CD1: R0578's declared patch does not reverse-apply; CD7: the exemption of AMINDS_USB_PAD2 names no input of the base's file)
smp_barrier:            rc=1 [PASS] 17 [FAIL] 2  (B11, B12: the pins moved to the candidate's texts)
usbh_structure (a):     rc=1 [PASS] 5 [FAIL] 1   (R0578's declared patch does not reverse-apply)
usbp_structure (a):     rc=1 [PASS] 6 [FAIL] 1   (the same)
r0577_default:          rc=1 [PASS] 44 [FAIL] 1  (S-CW: the exemption AMINDS_USB_PAD2 is stale on the base)
default_flip_mutants (R0543's runner): rc=2 (its unmutated copy fails CD1 and CD7 on the base, as above)
input_boundary:         rc=0 [PASS] 8 - PASSES ON THE BASE BY DESIGN: its (4b) amendment reads port_take's macro-OFF view, which is the base's text
usbhid_move:            rc=0 [PASS] 8 - PASSES ON THE BASE BY DESIGN: M5 reads only the root CMakeLists, overlaid (R0577's README records the same)

READING: every R0578 test that tests the change FAILS on the base or does not compile against it; every amended check whose pin or reading the change moves FAILS on the base; the rows
that PASS on the base are identity guards of frozen bytes or the property the candidate must keep (T-HASH's equality, FW-1/FWBITS, input_boundary (4b), usbhid_move M5), each named above.
The mutants (M1-M50) are run on the candidate (docs/gate3/mutants_run*.txt): a mutant is a fault of the CANDIDATE's code, which the base does not have.

---- run_base.sh (and, after it, the one command for t_hash: python3 -I -B t/releases/R0578_USB_Two_Players/tests/host/compare_tp_hash.py hb/r0578_test_tp_hash_default hb/r0578_test_tp_hash_tp)
#!/usr/bin/env bash
# R0578 Gate 3: the tests and the amended checks run on the BASE (def277c3 = 5af848a1's src/ and include/, main 16762947 merged, plus R0578's Gate 0-2 documents) with the Gate 3 tests,
# the amended checks, the declared patch and the root CMakeLists registration OVERLAID (src/ and include/ are the base's)
set -u
export TMPDIR=/home/francesco/aminds-build/tmp PATH="$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:$PATH"
B=/home/francesco/aminds-build/r0578-basefail; T=$B/t; O=$B/out; WT=/home/francesco/aminds-build/r0578-gate0-wt; mkdir -p $O
git clone --quiet --shared --no-checkout $WT $T && git -C $T checkout --quiet --detach def277c3 || exit 2
for p in CMakeLists.txt tests/check_component_observation.sh tests/check_cores_default.sh tests/check_input_boundary.sh tests/check_smp_barrier.sh tests/r0542_frozen_view.py \
         releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh \
         releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh \
         releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh releases/R0577_USB_Default_Switch/tests/host/check_default_switch.sh; do cp $WT/$p $T/$p || exit 2; done
cp -r $WT/releases/R0578_USB_Two_Players/tests $T/releases/R0578_USB_Two_Players/ || exit 2
echo "overlay: $(git -C $T status --short | wc -l) paths differ from def277c3; src/ and include/ differ in: $(git -C $T status --short -- src include | wc -l)"
cd $T
R=releases/R0578_USB_Two_Players/tests/host
x() { local n="$1"; shift; nice -n 19 "$@" > $O/$n.txt 2>&1; echo "rc=$?" >> $O/$n.txt; echo "$n: $(tail -1 $O/$n.txt) [PASS] $(grep -ac '\[PASS\]' $O/$n.txt) [FAIL] $(grep -ac '\[FAIL\]' $O/$n.txt)"; }
# the host tests: the root CMakeLists (overlaid) configures; R0578's five host targets do not compile against the base's src/ and include/
nice -n 19 cmake -S $T -B $B/hb -DCMAKE_BUILD_TYPE=Release > $O/host_configure.txt 2>&1; echo "host_configure: rc=$?"
for t in r0578_test_tp_model r0578_test_tp_hash_default r0578_test_tp_hash_tp r0578_test_tp_assign r0578_test_tp_e2e; do
  nice -n 19 cmake --build $B/hb -j3 --target $t > $O/build_$t.txt 2>&1; rc=$?
  echo "build_$t: rc=$rc errors $(grep -ac 'error:' $O/build_$t.txt); first: $(grep -a -m1 'error:' $O/build_$t.txt | sed 's/^.*error: //' | cut -c1-120)"
done
x t_opt env TO_ROOT=$T bash $R/check_tp_options.sh
x t_fw bash $R/check_tp_firmware.sh $T --no-build
# the reader: inject_s5's rows with read_s5's R0578 rows removed (R0576's reader alone, as the base reads S5)
nice -n 19 python3 -I -B - > $O/s5_injections_stub.txt 2>&1 <<'PY'
import sys; sys.path.insert(0, "releases/R0578_USB_Two_Players/tests/target")
import read_s5 as R5
real = R5.r0578_rows
def stub(L, S, cut):
    f, h, i, facts = real(L, S, cut)
    return [], [], i, facts
R5.r0578_rows = stub
import inject_s5
sys.exit(inject_s5.main(["--table"]))
PY
echo "rc=$?" >> $O/s5_injections_stub.txt; echo "s5_injections_stub: $(tail -2 $O/s5_injections_stub.txt | head -1)"
x component_observation bash tests/check_component_observation.sh
x cores_default bash tests/check_cores_default.sh
x input_boundary bash tests/check_input_boundary.sh
x smp_barrier env BAR_ROOT=$T bash tests/check_smp_barrier.sh
x usbh_structure bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --root $T
x usbp_structure bash releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh --root $T
x usbhid_move bash releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh
x r0577_default bash releases/R0577_USB_Default_Switch/tests/host/check_default_switch.sh
x default_flip_mutants bash releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh
x t_id_base bash $R/build_identity_r0578.sh def277c3 def277c3 $B/tid --only "F HU2"
echo BASEFAIL DONE
