#!/bin/bash
# R0451 Gate 0 sweeps. Node LISTS by bare match (grep -q), never by a context printer (A-iv-quinquies).
# UM/PRM: one flattened text file per physical page (um_pages/, prm_pages/, extracted by pdftext.py);
# AHRM: the 746-node HTML cache. LC_ALL=C /bin/grep -a throughout (A-iv-bis).
UM=$1; PRM=$2; AHRM=$3
run() { # corpus-dir glob label flags pattern
  local label=$1 flags=$2 pat=$3; shift 3
  local hits=""
  for f in "$@"; do LC_ALL=C /bin/grep -a -q $flags -E "$pat" "$f" && hits="$hits $(basename $f .txt | sed 's/\.html$//')"; done
  echo "$label [$pat] -> $(echo $hits | wc -w) hits:$hits"
}
run UM-S1 -i 'VPA|valid peripheral address' $UM/p*.txt
run UM-S2 -i 'VMA|valid memory address' $UM/p*.txt
run UM-S3 -i 'auto-?vector' $UM/p*.txt
run UM-S4 -i 'interrupt acknowledge|IACK|acknowledge cycle' $UM/p*.txt
run UM-S5 -i 'M6800([^0-9]|$)' $UM/p*.txt
run UM-S6 '' '(^|[^A-Za-z])E (clock|signal|goes|rises|falls|output)|[Ee]nable \(E\)|ENABLE \(E\)' $UM/p*.txt
run UM-S7 -i 'Table 8-14|exception processing execution times' $UM/p*.txt
run PRM-S1 -i 'VPA|valid peripheral address' $PRM/p*.txt
run PRM-S2 -i 'VMA|valid memory address' $PRM/p*.txt
run PRM-S3 -i 'auto-?vector' $PRM/p*.txt
run PRM-S4 -i 'interrupt acknowledge|IACK|acknowledge cycle' $PRM/p*.txt
run PRM-S5 -i 'M6800([^0-9]|$)' $PRM/p*.txt
run PRM-S6 '' '(^|[^A-Za-z])E (clock|signal|goes|rises|falls|output)|[Ee]nable \(E\)|ENABLE \(E\)' $PRM/p*.txt
run PRM-S7 -i 'Table 8-14|execution times?|44 ?\(5/3\)' $PRM/p*.txt
run AHRM-S1 -i 'VPA|valid peripheral' $AHRM/node*.html
run AHRM-S2 -i 'VMA|valid memory address' $AHRM/node*.html
run AHRM-S3 -i 'auto-?vector' $AHRM/node*.html
run AHRM-S4 -i 'interrupt acknowledge|IACK|acknowledge cycle|INTACK' $AHRM/node*.html
run AHRM-S5 -i 'M6800([^0-9]|$)|6800 ' $AHRM/node*.html
run AHRM-S6 '' '(^|[^A-Za-z])E (clock|Clock|signal|cycle)|E-clock|ECLK|[Ee]nable \(E\)' $AHRM/node*.html
run AHRM-S7 -i 'vector number|interrupt vector|CPU space|function code' $AHRM/node*.html
run AHRM-S8 '' 'A12' $AHRM/node*.html
