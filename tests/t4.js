const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2});const er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
for(const play of [0,1]){await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(500);await p.evaluate(()=>localStorage.clear());
 if(play){await p.click('#play');await p.waitForTimeout(500)}
 await p.evaluate(()=>{pads.forEach((q,i)=>{q.selected=i<4});pads[0].locked=true;refreshPanel()});
 const g=()=>p.evaluate(()=>pads.map(q=>[q.hx,q.hy,q.x,q.y].map(v=>v.toFixed(4))));
 const df=(a,b)=>a.map((q,i)=>(q[0]!=b[i][0]||q[1]!=b[i][1]?'S':'-')+(q[2]!=b[i][2]||q[3]!=b[i][3]?'C':'-')).join(' ');
 for(const [id,w] of [['#scrPads','S-'],['#scrCircles','-C'],['#scrBoth','SC']]){const a=await g();await p.click(id);await p.waitForTimeout(250);const d=df(a,await g());ok((play?'playing ':'stopped ')+id,d==['--',w,w,w,'--','--','--','--'].join(' '),d+' · '+await p.textContent('#toast'));}
 await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});await p.click('#scrBoth');await p.waitForTimeout(300);
 let m=[];for(let i=0;i<12;i++){await p.click('#scrPads');m.push(await p.evaluate(()=>Math.max(...pads.map(q=>q.hx))-Math.min(...pads.map(q=>q.hx))))}m=m.sort((a,b)=>a-b)[6];ok('does not shrink',m>.4,m.toFixed(2));}
const r=await p.evaluate(()=>{const c=$('scrBoth').closest('.card').getBoundingClientRect(),l=$('scrPads').previousElementSibling;return {x:c.x-8,y:c.y-8,width:c.width+16,height:c.height+16,fit:l.scrollWidth<=l.clientWidth}});ok('label fits',r.fit);
await p.waitForTimeout(1500);await p.screenshot({path:process.argv[2]});ok('no errors',!er.length,er);await b.close()})()
