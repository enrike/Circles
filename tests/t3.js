const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2});const er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
await p.goto('file:///home/user/circles/web/index.html');await p.evaluate(()=>{st.open.sess=true;foldCards()});await p.waitForTimeout(800);
const still=()=>p.evaluate(()=>pads.every(q=>q.hm===0));ok('start',await still());
await p.click('#play');await p.waitForTimeout(2500);
ok('circles stay',await p.evaluate(()=>pads.every(q=>Math.hypot(q.x-q.hx,q.y-q.hy)<1e-4)));ok('they sound',await p.evaluate(()=>pads.every(q=>q.pg>.1)));
await p.screenshot({path:process.argv[2]});
const mv=()=>p.evaluate(()=>pads.forEach(q=>padField(q,{hm:30})));
await mv();await p.waitForTimeout(500);ok('move with handles',await p.evaluate(()=>pads.every(q=>Math.hypot(q.x-q.hx,q.y-q.hy)>.005)));
for(const id of ['#sessReset','#sessNew']){await mv();await p.click(id);await p.click(id);await p.waitForTimeout(300);ok(id,await still());}
await mv();ok('session keeps handles',await p.evaluate(()=>{const d=sessionData();applySession(d);return pads.every(q=>q.hm===30)}));
ok('session without handles moves',await p.evaluate(()=>{const d=sessionData();d.pads.forEach(q=>{delete q.hm;delete q.ha});applySession(d);return pads.every(q=>q.hm>0)}));
ok('no errors',!er.length,er);await b.close()})()
