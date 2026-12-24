const {chromium}=require('playwright'),fs=require('fs');const O=process.argv[2],R='/home/user/circles/',N=['1 Calm','2 Rhythm','3 Melody','4 Extreme'];(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']}),p=await b.newPage({viewport:{width:1280,height:900},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file://'+R+'web/index.html');await W(300);
ok('files = page',await p.evaluate(()=>JSON.stringify(PRESETS.map(q=>[q.name,q.data])))===JSON.stringify(N.map(n=>[n+'.json',JSON.parse(fs.readFileSync(R+'presets/'+n+'.json'))])));
const raw=N.map(n=>fs.readFileSync(R+'presets/'+n+'.json','utf8')).join('');ok('no samples, image or path',!/"(samples?|image|trim|path)"|\/home|C:/.test(raw));
const list=()=>p.evaluate(()=>[...$('sessionMenu').options].map(o=>o.text).join('|')+' > '+$('sessionMenu').selectedOptions[0].text);
ok('in the menu at the first start, none selected',await list()=='None selected|1 Calm|2 Rhythm|3 Melody|4 Extreme > None selected',await list());
await p.evaluate(()=>{st.open.sess=true;foldCards();setPadSample(pads[1],library[2].id);padField(pads[1],{t0:.2,t1:.6});const c=document.createElement('canvas');c.width=c.height=20;c.getContext('2d').fillRect(0,0,20,20);setImage({name:'mine.png',data:c.toDataURL(),amount:0})});await p.click('#play');await W(500);
const own=await p.evaluate(()=>[library.length,pads[1].sampleId,pads[0].sampleId]);
for(const i of[0,1,2,3]){await p.selectOption('#sessionMenu',String(i));await W(300);const r=await p.evaluate(i=>({n:pads.length,w:PRESETS[i].data.pads.length,src:pads.every((q,k)=>SOUND_SRC[q.src][0]===PRESETS[i].data.pads[k].source),t:$('toast').textContent,play:playing,img:st.image&&st.image.name,lib:library.length,s:pads[1].sampleId,t0:pads[1].t0,t1:pads[1].t1,s0:pads[0].sampleId}),i);ok(N[i],r.n===r.w&&r.src&&r.play&&r.img==='mine.png'&&r.lib===own[0]&&r.s===own[1]&&r.s0===own[2]&&r.t0===.2&&r.t1===.6&&r.t.startsWith('Preset "'+N[i]+'" loaded'),JSON.stringify(r));
 await W(1200);await p.evaluate(()=>{$('toast').classList.remove('show')});await W(300);await p.locator('#field').screenshot({path:O+'/pz'+(i+1)+'.png'})}
// stopped stays stopped
await p.click('#play');await W(200);await p.selectOption('#sessionMenu','0');ok('does not start playback',!(await p.evaluate(()=>playing)));
// the same one again, by hand
const x0=await p.evaluate(()=>PRESETS[0].data.pads[0].hx);await p.evaluate(()=>padField(pads[0],{hx:.9}));await p.click('#sessionMenu');await W(400);await p.keyboard.press('ArrowDown');await p.keyboard.press('ArrowDown');await p.keyboard.press('Home');await p.keyboard.press('ArrowDown');await p.keyboard.press('Enter');await W(300);
ok('picking it again reloads it',await p.evaluate(x=>pads[0].hx===x&&st.session===0,x0),await list()+' '+await p.evaluate(()=>pads[0].hx));
await p.click('#sessionMenu');await W(400);await p.keyboard.press('Escape');await p.mouse.move(300,400);await W(200);ok('closing the menu keeps the name',(await list()).endsWith('> 1 Calm'),await list());
const imp=(n,o)=>p.setInputFiles('#fileSession',{name:n,mimeType:'application/json',buffer:Buffer.from(JSON.stringify(o))});
await p.selectOption('#sessionMenu','1');await p.click('#sessDel');ok('× takes it off',!(await list()).includes('2 Rhythm'));await W(1300);
const store=await p.evaluate(()=>localStorage['circles.pads.state']);ok('the state has no presets, only the removed name',!JSON.parse(store).sessions.length&&JSON.parse(store).removedPresets.join()=='2 Rhythm.json');
await p.selectOption('#sessionMenu','1');await W(1300);await p.reload();await W(500);ok('stays removed; the selected one stays',await list()=='None selected|1 Calm|3 Melody|4 Extreme > 3 Melody',await list());
await imp('2 Rhythm.json',JSON.parse(fs.readFileSync(R+'presets/2 Rhythm.json')));await W(300);ok('back by importing its file',(await list()).endsWith('> 2 Rhythm'),await list());await W(1300);await p.reload();await W(400);ok('and it stays',(await list()).split('2 Rhythm').length===3,await list());
// a state from before the presets, with its own session selected by number
await p.evaluate(()=>{clearInterval;const s=JSON.parse(localStorage['circles.pads.state']);delete s.removedPresets;s.sessions=[{name:'old.json',data:sessionData()}];s.session=0;window.S=JSON.stringify(s)});
const old=await p.evaluate(()=>S);const c2=await b.newContext(),p2=await c2.newPage();p2.on('pageerror',e=>er.push(''+e));await p2.addInitScript(o=>{if(!localStorage['circles.pads.state'])localStorage['circles.pads.state']=o},old);await p2.goto('file://'+R+'web/index.html');await p2.waitForTimeout(400);
ok('an older state gets them',await p2.evaluate(()=>[...$('sessionMenu').options].map(o=>o.text).join('|')+' > '+$('sessionMenu').selectedOptions[0].text)=='None selected|1 Calm|2 Rhythm|3 Melody|4 Extreme|old > old');
ok('no errors',!er.length,er);await b.close()})()
