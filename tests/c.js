const l=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const F={before:l.make(l.load(__dirname+'/before.html').src),now:l.make(l.load().src)};
// what the removal adds: high-pass (2nd difference) of the output, peak around it against the peak of 0.4 s before
const run=(E,s,plate,what,n=3,at=0)=>{const e=new E(48000);Object.assign(e.p,{plate,vol:.3});e.samples.set(1,{data:l.sample,sr:48000});const P=(k,x)=>({active:true,sample:1,src:s,note:57+3*k,hx:x,hy:.5,x,y:.5,ha:0,hm:0,vol:.85,rate:0.01});
 for(let k=0;k<n;k++)e.setPad(k,P(k,.45+.05*k));e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=[];for(let b=0;b<560+at;b++){if(b==375+at)what(e,P);e.process(L,R,128);o.push(...L)}
 const c=(375+at)*128,h=(a,b)=>{let m=0;for(let i=a;i<b;i++)m=Math.max(m,Math.abs(o[i]-2*o[i-1]+o[i-2]));return m};return {x:h(c-10,c+2400)/h(c-19200,c-20),e}};
const worst=(E,s,plate,w)=>Math.max(...[0,3,7,12].map(at=>run(E,s,plate,w,3,at).x));
const kill=e=>e.setPad(1,{active:false}),swap=(e,P)=>{for(let k=0;k<3;k++)e.setPad(k,{active:false});for(let k=0;k<3;k++)e.setPad(k,P(k,.6+.05*k))};
const T=(n,s,w)=>{let dry=0;for(const plate of [0,.5]){const a=worst(F.before,s,plate,w),b=worst(F.now,s,plate,w);if(!plate)dry=b;ok(n+' plate '+plate,b<(plate?Math.max(2.2,1.15*dry):2.2),`before x${a.toFixed(1)} now x${b.toFixed(2)}`)}};
for(const [a,b] of [[1,2],[1,3],[2,1],[0,1],[3,1],[4,1]])T(l.names[a]+' -> '+l.names[b],a,e=>e.setPad(1,{src:b}));
T('Reverse',0,e=>e.setPad(1,{reverse:true}));
T('Reverse, all pads',0,e=>{for(let k=0;k<3;k++)e.setPad(k,{reverse:true})});
T('another sample',0,e=>{e.samples.set(2,{data:l.sample.slice().reverse(),sr:48000});e.setPad(1,{sample:2})});
T('region away from the playhead',0,e=>{const q=e.pads[1],f=q.pos/l.sample.length;e.setPad(1,f<.5?{t0:.7,t1:1}:{t0:0,t1:.3})});
T('whole pad sent again with another source (undo)',1,e=>e.setPad(1,{active:true,src:3,note:64}));
{let q=run(F.now,1,0,e=>{e.setPad(1,{src:3});e.setPad(1,{src:0,vol:.5});e.setPad(1,{note:70})}).e.pads[1];ok('several changes in the fade: the last wins',q.src===0&&q.vol===.5&&q.note===70&&!q.hold&&q.env===1)}
{let q=run(F.now,1,0,e=>{e.setPad(1,{src:3});e.setPad(1,{active:false})}).e.pads[1];ok('removed in the fade',!q.active&&!q.dying&&!q.hold)}
{let e=run(F.now,0,0,e=>{e.gone.push(1);for(let k=0;k<3;k++)e.setPad(k,{sample:null})}).e;ok('deleted sample leaves the memory',!e.samples.has(1)&&!e.gone.length)}
{const e=new F.now(48000);e.setPad(0,{active:true,src:1});e.setPad(0,{src:3});ok('stopped: at once',e.pads[0].src===3&&!e.pads[0].hold)}
