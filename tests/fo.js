const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:900},deviceScaleFactor:2}),er=[],O=process.argv[2];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t),U='file:///home/user/circles/web/index.html';
await p.goto(U);await W(400);const op=()=>p.isVisible('#recBtn'),bd=()=>p.textContent('#recBadge');
const crop=f=>p.evaluate(()=>{const r=$('smpCard').getBoundingClientRect();return{x:r.x-6,y:r.y-6,width:r.width+12,height:r.height+12}}).then(clip=>p.screenshot({path:O+'/'+f,clip}));
ok('closed at first, with its meter and state',!await op()&&await p.isVisible('#recMeter')&&await bd()=='READY');const h=await p.evaluate(()=>$('smpCard').offsetHeight);ok('one line',h<36,h);
await p.click('#play');await W(500);await p.screenshot({path:O+'/fo0.png'});await p.keyboard.press('r');await W(1200);ok('R samples closed',!await op()&&/REC 0:01/.test(await bd()),await bd());await crop('fo1.png');
await p.keyboard.press('r');await W(400);ok('a new sample',await p.evaluate(()=>library.some(s=>s.name=='rec-001.wav')));
await p.click('#smpCard .fold');ok('the title opens it',await op());await crop('fo2.png');await p.click('#recBadge');ok('the rest of the line closes it',!await op());
await p.focus('#smpCard .fold');await p.keyboard.press('Enter');ok('with the keyboard',await op());
await p.click('#recBtn');await W(300);ok('its button samples and it stays open',/REC/.test(await bd())&&await op());await p.click('#recBtn');await W(1300);
const vs=k=>p.isVisible('#'+k+'Body');ok('SESSIONS closed, SETTINGS open',!await vs('sess')&&await vs('set')&&await p.textContent('#sessTag')=='None selected'&&await p.isVisible('#sessTag'));
const ch=(i,v)=>p.evaluate(([i,v])=>{const e=$(i);e.value=v;e.onchange({target:e})},[i,v]);await ch('gridMenu',2);
await p.click('[data-fold=sess] .fold');await p.click('[data-fold=smp] .fold');await p.evaluate(()=>{st.sessions.push({name:'circles-lines-2026_12_24_13_20_10.json',data:sessionData()});st.session=st.sessions.length-1;refreshSessionMenu()});
const cr=(f)=>p.evaluate(()=>{const a=document.querySelector('[data-fold=smp]').getBoundingClientRect(),b=document.querySelector('[data-fold=set]').getBoundingClientRect();return{x:a.x-6,y:a.y-6,width:a.width+12,height:b.bottom-a.top+12}}).then(clip=>p.screenshot({path:O+'/'+f,clip}));
await p.setViewportSize({width:1280,height:1100});await W(200);ok('open: no label',!await p.isVisible('#sessTag')&&!await p.isVisible('#setTag'));await cr('fs1.png');
await p.click('[data-fold=sess] .fold');await p.click('[data-fold=set] .fold');ok('closed: session and scale',await p.textContent('#sessTag')=='circles-lines-2026_12_24_13_20_10'&&/pentatonic/i.test(await p.textContent('#setTag')),await p.textContent('#setTag'));await cr('fs2.png');
const w=await p.evaluate(()=>[...document.querySelectorAll('aside .head')].every(h=>h.scrollWidth<=h.clientWidth));ok('nothing sticks out',w);
await ch('gridMenu',0);ok('Grid off: no label',!await p.isVisible('#setTag'));await p.click('[data-fold=set] .fold');await p.click('#sessReset');ok('reset asks',await p.textContent('#sessReset')=='Sure?');await p.click('#sessReset');
await p.click('[data-fold=smp] .fold');await p.click('[data-fold=set] .fold');await W(1300);await p.reload();await W(400);ok('as it was left',await op()&&!await vs('sess')&&!await vs('set'));ok('no errors',!er.length,er);await b.close()})()
