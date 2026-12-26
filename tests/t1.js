const {chromium}=require('playwright');(async()=>{
const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const p=await b.newPage({viewport:{width:1280,height:950}});
const errs=[];p.on('console',m=>m.type()=='error'&&errs.push(m.text()));p.on('pageerror',e=>errs.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(1200);
const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const names=()=>p.evaluate(()=>pads.map(q=>q.src?'syn':(getSample(q.sampleId)||{name:'-'}).name));
const menu=()=>p.evaluate(()=>$('sampleMenu').selectedOptions[0].text);
const r=await p.evaluate(()=>{const r=canvas.getBoundingClientRect();return [r.left+15,r.top+300]});
await p.mouse.click(...r);await p.click('#srcSeg button:nth-child(1)');
ok('source on all',(await names()).every(n=>n!='syn'));ok('mixed menu shows placeholder',(await menu()).startsWith('—'),await menu());
ok('delete off',await p.isDisabled('#delBtn'));
await p.selectOption('#sampleMenu',{label:'drone.wav'});ok('menu on all',(await names()).every(n=>n=='drone.wav'),await p.textContent('#toast'));
ok('menu shows it',await menu()=='drone.wav');ok('delete on',!await p.isDisabled('#delBtn'));
await p.click('#revSeg button:nth-child(2)');ok('reverse on all',await p.evaluate(()=>pads.every(q=>q.reverse)));
ok('reverse switch ON',await p.evaluate(()=>$('revSeg').children[1].classList.contains('on')));
ok('region off',await p.evaluate(()=>getComputedStyle($('region')).pointerEvents)=='none');
await p.screenshot({path:process.env.SHOT||'/dev/null',type:'png'});
const c=await p.evaluate(()=>{const r=canvas.getBoundingClientRect(),[x,y]=px(pads[0]);return [r.left+x,r.top+y]});
await p.mouse.click(...c);await p.selectOption('#sampleMenu',{label:'wind.wav'});await p.click('#revSeg button:nth-child(1)');
const n=await names();ok('one selected: only it',n[0]=='wind.wav'&&n.slice(1).every(x=>x=='drone.wav')&&await p.evaluate(()=>!pads[0].reverse&&pads[1].reverse));
if(process.env.XF){
 ok('xfade off by default',await p.evaluate(()=>pads.every(q=>!q.loopXfade)));
 await p.click('#xfadeSeg button:nth-child(2)');ok('xfade only pad 1',await p.evaluate(()=>pads.map(q=>+q.loopXfade).join(''))=='10000000');
 await p.evaluate(()=>copyPad(pads[0],[pads[1]],false));ok('copied',await p.evaluate(()=>pads[1].loopXfade));
 await p.evaluate(()=>clonePads([pads[0]]));ok('cloned',await p.evaluate(()=>pads[8].loopXfade));
 const d=await p.evaluate(()=>sessionData());ok('session per pad',d.pads.map(q=>+q.loopXfade).join('')=='110000001'&&!('loopXfade' in d.settings));
 ok('round trip',await p.evaluate(d=>{applySession(d);return pads.map(q=>+q.loopXfade).join('')},d)=='110000001');
 for(const v of [true,false]){const o=JSON.parse(JSON.stringify(d));o.pads.forEach(q=>delete q.loopXfade);o.settings.loopXfade=v;
  ok('old session '+v,await p.evaluate(([d,v])=>{applySession(d);return pads.every(q=>q.loopXfade===v)},[o,v]));}
 // engine: a ramp loops with a jump only where the pad has no crossfade
 const e=await p.evaluate(()=>{const src=$('pitchgrid').textContent+$('worklet').textContent;
  const E=new Function('sampleRate','AudioWorkletProcessor','registerProcessor',src+';return Engine;')(48000,class{},()=>{});
  const run=x=>{const e=new E(48000);e.p.vol=.8;e.p.pitchMin=-12;e.p.pitchMax=12;const N=4800,d=new Float32Array(N).map((_,i)=>i/N);e.samples.set(1,{data:d,sr:48000});
   for(const i of [0,1])e.setPad(i,{active:true,sample:1,x:.5,y:.5,loopXfade:x,muted:i==1});e.freeze=true;e.playing=true;
   let m=0,pr=0;const L=new Float32Array(128),R=new Float32Array(128);for(let b=0;b<400;b++){e.process(L,R,128);for(const v of L){if(b>100)m=Math.max(m,Math.abs(v-pr));pr=v}}return m};
  return [run(false),run(true)]});ok('engine per pad, biggest step off/on',e[1]<e[0]/20&&e[0]>.05,e.map(x=>x.toFixed(4)));
 await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});await p.click('#xfadeSeg button:nth-child(2)');ok('xfade on all',await p.evaluate(()=>pads.every(q=>q.loopXfade)));
 await p.evaluate(()=>{pads.forEach((q,i)=>q.selected=!i);primaryId=pads[0].id;refreshPanel()});await p.waitForTimeout(800);
 ok('playing',await p.evaluate(()=>playing));
 const gaps=await p.evaluate(()=>[...$('srcCard').children].filter(e=>e.offsetHeight).map(e=>e.getBoundingClientRect()).map((q,i,a)=>i?+(q.top-a[i-1].bottom).toFixed(1):0).slice(1));ok('gaps',gaps[0]==6&&gaps.slice(1).every(g=>g==5),gaps);
 const q=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2});q.on('pageerror',e=>errs.push(''+e));
 await q.goto('file:///home/user/circles/web/index.html');await q.waitForTimeout(800);
 await q.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel();setSource(0);pads[0].selected=true;primaryId=pads[0].id;refreshPanel();$('toast').classList.remove('show')});
 await q.click('#xfadeSeg button:nth-child(2)');await q.waitForTimeout(300);await q.screenshot({path:process.env.XF});
}
ok('no console errors',!errs.length,errs);await b.close()})()
