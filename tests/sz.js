// Size: its ends, the presets inside, and a session saved outside
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950}}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(300);const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const hz=()=>p.evaluate(()=>(document.querySelector('#plateSliders').innerText.match(/\d+ Hz/)||[''])[0]);
ok('the default stays',await hz()==='73 Hz',await hz());
const r=await p.evaluate(()=>PRESETS.map(o=>{applySession(o.data,true,true);return[o.data.settings.plateSize,st.settings.plateSize]}));ok('the presets do not change',r.length===4&&r.every(([a,b])=>a===b),JSON.stringify(r));
for(const [v,w] of[[0,'101 Hz'],[1,'33 Hz'],[.6,'58 Hz']]){await p.evaluate(v=>{const d=JSON.parse(JSON.stringify(sessionData()));d.settings.plateSize=v;applySession(d,true)},v);const h=await hz();ok('a session with Size '+v,h===w,h)}
const R=p.locator('#plateSliders input[type=range]').nth(1);const e=await R.evaluate(x=>[+x.min,+x.max]);ok('ends of the slider',e[0]===.35&&e[1]===.85,e.join(' '));
await R.focus();await p.keyboard.press('Home');const h=await hz(),v=await p.evaluate(()=>st.settings.plateSize);ok('by hand to the left end',h==='101 Hz'&&v===.35,h+' '+v);
ok('no errors',!er.length,er[0]||'');await b.close()})()
