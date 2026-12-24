const {chromium}=require('playwright');(async()=>{const O=process.argv[2],b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']}),p=await b.newPage({viewport:{width:1280,height:800},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t);
await p.goto('file:///home/user/circles/web/index.html');await W(300);
// 0,1 Klang  2,3 Pluck  4,5 Lines: each couple meets and parts
await p.evaluate(()=>{setGuides(false);while(pads.length>6)killPads([pads[6]]);pads.forEach((q,i)=>{q.selected=false;padField(q,{src:i<2?5:i<4?4:1,decay:.8,ringTime:.9,blows:0,rate:0,hm:0,hx:.1+.15*i,hy:.12,x:.1+.16*i,y:i%2?.8:.45})});
 window.rings=()=>{const l=[],o=ctx.arc,d=ctx.stroke;let c;ctx.arc=function(x,y,r,...a){c=[x,y,r];return o.call(this,x,y,r,...a)};const f=ctx.fill;ctx.fill=function(...a){c=null;return f.apply(this,a)};ctx.stroke=function(...a){if(c&&!a.length&&this.lineWidth===1&&c[2]>=11){const q=pads.findIndex(q=>Math.hypot(q.x*view.w-c[0],q.y*view.h-c[1])<.01);if(q>=0)l.push([q,+c[2].toFixed(1),+(pads[q].d/2*view.h/UNITS_H).toFixed(1)])}c=null;return d.apply(this,a)};draw();delete ctx.arc;delete ctx.stroke;delete ctx.fill;return l}});
await p.click('#play');await W(4000);
ok('no ring in silence',await p.evaluate(()=>pads.every(q=>q.pg<.002)&&rings().length==0),JSON.stringify(await p.evaluate(()=>[rings(),pads.map(q=>+q.pg.toFixed(4))])));
await p.evaluate(()=>{[[0,.25],[1,.3],[2,.5],[3,.55],[4,.78],[5,.83]].forEach(([i,x])=>padField(pads[i],{x,y:.45}))});await W(350);
await p.evaluate(()=>{pads.forEach((q,i)=>padField(q,{x:.1+.16*i,y:i%2?.8:.45}))});await W(200);
const a=await p.evaluate(()=>rings());await p.screenshot({path:O+'/ar.png'});await W(1200);const c=await p.evaluate(()=>rings());
ok('rings on the four struck pads only',a.map(x=>x[0]).join()=='0,1,2,3',JSON.stringify(a));ok('always wider than the circle',a.every(x=>x[1]>x[2]));
ok('they shrink',c.length&&c.every(x=>x[1]<=a.find(y=>y[0]==x[0])[1])&&c[0][1]<a[0][1],JSON.stringify(c));
await p.evaluate(()=>padField(pads[0],{muted:true}));await W(500);ok('Mute takes it away',!(await p.evaluate(()=>rings())).some(x=>x[0]==0));
await p.waitForFunction(()=>pads.every(q=>q.pg<.002),null,{timeout:15000});ok('gone with the sound',(await p.evaluate(()=>rings())).length==0);
ok('no errors',!er.length,er);await b.close()})()
