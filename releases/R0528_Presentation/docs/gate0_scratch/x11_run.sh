#!/usr/bin/env bash
# R0528 revision 2 (B1): the wrap-spanning census on HEAD (X10) and the three wirings' picture chains (X11), three titles at full length.
# usage: x11_run.sh <workdir>   (the workdir holds pict_H, pict_D8, pict_A, wrapspan_H and out/)
cd "$1" || exit 2
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
job() { # <tool> <title> <adf> <fields>
  local tool="$1" n="$2" a="$3" k="$4" t0=$SECONDS
  case "$tool" in
    wrapspan_H) ./wrapspan_H "$ROM" "$F/$a" "$k" > "out/$n.wrapspan.out" 2>&1 ;;
    *)          ./$tool "$ROM" "$F/$a" "$k" "out/$n.$tool.flips" > "out/$n.$tool.out" 2>&1 ;;
  esac
  echo "$tool $n fields=$k rc=$? $((SECONDS-t0))s: $(cat out/$n.$( [ "$tool" = wrapspan_H ] && echo wrapspan || echo $tool ).out)"
}
export -f job; export ROM F
printf '%s\n' \
 "wrapspan_H state_of_the_art|State of the Art (Spaceballs).adf|12800" "wrapspan_H capricorn_one|Capricorn One (Cydonia).adf|12000" "wrapspan_H workbench_13|Wb13_1.adf|6000" \
 "pict_H state_of_the_art|State of the Art (Spaceballs).adf|12800" "pict_H capricorn_one|Capricorn One (Cydonia).adf|12000" "pict_H workbench_13|Wb13_1.adf|6000" \
 "pict_D8 state_of_the_art|State of the Art (Spaceballs).adf|12800" "pict_D8 capricorn_one|Capricorn One (Cydonia).adf|12000" "pict_D8 workbench_13|Wb13_1.adf|6000" \
 "pict_A state_of_the_art|State of the Art (Spaceballs).adf|12800" "pict_A capricorn_one|Capricorn One (Cydonia).adf|12000" "pict_A workbench_13|Wb13_1.adf|6000" |
while IFS='|' read -r head adf k; do read -r tool n <<< "$head"; echo "$tool|$n|$adf|$k"; done |
xargs -P4 -d '\n' -I{} bash -c 'IFS="|" read -r tool n adf k <<< "{}"; job "$tool" "$n" "$adf" "$k"'
