S=/tmp/claude-0/s/383313038043/scratchpad; cd $S; export XF=$S/x.png
one(){ timeout 100 node "$@" > $S/o_$1.txt 2>&1; echo "$1 exit $? ok $(grep -c '\[ok' $S/o_$1.txt) $(grep 'FAIL\|Error' $S/o_$1.txt)"; }
one se.js $S & one ch.js $S & one ki.js $S & one pc.js $S & one t1.js & one sw.js & wait
one fo.js $S & one t3.js $S/y3.png & one t4.js $S/y4.png & one t5.js $S & one ku.js $S & one am.js $S & wait
one ph.js $S & one sh.js $S & one co.js $S & one kb.js $S/x2.png & one de.js $S & one sy.js $S & one rp.js $S & one n.js & one k.js & one c.js & one bt.js & one q.js & wait
