// The name of the app: what is saved says Clinamen, and what was saved as Circles (sessions, browser state) still opens.
const {chromium}=require('playwright');(async()=>{const U='file:///home/user/circles/web/index.html',b=await chromium.launch(),c=await b.newContext({viewport:{width:1300,height:900}}),p=await c.newPage(),er=[];p.on('pageerror',e=>er.push(''+e));
const ok=(n,v,x='')=>console.log(v?'[ok]':'[FAIL]',n,v?'':x),W=t=>p.waitForTimeout(t);await p.goto(U);await W(500);
ok('title and bar',await p.title()=='Clinamen'&&await p.textContent('.name')=='Clinamen');
ok('a session says Clinamen',await p.evaluate(()=>sessionData().app)=='Clinamen');
ok('the presets too',await p.evaluate(()=>PRESETS.every(x=>x.data.app=='Clinamen')&&PRESETS.length==4));
const imp=(app,name)=>p.evaluate(async([app,name])=>{const d={...sessionData(),app};d.settings={...d.settings,reach:333};if(!app)delete d.app;const n=st.sessions.length;await importSessions([new File([JSON.stringify(d)],name)]);return st.sessions.length-n},[app,name]);
ok('opens Circles',await imp('Circles','old.json')==1);ok('opens Clinamen',await imp('Clinamen','new.json')==1);ok('opens one without app',await imp('','none.json')==1);
ok('refuses Lauki',await imp('Lauki','l.json')==0);
const dl=p.waitForEvent('download');await p.evaluate(()=>$('sessSave').onclick());ok('file name',/^clinamen-.*\.json$/.test((await dl).suggestedFilename()));
const c2=await b.newContext(),q=await c2.newPage();q.on('pageerror',e=>er.push(''+e));const s=await p.evaluate(()=>{const d=sessionData();d.app='Circles';d.settings={...d.settings,reach:333};d.sessions=[{name:'mine.json',data:{...sessionData(),app:'Circles'}}];d.session='mine.json';return JSON.stringify(d)});
await q.addInitScript(s=>{if(!localStorage['circles.pads.state'])localStorage['circles.pads.state']=s},s);await q.goto(U);await q.waitForTimeout(500);
ok('the state kept by the browser opens',await q.evaluate(()=>st.sessions.some(x=>x.name=='mine.json')&&sessionData().settings.reach==333));
ok('no errors',!er.length,er);await b.close()})()
