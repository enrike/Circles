const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:900},deviceScaleFactor:2}),er=[],O=process.argv[2];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(400);
const vis=()=>p.isVisible('#smpCard'),txt=()=>p.textContent('#smpBtn'),play=()=>p.evaluate(()=>playing),wd=()=>p.evaluate(()=>['smpBtn','panelBtn'].map(i=>$(i).getBoundingClientRect().left+','+$(i).offsetWidth).join());
ok('closed at first, not in the panel',!await vis()&&!await p.evaluate(()=>$('panel').contains($('recBtn'))));const w0=await wd();
await p.click('#play');await W(300);await p.click('#smpBtn');ok('opens',await vis());
const c=await p.evaluate(()=>{const r=$('smpCard').getBoundingClientRect();return[r.left,r.right,r.top,r.bottom,view.w].map(Math.round)});ok('inside the window, under the bar',c[1]<=1280&&c[2]>=44,c);
await W(300);await p.screenshot({path:O+'/sf1.png'});
await p.mouse.click(300,700);ok('a click on the field leaves it open',await vis());
await p.keyboard.press('Escape');ok('Esc closes it, the sound goes on',!await vis()&&await play());
await p.keyboard.press('r');await W(1300);ok('R samples without opening it',!await vis()&&/^● 0:01/.test(await txt()),await txt());ok('the bar does not move',await wd()==w0,await wd());await p.screenshot({path:O+'/sf2.png',clip:{x:560,y:0,width:720,height:44}});
await p.click('#smpBtn');await p.keyboard.press('Escape');ok('Esc while it samples: only closes',/^●/.test(await txt())&&!await vis());
await p.keyboard.press('r');await W(400);ok('R stops: a new sample',await p.evaluate(()=>library.some(s=>s.name=='rec-001.wav'))&&await txt()=='Sampling');
await p.click('#smpBtn');await p.evaluate(()=>{setRecGain(-24);const t=$('recThr');t.value=0;t.oninput({target:t})});await p.click('#recBtn');await W(300);ok('waiting',await txt()=='Waiting…'&&await wd()==w0,await txt());await p.click('#recBtn');await W(200);
await p.focus('#recSource');await p.keyboard.press('Escape');ok('Esc from the menu Source closes it',!await vis());await p.click('#smpBtn');
await p.click('#panelBtn');await W(200);ok('panel hidden: the card stays',await vis());await p.screenshot({path:O+'/sf3.png'});await p.click('#panelBtn');
await p.keyboard.press('v');await W(500);ok('full screen: hidden',!await vis());await p.keyboard.press('v');await W(600);ok('back: open again',await vis());
await p.keyboard.press('Escape');await p.keyboard.press('Escape');ok('second Esc stops',!await vis()&&!await play());
for(const w of [1280,1000,999,910,909,830,829,790]){await p.setViewportSize({width:w,height:800});await W(120);const o=await p.evaluate(()=>{const h=document.querySelector('header');return[h.scrollWidth-h.clientWidth,Math.round(h.querySelector('.spacer').offsetWidth)]});ok('bar at '+w,o[0]<=0,o)}
await p.click('#smpBtn');await p.setViewportSize({width:700,height:700});await W(150);const q=await p.evaluate(()=>$('smpCard').getBoundingClientRect().right);ok('narrow: the card stays inside',q<=700,q);
ok('no errors',!er.length,er);await b.close()})()
