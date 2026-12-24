const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(400);
const sel=n=>p.evaluate(n=>{pads.forEach((q,i)=>q.selected=i<n);refreshPanel()},n);
const st=()=>p.evaluate(()=>({t:$('padTitle').textContent,s:$('padSource').textContent,f:$('srcFor').textContent,c:$('ctlFor').textContent+($('ctlCard').classList.contains('all')?'!':''),k:$('killBtn').disabled,all:$('padCard').classList.contains('all'),dis:$('padCard').classList.contains('disabled'),h:$('padCard').offsetHeight,mute:[...$('muteSeg').children].map(b=>+b.classList.contains('on')).join(''),v:pads.map(q=>+q.volDb.toFixed(1)),val:$('padVolVal').textContent,m:pads.map(q=>+q.muted).join(''),l:pads.map(q=>+!!q.locked).join('')}));
const vol=v=>p.evaluate(v=>{$('padVol').value=v;$('padVol').dispatchEvent(new Event('input'))},v);
const shot=n=>p.evaluate(()=>{const a=$('padCard').getBoundingClientRect(),r=$('ctlCard').getBoundingClientRect();return {x:a.x-6,y:a.y-6,width:a.width+12,height:r.bottom-a.y+12}}).then(clip=>p.screenshot({path:process.argv[2]+'/p'+n+'.png',clip}));
await sel(1);let a=await st();ok('one',a.t=='PAD #1'&&!a.all&&a.s.startsWith('Lines'),a.s);const h=a.h;ok('PAD CONTROL one',a.c=='PAD #1');await shot(1);
await vol(-10);a=await st();ok('one: only its volume',a.v[0]==-10&&a.v[1]==-1.4);
await sel(3);a=await st();ok('three',a.s=='3 PADS'&&a.f=='3 PADS'&&!a.all&&a.h==h&&a.val=='-1.4 dB',a.s+' '+a.val);ok('PAD CONTROL three',a.c=='3 PADS');
await p.click('#muteSeg button:nth-child(2)');a=await st();ok('mute three',a.m=='11100000'&&a.mute=='01');await shot(2);
await sel(0);a=await st();ok('none: ALL PADS, live, mixed mute lit on neither side',a.s=='ALL PADS'&&a.all&&!a.dis&&a.mute=='00'&&a.h==h);ok('PAD CONTROL all, Kill on',a.c=='ALL PADS!'&&!a.k);await shot(3);
await p.click('#lockSeg button:nth-child(2)');a=await st();ok('lock all',a.l=='11111111');await p.click('#muteSeg button:nth-child(1)');ok('unmute all',(await st()).m=='00000000');
await vol(4);a=await st();ok('volume keeps the differences',a.v[0]==-4.6&&a.v[1]==4,a.v.join(' '));
await vol(6);await vol(-60);a=await st();ok('down to silence',a.v.every(x=>x==-60)&&a.val=='-∞ dB');await vol(0);a=await st();ok('and the mix comes back',a.v[0]==-8.6&&a.v[1]==0,a.v.join(' '));
await p.click('#play');await p.waitForTimeout(800);await p.dblclick('#padVol');ok('double-click: all -1.4',(await st()).v.every(x=>x==-1.4));
await p.evaluate(()=>{pads.forEach(q=>q.selected=true);[...pads].forEach(()=>{});refreshPanel()});await p.click('#killBtn');await p.waitForTimeout(200);a=await st();ok('no pads: off',a.dis&&!a.all&&a.f=='NO PADS'&&a.mute=='00',a.t);
ok('no errors',!er.length,er);await b.close()})()
