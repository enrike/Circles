const l=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const F={before:l.make(l.load(__dirname+'/before.html').src),now:l.make(l.load().src)};
// what the removal adds: high-pass (2nd difference) of the output, peak around it against the peak of 0.4 s before
const run=(E,s,plate,what,n=3,at=0)=>{const e=new E(48000);Object.assign(e.p,{plate,vol:.3});e.samples.set(1,{data:l.sample,sr:48000});const P=(k,x)=>({active:true,sample:1,src:s,note:57+3*k,hx:x,hy:.5,x,y:.5,ha:0,hm:0,vol:.85,rate:0.01});
 for(let k=0;k<n;k++)e.setPad(k,P(k,.45+.05*k));e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=[];for(let b=0;b<560+at;b++){if(b==375+at)what(e,P);e.process(L,R,128);o.push(...L)}
 const c=(375+at)*128,h=(a,b)=>{let m=0;for(let i=a;i<b;i++)m=Math.max(m,Math.abs(o[i]-2*o[i-1]+o[i-2]));return m};return {x:h(c-10,c+2400)/h(c-19200,c-20),e}};
const worst=(E,s,plate,w)=>Math.max(...[0,3,7,12].map(at=>run(E,s,plate,w,3,at).x));
const kill=e=>e.setPad(1,{active:false}),swap=(e,P)=>{for(let k=0;k<3;k++)e.setPad(k,{active:false});for(let k=0;k<3;k++)e.setPad(k,P(k,.6+.05*k))};
for(const s of [0,1,2,3,4])for(const plate of [0,.5]){const a=worst(F.before,s,plate,kill),b=worst(F.now,s,plate,kill);ok('kill '+l.names[s]+' plate '+plate,b<1.6,`click before x${a.toFixed(1)} now x${b.toFixed(2)}`)}
for(const s of [0,1]){const a=worst(F.before,s,0,swap),b=worst(F.now,s,0,swap);ok('new session while playing '+l.names[s],b<1.6,`before x${a.toFixed(1)} now x${b.toFixed(2)}`)}
{const e=run(F.now,1,0,kill).e;ok('slot free after the fade',!e.pads[1].dying&&e.pads[1].pg===0&&!e.pads[1].active);}
{const e=run(F.now,1,0,swap).e;ok('new pads in the same slots',e.pads.slice(0,3).every((p,k)=>p.active&&!p.dying&&!p.next&&Math.abs(p.x-(.6+.05*k))<1e-6&&p.pg>.1));}
{const e=run(F.now,1,0,(e,P)=>{e.setPad(1,{active:false});e.setPad(1,P(1,.7));e.setPad(1,{x:.75});e.setPad(1,{active:false})}).e;ok('added and removed during the fade: nothing left',!e.pads[1].active&&!e.pads[1].next);}
{const e=run(F.now,1,0,(e,P)=>{e.setPad(1,{active:false});e.setPad(1,P(1,.7));e.setPad(1,{x:.75,note:70})}).e;ok('changes during the fade are kept',e.pads[1].x===.75&&e.pads[1].note===70);}
{const e=run(F.now,0,0,e=>{e.setPad(1,{active:false});e.samples.delete(1)}).e;ok('its sample deleted during the fade: ends',!e.pads[1].dying);}
{const e=new F.now(48000);e.setPad(0,{active:true,src:1});e.setPad(0,{active:false});ok('stopped: at once',!e.pads[0].dying&&!e.pads[0].active);}
