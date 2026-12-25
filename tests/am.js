const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(400);
const q=()=>p.evaluate(()=>[$('srcFor').textContent,$('srcCard').classList.contains('all'),$('srcCard').offsetHeight]);
const shot=async n=>p.screenshot({path:process.argv[2]+'/a'+n+'.png',clip:await p.evaluate(()=>{const a=$('padCard').getBoundingClientRect(),r=$('srcCard').getBoundingClientRect();return {x:a.x-6,y:a.y-6,width:a.width+12,height:r.bottom-a.y+12}})});
await p.evaluate(()=>{pads[0].selected=true;primaryId=pads[0].id;refreshPanel()});const one=await q();ok('one pad: plain',!one[1],one);await shot(1);
await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});const all=await q();ok('none: amber',all[1]&&all[0]=='ALL PADS'&&all[2]==one[2],all);await shot(2);
await p.evaluate(()=>{pads.slice(0,3).forEach(q=>q.selected=true);refreshPanel()});const t=await q();ok('three: plain',!t[1]&&t[0]=='3 PADS',t);
await p.evaluate(()=>{pads.forEach(q=>q.selected=true);refreshPanel()});ok('all selected: amber',(await q())[1]);
await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel();setSource(0)});await p.waitForTimeout(200);await shot(3);ok('no errors',!er.length,er);await b.close()})()
