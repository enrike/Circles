const l=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const F={before:l.make(l.load(__dirname+'/before.html').src),now:l.make(l.load().src)};
// what the removal adds: high-pass (2nd difference) of the output, peak around it against the peak of 0.4 s before
const run=(E,s,plate,what,n=3,at=0)=>{const e=new E(48000);Object.assign(e.p,{plate,vol:.3});e.samples.set(1,{data:l.sample,sr:48000});const P=(k,x)=>({active:true,sample:1,src:s,note:57+3*k,hx:x,hy:.5,x,y:.5,ha:0,hm:0,vol:.85,rate:0.01});
 for(let k=0;k<n;k++)e.setPad(k,P(k,.45+.05*k));e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=[];for(let b=0;b<560+at;b++){if(b==375+at)what(e,P);e.process(L,R,128);o.push(...L)}
 const c=(375+at)*128,h=(a,b)=>{let m=0;for(let i=a;i<b;i++)m=Math.max(m,Math.abs(o[i]-2*o[i-1]+o[i-2]));return m};return {x:h(c-10,c+2400)/h(c-19200,c-20),e}};
const worst=(E,s,plate,w)=>Math.max(...[0,3,7,12].map(at=>run(E,s,plate,w,3,at).x));
const kill=e=>e.setPad(1,{active:false}),swap=(e,P)=>{for(let k=0;k<3;k++)e.setPad(k,{active:false});for(let k=0;k<3;k++)e.setPad(k,P(k,.6+.05*k))};
for(const [a,b] of [[1,3],[1,4],[0,1],[3,1]])console.log('source',l.names[a],'->',l.names[b],'x'+worst(F.now,a,0,e=>e.setPad(1,{src:b})).toFixed(1));
console.log('reverse a sample x'+worst(F.now,0,0,e=>e.setPad(1,{reverse:true})).toFixed(1));
console.log('mute x'+worst(F.now,0,0,e=>e.setPad(1,{muted:true})).toFixed(1));
