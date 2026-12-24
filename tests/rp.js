const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:900},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(300);
await p.evaluate(()=>{pads.forEach((q,i)=>q.selected=i==0);primaryId=pads[0].id;setSource(4);refreshPanel()});
const val=k=>p.evaluate(k=>$('src_'+k).parentNode.children[2].textContent,k),set=(k,i)=>p.evaluate(([k,i])=>{const e=$('src_'+k);e.value=i;e.oninput();return[pads[0][k]*60,+e.value]},[k,i]);
ok('Pluck: 120 BPM',await val('rate')=='120 BPM',await val('rate'));
let r=await set('rate',0);ok('left: once',await val('rate')=='once'&&r[0]==0);r=await set('rate',1);ok('20 BPM',await val('rate')=='20 BPM',r);r=await set('rate',200);ok('720 BPM',await val('rate')=='720 BPM'&&r[0]<=720,r);
ok('every place of the slider stays put',await p.evaluate(()=>[...Array(201).keys()].filter(i=>Math.abs(BPM_SLIDER.place(BPM_SLIDER.value(i))-i)>1).length==0));
await p.dblclick('#src_rate');ok('double-click: 120',await val('rate')=='120 BPM');
await p.evaluate(()=>{$('srcCard').scrollIntoView()});await p.locator('#srcCard').screenshot({path:process.argv[2]+'/rp.png'});
await p.evaluate(()=>{const j=pads.findIndex((q,i)=>i==1);setSource(5);padField(pads[0],{x:.45,y:.5,hm:0});padField(pads[1],{x:.5,y:.5,hm:0});setPlaying(true)});ok('Klang: once',await val('blows')=='once');
await set('blows',BPM());await W(1200);const n0=await p.evaluate(()=>pads[0].starts);await W(4000);const n=await p.evaluate(()=>pads[0].starts)-n0,bpm=await p.evaluate(()=>pads[0].blows*60);ok('it strikes at that BPM',Math.abs(n-bpm/60*4)<=1.5,n+' blows in 4 s at '+bpm);
ok('no errors',!er.length,er);await b.close();function BPM(){return 1+Math.round(199*Math.log(180/20)/Math.log(36))}})()
