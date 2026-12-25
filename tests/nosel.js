// no pad is selected when the app opens, nor after a session, a preset, New session or the last state
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950}}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));await p.goto('file:///home/user/circles/web/index.html');const W=t=>p.waitForTimeout(t);await W(300);const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),none=async n=>{const r=await p.evaluate(()=>[pads.filter(q=>q.selected).length,primaryId,document.querySelector('#padSource').innerText,pads.length]);ok(n,r[0]===0&&r[1]===-1&&/all pads/i.test(r[2])&&r[3]>0,r.join(' '))};
await none('when it opens');const sel=()=>p.evaluate(()=>{pads[0].selected=true;primaryId=pads[0].id;refreshPanel()});
await sel();const d=await p.evaluate(()=>sessionData());await p.evaluate(d=>applySession(d,true),d);await none('after a session');
await sel();await p.evaluate(()=>applySession(PRESETS[2].data,true,'3 Melody'));await none('after a preset');
await sel();await p.evaluate(()=>{const x=[...document.querySelectorAll('button')].find(b=>/^new session$/i.test(b.textContent.trim()));x.click();if(/sure/i.test(x.textContent))x.click()});await none('after New session');
await sel();await W(1500);await p.reload();await W(400);await none('when it opens with the last state');
await p.evaluate(()=>applySession(PRESETS[2].data,true,'3 Melody'));const q=await p.evaluate(()=>{const r=canvas.getBoundingClientRect();return[r.left+pads[1].hx*r.width,r.top+pads[1].hy*r.height]});await p.mouse.click(...q);ok('a click selects one',await p.evaluate(()=>pads.filter(q=>q.selected).length===1&&primaryId===pads[1].id));
ok('no errors',!er.length,er[0]||'');await b.close()})()
