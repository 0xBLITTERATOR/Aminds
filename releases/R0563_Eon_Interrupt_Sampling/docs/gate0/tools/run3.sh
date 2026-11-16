#!/bin/bash
# run3.sh BIN TAG : the three acceptance titles through a Reference exporter, F lines compared with golden/ (after the wolf agent's run.sh)
B=$1; T=$2; G=/home/francesco/aminds-build/r0563-gate0-wt/golden; ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
run() { name=$1; adf=$2; n=$3; nice -n 19 $B --rom $ROM --adf "$adf" --fields $n --stages $G/$name/stages.txt --out $T.$name.txt > /dev/null 2> $T.$name.err;
  if [ "$(grep '^F ' $T.$name.txt | md5sum)" = "$(grep '^F ' $G/$name/manifest.txt | md5sum)" ]; then echo "$T $name: F lines EQUAL ($(grep -c '^F ' $T.$name.txt))"; else echo "$T $name: F lines DIFFER: $(diff <(grep '^F ' $T.$name.txt) <(grep '^F ' $G/$name/manifest.txt) | grep -c '^<') of $(grep -c '^F ' $T.$name.txt)"; fi; }
run workbench_13 /home/francesco/Amiga_Floppy/Wb13_1.adf 6000 &
run capricorn_one "/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf" 12000 &
run state_of_the_art "/home/francesco/Amiga_Floppy/State of the Art (Spaceballs).adf" 12800 &
wait
