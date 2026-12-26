#!/bin/bash
# groups of 4 at once; the ones that depend on timing, two at a time at the end
cd "$(dirname "$0")"; S=$PWD
f(){ timeout 60 node $1.js $(case $1 in t1|sw|n|k|c|bt|q) ;; t3|t4|kb) echo $S/y_$1.png;; *) echo $S;; esac) > r_$1.txt 2>&1; echo "$1 exit $? ok $(grep -c '^\[ok' r_$1.txt) $(grep FAIL r_$1.txt)"; }; export -f f; export S
printf '%s\n' sw se pc t1 am t3 ku t5 fo t4 rp sy kb bt ph k q c de kq pz ar im px pg te dk gd fk th tm pr dm sz ln ns sw hd rc nosel sq rg cards folds vec name esc copy bar | xargs -P4 -I{} bash -c 'f {}'
printf "%s\n" ki n sh co ch so nr | xargs -P3 -I{} bash -c 'f {}'
f tw      # alone: it measures how fast the hand goes
echo done
