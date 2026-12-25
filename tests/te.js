const {chromium}=require('playwright');(async()=>{const O=process.argv[2],b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:800},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(300);const g=()=>p.evaluate(()=>{const t=$('toast');return{t:t.textContent,s:t.classList.contains('show'),bg:getComputedStyle(t).backgroundColor}}),RED='rgb(190, 18, 60)';let a;
await p.evaluate(()=>toast('Hello'));a=await g();ok('a normal one is grey',a.s&&a.bg!=RED,a.bg);
await p.evaluate(()=>importSessions([new File(['{"app":"Lauki"}'],'other.json')]));await W(100);a=await g();ok('not a session: red',a.s&&a.bg==RED&&a.t.includes('other.json'),a.t);
await p.evaluate(()=>toast('Later'));await W(1800);a=await g();ok('a normal one waits',a.t.includes('other.json')&&a.bg==RED);await W(900);a=await g();ok('and is shown after 2.4 s',a.t=='Later'&&a.s&&a.bg!=RED,a.t);
await W(3400);ok('and goes',!(await g()).s);
await p.evaluate(()=>loadFiles([new File(['nonsense'],'broken.wav')]));await W(300);a=await g();ok('a damaged file: red',a.bg==RED&&a.t.includes('broken.wav'),a.t);
await p.evaluate(()=>toast('Another',true));ok('another error replaces it at once',(await g()).t=='Another');
await W(4600);ok('an error stays 5 s',(await g()).s);await W(700);ok('and goes',!(await g()).s);
await p.evaluate(()=>setImage(null));await p.evaluate(()=>{const d=JSON.parse(JSON.stringify(sessionData()));d.pads[0]={...d.pads[0],src:'sample',sample:'kick.wav'};d.samples=[];applySession(d)});await W(150);a=await g();ok('missing sample: red',a.bg==RED&&a.t.includes('kick.wav'),a.t);
await p.evaluate(()=>applySession(JSON.parse(JSON.stringify(sessionData()))));
await p.evaluate(()=>{toastAt=0;toast('Not Circles sessions: other.json',true)});await W(350);await p.screenshot({path:O+'/error.png'});ok('no errors',!er.length,er);await b.close()})()
