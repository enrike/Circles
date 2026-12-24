const {chromium}=require('playwright'),fs=require('fs');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1440,height:1000},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(400);
const src=fs.readFileSync(process.argv[2]+'/shot.js','utf8');await p.evaluate(src.match(/p\.evaluate\((\(\)=>\{const P[\s\S]*?refreshPanel\(\)\})\)/)[1].replace(/^\(\)=>/,'()=>')+'').catch(e=>er.push(''+e));
await p.evaluate('('+src.match(/p\.evaluate\((\(\)=>\{const P[\s\S]*?refreshPanel\(\)\})\)/)[1]+')()');
await p.evaluate(()=>{pads.forEach((q,i)=>q.selected=i==2||i==3);refreshPanel();setPlaying(true)});await p.waitForTimeout(2500);
const blue=()=>p.evaluate(()=>{draw();const c=ctx.canvas,k=c.width/view.w;return pads.map(q=>{let n=0;for(let a=0;a<48;a++){const x=(q.x*view.w+10*Math.cos(a*Math.PI/24))*k,y=(q.y*view.h+10*Math.sin(a*Math.PI/24))*k,d=ctx.getImageData(x|0,y|0,1,1).data;if(Math.abs(d[0]-37)<45&&Math.abs(d[1]-99)<45&&Math.abs(d[2]-235)<45)n++}return n})});
const n=await blue();ok('ring on the two selected circles',n[2]>30&&n[3]>30,n);ok('not on the others',n.every((v,i)=>i==2||i==3||v<16));
const r=await p.evaluate(()=>{const r=ctx.canvas.getBoundingClientRect();return{x:r.x,y:r.y,w:view.w,h:view.h}});
await p.screenshot({path:process.argv[2]+'/se.png',clip:{x:r.x+.36*r.w,y:r.y+.18*r.h,width:.54*r.w,height:.42*r.h}});
await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel()});ok('none selected: no ring',(await blue()).every(v=>v<16));ok('no errors',!er.length,er);await b.close()})()
