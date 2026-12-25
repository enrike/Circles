// the slider of Reach: its values are the same, only their place changes
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(300);const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const R=p.locator('#motionSliders .row',{hasText:'Reach'}).locator('input'),v=()=>p.evaluate(()=>st.settings.reach),pos=()=>R.evaluate(x=>+x.value);
ok('it starts at 200',await v()===200&&Math.abs(await pos()-.594)<.002,(await pos()).toFixed(3));
await R.focus();await p.keyboard.press('Home');ok('left end 40',Math.abs(await v()-40)<1e-9,await v());await p.keyboard.press('End');ok('right end 600',Math.abs(await v()-600)<1e-6,await v());
await R.evaluate(x=>{x.value=.5;x.dispatchEvent(new Event('input',{bubbles:true}))});ok('the middle, 155',Math.round(await v())===155,(await v()).toFixed(1));
await R.dblclick();ok('double click: 200',await v()===200,await v());
const r=await p.evaluate(()=>PRESETS.map(o=>{applySession(o.data,true,o.name);return[o.data.settings.reach,st.settings.reach,sessionData().settings.reach]}));ok('the presets keep theirs',r.every(a=>a[0]===a[1]&&a[1]===a[2]),JSON.stringify(r));
ok('no errors',!er.length,er[0]||'');await b.close()})()
