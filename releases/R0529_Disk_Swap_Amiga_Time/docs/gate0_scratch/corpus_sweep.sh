#!/bin/sh
# usage: sweep.sh 'REGEX'  -> one line per node: guide node  title  (LC_ALL=C grep -a -l -i -E)
cd "$(dirname "$0")"
for f in $(LC_ALL=C /bin/grep -a -l -i -E "$1" txt/* ahrm_txt/* 2>/dev/null); do
  t=$(LC_ALL=C grep -a -v '^\s*$' "$f" | head -1 | cut -c1-90 | tr -d '\r')
  g=$(basename "$f" | sed 's/__node.*//'); n=$(basename "$f" | sed 's/.*__node//; s/\.html//')
  echo "$g node$n | $t"
done | sort
