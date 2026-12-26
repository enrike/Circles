// Esc never stops the sound: each press does one thing, the first that applies (guide §3).
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:860}}),er=[];p.on('pageerror',e=>er.push(''+e));await p.goto('file:///home/user/circles/web/index.html');
const W=t=>p.waitForTimeout(t),ok=(v,n,x='')=>console.log(v?'[ok]':'[FAIL]',n,v?'':JSON.stringify(x)),E=(f,a)=>p.evaluate(f,a),esc=async()=>{await p.keyboard.press('Escape');await W(80)};
const s=()=>E(()=>({play:playing,sel:selectedPads().length,menu:$('menu').style.display==='block',help:$('help').classList.contains('show'),full,drag:!!gesture}));
const at=i=>E(i=>{const r=canvas.getBoundingClientRect();return[r.left+pads[i].hx*r.width,r.top+pads[i].hy*r.height]},i);
await W(300);await p.click('#play');await W(300);const [x,y]=await at(0);await p.mouse.click(x,y);await W(60);let a=await s();ok(a.play&&a.sel===1,'playing, one selected',a);
await p.mouse.click(x,y,{button:'right'});await W(80);a=await s();ok(a.menu,'menu open',a);await esc();a=await s();ok(!a.menu&&a.sel>0&&a.play,'closes the menu, keeps the selection',a);
await p.keyboard.press('h');await esc();a=await s();ok(!a.help&&a.sel>0&&a.play,'closes Help, keeps the selection',a);
await p.mouse.move(x,y);await p.mouse.down();await p.mouse.move(x+40,y+10,{steps:4});ok((await s()).drag,'dragging');await esc();a=await s();ok(!a.drag&&a.sel>0&&a.play,'cancels the drag, keeps the selection',a);await p.mouse.up();
await p.keyboard.press('v');await W(500);ok((await s()).full,'full screen');await esc();a=await s();ok(!a.full&&a.sel>0&&a.play,'leaves full screen, keeps the selection',a);
await W(500);await p.keyboard.press('v');await W(500);await p.evaluate(()=>document.exitFullscreen());await W(80);await esc();a=await s();ok(!a.full&&a.sel>0&&a.play,'the browser leaves by itself and sends its Esc: keeps the selection',a);
await W(500);await p.keyboard.press('h');await p.keyboard.down('Escape');for(let i=0;i<4;i++)await p.keyboard.down('Escape');await p.keyboard.up('Escape');a=await s();ok(!a.help&&a.sel>0,'held down: one step',a);
await p.focus('#recSource').catch(()=>{});await E(()=>$('grid')&&$('grid').focus());await esc();
if((await s()).sel)await esc();a=await s();ok(a.sel===0&&a.play,'clears the selection',a);
ok(await E(()=>/ALL PADS/.test($('panel')?$('panel').textContent:document.querySelector('aside').textContent)),'the panel says ALL PADS');
for(let i=0;i<5;i++)await esc();a=await s();ok(a.play&&(await E(()=>pads.length))===8,'five more: it goes on sounding',a);
const n=await E(()=>st.freeze);await p.keyboard.press('f');ok(await E(()=>st.freeze)!==n,'the keys go on working');
ok(!er.length,'no errors',er);await b.close()})()
