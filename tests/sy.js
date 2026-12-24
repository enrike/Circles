const {chromium}=require('playwright'),L=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const E=L.make(L.load().src);
function hits(sync,b0,b1,late,secs=6,part){const e=new E(48000);Object.assign(e.p,{plate:0,vol:.5});const P=(x,b,s)=>({active:true,src:s,rate:b/60,blows:b/60,sync,note:57,hx:x,hy:.5,x,y:.5,ha:0,hm:0,vol:.5});
 e.setPad(0,P(.45,b0,4));e.setPad(2,{active:true,src:1,muted:true,hx:.5,hy:.5,x:.5,y:.5,ha:0,hm:0,vol:.5});e.playing=true;const l=new Float32Array(128),r=new Float32Array(128),t=[[],[]],c=[0,0];const N=secs*375;
 for(let b=0;b<N;b++){if(b==late)e.setPad(1,P(.55,b1,5));if(part&&b==part){e.pads[1].x=.02;e.pads[1].y=.02}if(part&&b==part+100){e.pads[1].x=.55;e.pads[1].y=.5}const s=[0,1].map(i=>e.pads[i].starts);e.process(l,r,128);[0,1].forEach(i=>{if(e.pads[i].starts>s[i]&&b!=late)t[i].push(b*128/48000)})}return t}
const near=(a,b)=>a.map(t=>Math.min(...b.map(u=>Math.abs(u-t))));
let [a,b]=hits(1,120,120,137);ok('120 + 120, one 0.37 s late: together',b.length>=9&&Math.max(...near(b,a))<.004,b.slice(0,4).map(v=>v.toFixed(3))+' / '+a.slice(0,4).map(v=>v.toFixed(3)));
[a,b]=hits(0,120,120,137);ok('Sync off: each on its own',Math.min(...near(b.slice(1),a))>.05);
[a,b]=hits(1,120,180,137);ok('120 + 180: together once a second',near(b,a).filter(d=>d<.004).length>=5&&b.length>=15,b.length);
[a,b]=hits(1,120,120,137,6,600);ok('parts and comes back: still together',Math.max(...near(b,a))<.004&&b.length>=7,b.length);
[a]=hits(1,120,120,1e9,30);ok('no drift in 30 s',a.every(t=>Math.abs(t*2-Math.round(t*2))<.006)&&a.length>=59&&a.length<=61,a.length);
(async()=>{const br=await chromium.launch(),p=await br.newPage({viewport:{width:1280,height:900},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(300);const on=()=>p.evaluate(()=>[...$('syncSeg').children].map(b=>+b.classList.contains('on')).join('')),sel=n=>p.evaluate(n=>{pads.forEach((q,i)=>q.selected=i<n);primaryId=n?pads[0].id:-1;refreshPanel()},n);
await sel(1);ok('Lines: no Sync',!await p.isVisible('#syncSeg'));await sel(3);await p.evaluate(()=>setSource(4));ok('Pluck: off',await on()=='10');
await p.click('#syncSeg button:nth-child(2)');ok('on, only the selected',await on()=='01'&&await p.evaluate(()=>pads.map(q=>q.sync).join(''))=='11100000');await p.locator('#srcCard').screenshot({path:process.argv[2]+'/sy.png'});
await p.evaluate(()=>{padField(pads[1],{sync:0});refreshPanel()});ok('mixed: neither side lit',await on()=='00');
await p.evaluate(()=>setSource(5));ok('Klang on once: nothing to sync',await p.isDisabled('#syncSeg button'));await p.evaluate(()=>{const e=$('src_blows');e.value=90;e.oninput()});ok('with a BPM: enabled',!await p.isDisabled('#syncSeg button'));
ok('sessions and clones keep it',await p.evaluate(()=>{pads[0].sync=1;const o=synthFrom(JSON.parse(JSON.stringify(sessionData())).pads[0]);const n=pads.length;clonePads([pads[0]]);return o.sync===1&&pads[n].sync===1&&synthFrom({source:'pluck'}).sync===0}));
await p.click('#play');await p.waitForTimeout(600);ok('no errors',!er.length,er);await br.close()})()
