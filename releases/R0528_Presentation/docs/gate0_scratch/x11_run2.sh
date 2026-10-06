#!/usr/bin/env bash
# R0528 revision 2: the board's realisation of the alternative (AF) and the clock carried in the log (C2), three titles at full length.
cd "$1" || exit 2
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
job() { local tool="$1" n="$2" a="$3" k="$4" t0=$SECONDS
  ./$tool "$ROM" "$F/$a" "$k" "out/$n.$tool.flips" > "out/$n.$tool.out" 2>&1
  echo "$tool $n fields=$k rc=$? $((SECONDS-t0))s: $(tr '\n' ' ' < out/$n.$tool.out)"; }
export -f job; export ROM F
for tool in pict_AF pict_HC pict_D8C; do
 printf '%s\n' "$tool|state_of_the_art|State of the Art (Spaceballs).adf|12800" "$tool|capricorn_one|Capricorn One (Cydonia).adf|12000" "$tool|workbench_13|Wb13_1.adf|6000"
done | xargs -P4 -d '\n' -I{} bash -c 'IFS="|" read -r tool n adf k <<< "{}"; job "$tool" "$n" "$adf" "$k"'
