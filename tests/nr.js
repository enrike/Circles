// the ring of a circle that changes note: when it comes and when it does not
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1280,height:950},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));await p.goto('file:///home/user/circles/web/index.html');const W=t=>p.waitForTimeout(t),ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);await W(300);
await p.evaluate(()=>{window.N=0;window.B=0;const f=showNote;let on={};showNote=(q,blow)=>{const t=q.turn||0;f(q,blow);if((q.turn||0)>t){N++;if(blow)B++;}}});
const set=(grid,src,x={})=>p.evaluate(([g,s,x])=>{st.solo=false;st.anim=x.anim!==false;st.settings.grid=g;st.settings.speed=x.speed??2;st.settings.reach=400;post({type:'params',p:st.settings});pads.forEach((q,i)=>{q.selected=false;padField(q,{src:s,muted:!!x.muted,ha:Math.PI/2*(i%2?1:-1),hm:x.hm??60,rate:4})});refreshPanel()},[grid,src,x]);
const count=async()=>{await W(700);await p.evaluate(()=>{N=B=0});await W(2200);return p.evaluate(()=>[N,B])};
const G=await p.evaluate(()=>({s:GRID_SCALE,h:GRID_HARMONIC,c:GRID_CENTS,o:GRID_OFF}));
await set(G.s,1);await p.click('#play');let n=await count();ok('Scale: rings',n[0]>3,n[0]);
await set(G.h,1);n=await count();ok('Harmonic: rings',n[0]>2,n[0]);
await set(G.o,1);n=await count();ok('Off: none',n[0]===0,n[0]);
await set(G.c,1);n=await count();ok('Cents: none',n[0]===0,n[0]);
await set(G.s,1,{muted:true});n=await count();ok('muted: none',n[0]===0,n[0]);
await set(G.s,1,{anim:false});n=await count();ok('Pad animation off: none',n[0]===0,n[0]);
await set(G.s,1,{hm:0});n=await count();ok('still circles: none',n[0]===0,n[0]);
await set(G.s,4);n=await count();ok('Pluck: with the blow',n[0]>0&&n[0]===n[1],n.join(' '));
await set(G.s,1);await p.evaluate(()=>{window.shot=0});for(let i=0;i<400;i++){if(await p.evaluate(()=>pads.filter(q=>q.turn>.35&&q.turn<.8).length>=2))break;await W(8)}await p.evaluate(()=>{pads.forEach(q=>{q.turn=q.turn||0})});await p.screenshot({path:'note.png'});
ok('no errors',!er.length,er[0]||'');await b.close()})()
