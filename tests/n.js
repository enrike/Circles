const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950}}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(500);
await p.click('#play');await p.waitForFunction(()=>pads[0].pg>0);await p.waitForTimeout(150);const a=await p.evaluate(()=>pads.map(q=>Math.round(q.d)));console.log(Math.min(...a)>100?'[ok]':'[FAIL]','first Play at full size at once',a.join(' '));
await p.click('#newBtn');const t=[];for(let i=0;i<7;i++){t.push(await p.evaluate(()=>Math.round(pads[8].d)));await p.waitForTimeout(170)}console.log(t[0]<40&&t[6]>150&&t.every((v,i)=>!i||v>=t[i-1])?'[ok]':'[FAIL]','New Pad grows',t.join(' '));
console.log(er.length?'[FAIL]':'[ok]','no errors',er);await b.close()})()
