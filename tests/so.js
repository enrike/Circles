// Solo: only the selected pads are heard
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t),m=p.mouse;
await p.goto('file:///home/user/circles/web/index.html');await W(300);
await p.evaluate(()=>{pads.forEach((a,i)=>padField(a,{hx:.1+.1*i,hy:.15,x:.3+.03*i,y:.5+.03*i,src:1}))});await p.click('#play');await W(400);
const o=await p.evaluate(()=>{const r=canvas.getBoundingClientRect();return[r.left,r.top,r.width,r.height]}),click=async(x,y)=>{await m.move(o[0]+x*o[2],o[1]+y*o[3]);await m.down();await m.up();await W(350)};
const on=()=>p.evaluate(()=>pads.map((a,i)=>a.pg>.002?i:-1).filter(i=>i>=0).join('')),solo=v=>p.click(`#soloSeg button:nth-child(${v?2:1})`).then(()=>W(350));
const d=()=>p.evaluate(()=>pads[2].d);
await click(.3,.15);ok('off: all are heard',await on()==='01234567',await on());const d0=await d();await solo(1);ok('on: only the selected one',await on()==='2',await on());ok('its circle is as big as before',Math.abs(await d()-d0)<.5);await p.screenshot({path:process.argv[2]+'/solo.png'});
await click(.6,.15);ok('it follows the selection',await on()==='5',await on());await p.keyboard.down('Shift');await click(.2,.15);await p.keyboard.up('Shift');ok('several',await on()==='15',await on());
await click(.9,.9);ok('none selected: all',await on()==='01234567',await on());
await p.evaluate(()=>padField(pads[3],{muted:true}));await click(.4,.15);ok('Mute wins',await on()==='',await on());await solo(0);ok('off: all but the muted one',await on()==='0124567',await on());ok('Mute as it was',await p.evaluate(()=>pads.map(a=>+a.muted).join('')==='00010000'));
await click(.3,.15);await solo(1);const s=await p.evaluate(()=>JSON.stringify(sessionData()));ok('not in the sessions',!/solo/i.test(s)&&JSON.parse(s).pads.filter(a=>a.muted).length===1);
await p.evaluate(()=>{const n=createPad({src:1,hx:.5,hy:.8,x:.4,y:.5});refreshPanel()});await W(350);ok('a new pad waits its turn',await on()==='2',await on());
await p.evaluate(s=>applySession(JSON.parse(s)),s);await W(1200);ok('a session turns it off',await p.evaluate(()=>!st.solo)&&(await on()).length>=6,await on());ok('the switch too',await p.evaluate(()=>document.querySelector('#soloSeg button').classList.contains('on')));
ok('no errors',!er.length,er);await b.close()})()
