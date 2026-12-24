const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2});const er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),D=process.argv[2];
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(600);await p.click('#play');await p.waitForTimeout(500);
const s=()=>p.evaluate(()=>({full,fs:!!document.fullscreenElement,playing,w:view.w,h:view.h,iw:innerWidth,ih:innerHeight,head:document.querySelector('header').offsetHeight,pan:$('panel').offsetWidth,ex:$('fullExit').offsetHeight>0}));
const w=()=>p.waitForTimeout(500);
await p.screenshot({path:D+'/bar.png',clip:{x:560,y:0,width:720,height:44}});
await p.click('#fullBtnTop');await w();let a=await s();ok('enters, native',a.full&&a.fs&&!a.head&&!a.pan&&a.w==a.iw&&a.h==a.ih&&a.playing,JSON.stringify(a));
await p.screenshot({path:D+'/circles-full.png'});
await p.mouse.move(600,300);await p.mouse.move(600,30);ok('exit button near the top',(await s()).ex);await p.mouse.move(600,400);ok('hides',!(await s()).ex);
const at=await p.evaluate(()=>px(pads[0]));await p.mouse.click(at[0],at[1],{button:'right'});await w();ok('menu works',await p.isVisible('#menu'));
await p.keyboard.press('Escape');await w();a=await s();ok('Esc closes menu, still full',a.full&&!await p.isVisible('#menu')&&a.playing);
await p.keyboard.press('h');ok('help visible',await p.isVisible('#help .box'));await p.keyboard.press('h');
await p.keyboard.press('Escape');await w();a=await s();ok('Esc leaves, goes on playing',!a.full&&!a.fs&&a.playing&&a.head==44&&a.pan>0);
await p.keyboard.press('Escape');await w();ok('next Esc stops',!(await s()).playing);await p.click('#play');
for(const k of ['v','F11']){await p.keyboard.press(k);await w();const i=(await s()).full;await p.keyboard.press(k);await w();ok(k+' in and out',i&&!(await s()).full&&!(await s()).fs);}
await p.keyboard.press('v');await w();await p.evaluate(()=>document.exitFullscreen());await p.waitForTimeout(100);await p.keyboard.press('Escape');await w();a=await s();ok('browser leaves by itself + its Esc: sound goes on',!a.full&&a.playing);
await p.keyboard.press('v');await w();await p.mouse.move(600,30);await p.click('#fullExit');await w();ok('exit button',!(await s()).full);
await p.evaluate(()=>{document.documentElement.requestFullscreen=()=>Promise.reject(new Error('no'))});await p.keyboard.press('v');await w();a=await s();ok('refused: fills the window',a.full&&!a.fs&&a.w==a.iw&&a.h==a.ih);
await p.waitForTimeout(1200);await p.reload();await w();ok('not kept on reload',!(await s()).full);
ok('not in the session',await p.evaluate(()=>!('full' in sessionData())));
for(const W of [1280,1024,800]){await p.setViewportSize({width:W,height:800});ok('bar fits at '+W,await p.evaluate(()=>{const h=document.querySelector('header');return h.scrollWidth<=h.clientWidth}));}
ok('no errors',!er.length,er);await b.close()})()
