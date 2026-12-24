const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950}}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(400);await p.click('#play');await p.waitForTimeout(800);
const on=()=>p.evaluate(()=>pads.every(q=>q.pg>.2));await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});
for(const s of [2,3,1]){await p.evaluate(s=>setSource(s),s);await p.waitForTimeout(400);ok('source '+s+' on all pads sounds',await on()&&await p.evaluate(s=>pads.every(q=>q.src===s),s))}
ok('no errors',!er.length,er);await b.close()})()
