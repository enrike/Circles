const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(400);const n=()=>p.evaluate(()=>pads.length),t=()=>p.textContent('#killBtn'),none=()=>p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});
const shot=f=>p.evaluate(()=>{const r=$('ctlCard').getBoundingClientRect();return{x:r.x-6,y:r.y-6,width:r.width+12,height:r.height+12}}).then(clip=>p.screenshot({path:process.argv[2]+'/'+f,clip}));
await p.evaluate(()=>{pads.forEach((q,i)=>q.selected=i==0);refreshPanel()});await shot('k1.png');
for(let i=0;i<6;i++)await p.click('#killBtn',{delay:5});ok('fast clicks: only the selected pad',await n()==7&&await t()=='Kill',await n());
await W(700);await none();await p.keyboard.press('Delete');ok('Del with none selected: nothing',await n()==7);ok('Clone off',await p.isDisabled('#cloneBtn'));
await p.click('#killBtn');ok('it asks',await t()=='Sure?'&&await n()==7);await W(150);await shot('k2.png');await p.click('#killBtn');ok('a double click does not confirm',await n()==7);
await p.evaluate(()=>{pads[0].selected=true;refreshPanel()});ok('selecting a pad takes the question away',await t()=='Kill');await none();await W(700);await p.click('#killBtn');await W(3200);ok('it forgets after 3 s',await t()=='Kill');
await p.click('#killBtn');await W(700);await p.click('#killBtn');ok('confirmed: all of them',await n()==0&&await t()=='Kill'&&await p.isDisabled('#killBtn'));
await p.click('#newBtn');ok('New Pad after that',await n()==1);await p.click('#cloneBtn');ok('Clone',await n()==2);
ok('no errors',!er.length,er);await b.close()})()
