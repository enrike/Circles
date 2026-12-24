const {chromium}=require('playwright');(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']}),p=await b.newPage();await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(300);
await p.evaluate(()=>{while(pads.length>2)killPads([pads[2]]);pushParams()});await p.click('#play');await p.waitForTimeout(600);
const run=(decay,attack,blows)=>p.evaluate(async([decay,attack,blows])=>{
 const [a,c]=pads,place=(q,x)=>padField(q,{src:5,decay,attack,blows,sync:0,hm:0,hx:x,hy:.5,x,y:.5});
 place(a,.1);place(c,.9);const W=t=>new Promise(r=>setTimeout(r,t));await W(200);
 for(let i=0;i<150&&a.pg>.002;i++)await W(100);
 padField(a,{x:.5});padField(c,{x:.55});await W(400);const n0=a.starts,d0=a.d;
 padField(a,{x:.1});padField(c,{x:.9});await W(120);const n1=a.starts,t=performance.now();let peak=0,at=0,last=0,wrong=0,m=n1;
 while(performance.now()-t<9000){await W(25);const e=(performance.now()-t)/1000;if(a.pg>peak){peak=a.pg;at=e}if(a.pg>.002)last=e;if(a.starts!==m){m=a.starts;wrong++}}
 return{decay,attack,blows,circleTogether:+d0.toFixed(0),circleApart:+a.d.toFixed(1),blowsApart:wrong,loudestAfter:+at.toFixed(2),peak:+peak.toFixed(2),soundsAfter:+last.toFixed(2)}},[decay,attack,blows]);
for(const x of[[.5,0,0],[.5,1,0],[1,0,0],[.5,0,4]])console.log(JSON.stringify(await run(...x)));await b.close()})()
