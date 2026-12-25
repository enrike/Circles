const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x),W=t=>p.waitForTimeout(t),m=p.mouse;
await p.goto('file:///home/user/circles/web/index.html');await W(400);
const o=await p.evaluate(()=>{const r=canvas.getBoundingClientRect();return[r.left,r.top,r.width,r.height]});
const q=(i=0)=>p.evaluate(i=>{const a=pads[i];return{x:a.x,y:a.y,hx:a.hx,hy:a.hy,s:a.selected}},i),at=(x,y)=>[o[0]+x*o[2],o[1]+y*o[3]];
// before the sound starts, under the square: C
let a=await q();await m.move(...at(a.hx,a.hy));await p.keyboard.down('c');await m.down();await m.move(...at(.3,.3),{steps:5});await W(120);await m.up();await p.keyboard.up('c');await W(700);
let z=await q();ok('C + drag takes the circle from under its square',Math.hypot(z.x-.3,z.y-.3)<.01&&z.hx===a.hx&&z.hy===a.hy,z.x.toFixed(3)+' '+z.y.toFixed(3));
ok('the engine is running',await p.evaluate(()=>!!node&&playing));
// moving
await p.evaluate(()=>{padField(pads[0],{hm:60,ha:0});st.settings.speed=2;pushParams()});await W(400);
z=await q();ok('it travels',z.x>.31,z.x.toFixed(3));await m.move(...at(z.x+.004,z.y));await m.down();const h0=await q();await W(500);const h1=await q();ok('held: it waits for the hand',Math.abs(h1.x-h0.x)<.01,(h1.x-h0.x).toFixed(4));
await m.move(...at(.7,.75),{steps:10});await W(150);z=await q();ok('it follows the hand',Math.hypot(z.x-.7,z.y-.75)<.02,z.x.toFixed(3)+' '+z.y.toFixed(3));await p.screenshot({path:process.argv[2]+'/circle-hand.png'});
await W(120);await m.up();await W(500);const l=await q();ok('let go: it goes on from there',l.x>z.x+.02&&Math.abs(l.y-z.y)<.005,l.x.toFixed(3));ok('its pad is selected, no box',l.s&&await p.evaluate(()=>selectedPads().length===1&&!gesture));
// to the edge, frozen
await p.evaluate(()=>setFreeze(true));await W(100);z=await q();await m.move(...at(z.x,z.y));await m.down();await m.move(o[0]+o[2]-1,o[1]+o[3]*.5,{steps:4});await m.move(o[0]+o[2]+60,o[1]+o[3]*.5);await W(200);await W(120);await m.up();await W(200);z=await q();ok('frozen, past the edge: it stays at the edge',z.x>.99,z.x.toFixed(4));
// lock
await p.evaluate(()=>{pads[0].locked=true});await m.move(...at(z.x-.004,z.y));await m.down();await m.move(...at(.5,.8),{steps:3});await W(100);await W(120);await m.up();const k=await q();ok('locked: stays',Math.abs(k.x-z.x)<.001);await p.evaluate(()=>{pads[0].locked=false});
// group
await p.evaluate(()=>{pads.forEach((x,i)=>x.selected=i<2);padField(pads[0],{x:.3,y:.8});padField(pads[1],{x:.4,y:.85})});await W(150);await m.move(...at(.3,.8));await m.down();await m.move(...at(.4,.7),{steps:4});await W(150);await W(120);await m.up();const g0=await q(0),g1=await q(1);ok('selected circles move together',Math.hypot(g0.x-.4,g0.y-.7)<.01&&Math.hypot(g1.x-.5,g1.y-.75)<.01);
// killed while held; square still draggable
await m.move(...at(.4,.7));await m.down();await p.evaluate(()=>killPads([pads[0]]));await m.move(...at(.5,.5));await W(120);await m.up();
a=await q(3);await m.move(...at(a.hx,a.hy));await m.down();await m.move(...at(.8,.2),{steps:4});await W(120);await m.up();await W(100);z=await q(3);ok('squares are dragged as before',Math.hypot(z.hx-.8,z.hy-.2)<.01&&Math.abs(z.x-a.x)<.001);
ok('no errors',!er.length,er);await b.close()})()
