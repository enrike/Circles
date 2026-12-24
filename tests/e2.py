p='web/index.html';s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
import re
i=s.index('      <div class="row"><label class="wide" title="5 ms equal-power');j=s.index('\n',i)+1
s=s[:i]+s[j:]
r('''id="revSeg" style="--on:#7c3aed"></div></div>
''','''id="revSeg" style="--on:#7c3aed"></div></div>
      <div class="row sampleOnly"><label class="wide" title="5 ms equal-power crossfade at the loop point (max 10% of the region)">Loop crossfade</label><div class="seg" id="xfadeSeg" style="--on:var(--dark)"></div></div>
''')
r("centsStep:10, loopXfade:false, vol","centsStep:10, vol")
r("t0:0, t1:1, reverse:false, muted:false, vol:0.85","t0:0, t1:1, reverse:false, loopXfade:false, muted:false, vol:0.85")
r("const X = p.loopXfade ?","const X = pd.loopXfade ?")
r("                   loopXfade:false, background","                   background")
r("reverse: false, muted: false, locked: false, t0: 0","reverse: false, loopXfade: false, muted: false, locked: false, t0: 0")
r("reverse: p.reverse, muted: p.muted, vol: dbToGain","reverse: p.reverse, loopXfade: p.loopXfade, muted: p.muted, vol: dbToGain")
r("'t1', 'reverse', 'muted', 'src'","'t1', 'reverse', 'loopXfade', 'muted', 'src'")
r("// sample, region and reverse; not the","// sample, region, reverse and crossfade; not the")
r("t0: from.t0, t1: from.t1 };","t0: from.t0, t1: from.t1, loopXfade: from.loopXfade };")
r("reverse: p.reverse, muted: p.muted, t0: p.t0","reverse: p.reverse, loopXfade: p.loopXfade, muted: p.muted, t0: p.t0")
r("reverse: p.reverse, muted: p.muted, locked: p.locked, trim","reverse: p.reverse, loopXfade: p.loopXfade, muted: p.muted, locked: p.locked, trim")
r("reverse: !!q.reverse, muted: !!q.muted, locked","reverse: !!q.reverse, loopXfade: !!(q.loopXfade ?? s.loopXfade), muted: !!q.muted, locked")   
r("reverse: false, muted: false }); p.locked","reverse: false, loopXfade: false, muted: false }); p.locked")
r("[['revSeg', 'reverse', p || all[0]], ","[['revSeg', 'reverse', p || all[0]], ['xfadeSeg', 'loopXfade', p || all[0]], ")
r("{ rev: 'reverse', mute","{ rev: 'reverse', xfade: 'loopXfade', mute")
r("padToggle('rev', () => sourcePads());","padToggle('rev', () => sourcePads()); padToggle('xfade', () => sourcePads());")
i=s.index("seg($('xfadeSeg')");j=s.index('\n',i)+1;s=s[:i]+s[j:]
r("<b>Reverse</b> plays it backwards.</li>","<b>Reverse</b> plays it backwards.\n        <b>Loop crossfade</b> smooths the point where it repeats (5 ms).</li>")
r("also its region and Reverse)","also its region, Reverse and Loop crossfade)")
r(" <b>Loop crossfade</b> (samples),\n        <b>Pad"," and\n        <b>Pad")
r("(<kbd>G</kbd>), and","(<kbd>G</kbd>) and")
r("t0, t1, ...}]","t0, t1, loopXfade, ...}]")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
r("- SETTINGS: Loop crossfade (5 ms equal power, at most 10 % of the region) and Pad animation as in Lauki,","- Loop crossfade (5 ms equal power, at most 10 % of the region; per pad since Dec 2026, see \"Sound sources\") and, in SETTINGS, Pad animation as in Lauki,")
r("- Levels set so that Lines,",'''- Loop crossfade is per pad and sits under Reverse with the other sample controls, not in SETTINGS (owner, Dec 2026; Lauki has one switch
  there for every pad, all of them samples). Off by default; copied and cloned with the sound. Sessions: `loopXfade` in each pad; older ones
  had it in `settings`, and it goes to all their pads.
- Levels set so that Lines,''')
open(p,'w').write(s)
