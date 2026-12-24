const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2});const er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(800);await p.click('#play');await p.waitForTimeout(500);await p.click('#newBtn');
const g=()=>p.evaluate(()=>pads.slice(-1).concat(pads[0]).map(q=>[q.hm,q.x-q.hx,q.y-q.hy]));await p.waitForTimeout(300);console.log(await g());await p.waitForTimeout(3000);console.log(await g());
await p.screenshot({path:process.argv[2],clip:{x:200,y:250,width:560,height:500}});
const h=await p.evaluate(()=>{const q=pads.at(-1),r=canvas.getBoundingClientRect(),[x,y]=px(q),u=view.h/600;const f=l=>[r.left+x+Math.cos(q.ha)*l*u,r.top+y+Math.sin(q.ha)*l*u];return [f(20),f(70)]});
await p.mouse.move(...h[0]);await p.mouse.down();await p.mouse.move(...h[1],{steps:5});await p.mouse.up();await p.waitForTimeout(1000);console.log('handle pulled',await g(),'errors',er);await b.close()})()
