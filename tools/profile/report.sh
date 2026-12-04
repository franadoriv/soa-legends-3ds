#!/bin/bash
# The figures of a compare.sh run, by scene (retrace ranges from its disc log), and its windows.
cd "$(dirname "$0")" || exit 1
run=${1:-newgame}
python3 analyze.py "$run" attract:740-988 title:988-2162 opening:2162-2830 ship:2830-8470 \
    deck:10300-12000 battle:12100-15170 a200a:15418-16718 room:16718-17500 walking:17500-17700
for w in 1300-1500 4000-4400 11400-11600 12600-13400 16000-16400 17400-17800; do
    echo
    python3 window.py "$run" "$w" 22
done
