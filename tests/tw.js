// throwing circles, and catching the fast ones
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950}}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t),m=p.mouse;
await p.goto('file:///home/user/circles/web/index.html');await W(300);await p.click('#play');
const o=await p.evaluate(()=>{const r=canvas.getBoundingClientRect();return[r.left,r.top,r.width,r.height]}),at=(x,y)=>[o[0]+x*o[2],o[1]+y*o[3]];
const q=(i=0)=>p.evaluate(i=>{const a=pads[i];return{x:a.x,y:a.y,ha:a.ha,hm:a.hm}},i);
const reset=async(f={})=>{await W(200);return p.evaluate(f=>{pads.forEach((a,i)=>{a.selected=false;a.locked=false;padField(a,{hx:.05+.04*i,hy:.05,x:.9,y:.05+.1*i,ha:0,hm:0})});padField(pads[0],{x:.3,y:.6,...f});refreshPanel()},f)};
// a real hand: many small moves over ms milliseconds
const hand=async(x0,y0,x1,y1,ms,stop=0)=>{await m.move(...at(x0,y0));await m.down();const n=Math.max(4,ms/12|0),t=Date.now();for(let i=1;i<=n;i++){await m.move(...at(x0+(x1-x0)*i/n,y0+(y1-y0)*i/n));const w=t+ms*i/n-Date.now();if(w>0)await W(w)}if(stop)await W(stop);await m.up()};
await reset();await W(150);await hand(.3,.6,.6,.6,250);let a=await q();await W(600);let z=await q();ok('thrown to the right: it goes on that way',Math.abs(a.ha)<.1&&a.hm>10&&z.x>a.x+.01&&Math.abs(z.y-a.y)<.01,`hm ${a.hm.toFixed(0)} x ${a.x.toFixed(3)} -> ${z.x.toFixed(3)}`);
await reset();await W(150);await hand(.3,.6,.5,.3,1500);const slow=(await q());await reset();await W(150);await hand(.3,.6,.5,.3,300);const fast=await q();ok('a faster hand, a faster circle',fast.hm>slow.hm*2&&slow.hm>2,`${slow.hm.toFixed(0)} ${fast.hm.toFixed(0)}`);ok('up and to the right',fast.ha<-.6&&fast.ha>-1.2,fast.ha.toFixed(2));
await reset();await W(150);await hand(.3,.6,.9,.6,60);a=await q();ok('very fast: the longest handle, no more',a.hm===80,a.hm);
await reset({ha:2,hm:33});await W(150);a=await q();await hand(a.x,a.y,.6,.6,250,250);a=await q();ok('stopped before letting go: as it was',a.ha===2&&a.hm===33);
await reset({ha:2,hm:33});await W(150);a=await q();await m.move(...at(a.x,a.y));await m.down();await m.up();a=await q();ok('only a click: as it was',a.ha===2&&a.hm===33);
await reset({ha:2,hm:33});await W(150);a=await q();await m.move(...at(a.x,a.y));await m.down();await m.move(...at(.5,.6),{steps:5});await p.evaluate(()=>window.dispatchEvent(new Event('blur')));await m.up();a=await q();ok('cut from outside: no throw',a.ha===2&&a.hm===33);
await reset();await p.evaluate(()=>{padField(pads[1],{x:.35,y:.7});pads[0].selected=pads[1].selected=true;refreshPanel()});await W(150);await hand(.3,.6,.5,.6,250);a=await q(0);z=await q(1);ok('the selected ones, together',a.hm>8&&a.hm===z.hm&&a.ha===z.ha&&(await q(2)).hm===0,a.hm.toFixed(1)+' '+z.hm.toFixed(1)+' angle '+a.ha.toFixed(2)+' '+z.ha.toFixed(2)+' third '+(await q(2)).hm);
await reset();await p.evaluate(()=>{pads[0].locked=true});await W(150);await hand(.3,.6,.5,.6,250);ok('locked: nothing',(await q()).hm===0);
// bounce: a new throw starts with its own heading
await reset({x:.97,ha:0,hm:80});await p.evaluate(()=>{setBounce(true);st.settings.speed=3;pushParams()});await W(500);a=await q();await hand(a.x,a.y,a.x,a.y-.4,250);const t0=await q();await W(400);z=await q();ok('after a bounce, it goes where it is thrown',z.y<t0.y-.01&&Math.abs(z.x-t0.x)<.06,`${t0.y.toFixed(3)} -> ${z.y.toFixed(3)}`);
// catching
const got=async(f,dx)=>{await reset(f);await p.evaluate(()=>{setFreeze(false)});await W(60);return p.evaluate(dx=>{const [x,y]=circlePx(pads[0]);return !!hitCircle(x+dx,y)},dx)};
if(await p.evaluate(()=>typeof CIRCLE_K!='undefined')){ok('still: 16 px',await got({},15)&&!await got({},18));ok('fast: easier to catch',await got({hm:80,ha:0},36)&&!await got({hm:80,ha:0},44));ok('in between',await got({hm:20,ha:0},24)&&!await got({hm:20,ha:0},36))
 await reset({x:.2,ha:0,hm:80});await W(200);await p.evaluate(()=>setFreeze(true));ok('frozen: 16 px',await p.evaluate(()=>{const [x,y]=circlePx(pads[0]);return !hitCircle(x+20,y)}));await p.evaluate(()=>setFreeze(false));
 a=await q();await m.move(...at(a.x,a.y));await m.move(o[0]+a.x*o[2]+25,o[1]+a.y*o[3]);await m.down();const u=await q();await W(200);z=await q();ok('caught: it does not jump to the hand',Math.abs(z.x-u.x)*o[2]<8,((z.x-u.x)*o[2]).toFixed(1)+' px');await m.up()}
ok('no errors',!er.length,er);await b.close()})()
