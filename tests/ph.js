const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(400);
await p.evaluate(()=>{pads.forEach((q,i)=>{setPadSample(q,library[0].id);padField(q,{src:0,x:i?.9:.15,y:i?.8:.2,hx:.1+.8*(i%4)/3,hy:i<4?.35:.65,hm:0});q.selected=i==0});primaryId=pads[0].id;st.reach=40;post({type:'params',p:{reach:40}});refreshPanel()});
await p.click('#play');await W(500);
const tr=async()=>{const a=[];for(let i=0;i<14;i++){a.push(await p.evaluate(()=>pads[0].phase));await W(40)}const d=a.slice(1).map((v,i)=>v-a[i]).filter(v=>Math.abs(v)>1e-9);return{up:d.filter(v=>v>0).length,down:d.filter(v=>v<0).length,a:a.map(v=>v.toFixed(2)).join(' ')}};
const silent=await p.evaluate(()=>pads[0].pg);let q=await tr();ok('silent, alone: it moves to the right',silent<1e-3&&q.up>=8&&q.up>q.down,q.a);
await p.click('#revSeg button:nth-child(2)');await W(200);q=await tr();ok('Reverse: to the left',q.down>=8&&q.down>q.up,q.a);
await p.screenshot({path:process.argv[2]+'/ph.png'});
await p.click('#muteSeg button:nth-child(2)');await W(200);q=await tr();ok('muted: it moves',q.down>=8,q.a);await p.click('#muteSeg button:nth-child(1)');
await p.click('#revSeg button:nth-child(1)');await W(200);q=await tr();ok('Reverse off: to the right',q.up>q.down,q.a);
await p.click('#play');await W(300);q=await tr();ok('stopped: still',q.up+q.down==0);ok('no errors',!er.length,er);await b.close()})()
