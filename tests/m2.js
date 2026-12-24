const fs=require('fs');const h=fs.readFileSync('/home/user/circles/web/index.html','utf8');
const g=id=>h.match(new RegExp('<script[^>]*id="'+id+'"[^>]*>([\\s\\S]*?)</script>'))[1];
let src=g('pitchgrid')+g('worklet');
// linear tap: same engine, tanh replaced by identity in Engine.process only
const mk=(out,pl)=>{const a=src.indexOf('class Plate'),b=src.indexOf('class Engine'),c=src.indexOf('class Sampler');const f=(t,on)=>on?t:t.replace(/Math\.tanh/g,'(x=>x)');
 return new Function('sampleRate','AudioWorkletProcessor','registerProcessor',src.slice(0,a)+f(src.slice(a,b),pl)+f(src.slice(b,c),out)+src.slice(c)+';return Engine;')(48000,class{},()=>{})};
const notes=JSON.parse('['+h.match(/START_NOTES = \[([^\]]*)/)[1]+']');
const names=['Sample','Lines','Spectral','Breath','Pluck'];
function run(C,{src,n,plate,move,tr}){const e=new C(48000);Object.assign(e.p,{plate,plateSize:.5,plateRing:.5,vol:.8});
 const d=new Float32Array(96000).map((_,i)=>{let v=0;[110,165,220,275.5,330].forEach((f,k)=>v+=Math.sin(2*Math.PI*f*i/48000+k)/(k+1.5));return v});let pk=0;for(const v of d)pk=Math.max(pk,Math.abs(v));for(let i=0;i<d.length;i++)d[i]*=.8/pk;e.samples.set(1,{data:d,sr:48000});
 for(let k=0;k<n;k++){const W=800,c=k%4,r=k/4|0,x=.5+(c-1.5)*32/W,y=.5+(r-.5)*32/600;e.setPad(k,{active:true,sample:1,src,note:notes[k%8]+(tr||0),hx:x,hy:y,x,y,vol:Math.pow(10,-1.4/20),ha:Math.atan2(y-.5,x-.5),hm:move?25:0})}
 e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=[];for(let b=0;b<1900;b++){e.process(L,R,128);if(b>300)o.push(...L)}return o}

const W=4800,plate=+process.argv[2];
// residue left after the best linear fit, in the worst 100 ms
function dist(a,t){let w=0,all=[];for(let o=0;o+W<=a.length;o+=W){let sa=0,at=0,st=0;for(let i=o;i<o+W;i++){sa+=a[i]*a[i];at+=a[i]*t[i];st+=t[i]*t[i]}if(st/W<1e-5)continue;const c=at/sa;let r=0;for(let i=o;i<o+W;i++)r+=(t[i]-c*a[i])**2;const d=100*Math.sqrt(r/st);all.push(d);w=Math.max(w,d)}all.sort((x,y)=>x-y);return [all[all.length>>1]||0,w].map(x=>x.toFixed(1).padStart(5)).join(' / ')}
const A=mk(false,false),P=mk(false,true),F=mk(true,true);
// candidate: linked look-ahead limiter in place of tanh (peak -1 dBFS, 3 ms, release 150 ms)
function lim(x){const L=144,T=.89,rel=Math.exp(-1/(.15*48000)),o=new Float32Array(x.length);let g=1,sm=1;const need=x.map(v=>Math.min(1,T/Math.max(1e-9,Math.abs(v))));
 const q=[];const mn=new Float32Array(x.length);for(let i=0;i<x.length;i++){while(q.length&&need[q[q.length-1]]>=need[i])q.pop();q.push(i);if(q[0]<=i-L)q.shift();const m=need[q[0]];g=m<g?m:1-(1-g)*rel>m?m:1-(1-g)*rel;mn[i]=g}
 let sum=0;for(let i=0;i<x.length;i++){sum+=mn[i]-(i>=L?mn[i-L]:1);const gg=1+sum/L; if(i>=L-1)o[i-L+1]=x[i-L+1]*gg}return o}
console.log('plate',plate,'| median / worst 100 ms, % : plate limiter | output tanh | both | limiter instead of tanh');
for(let s=0;s<5;s++)for(const n of [4,8])for(const move of [0,1]){const c={src:s,n,plate,move};const p=run(P,c),f=run(F,c);
 const a=plate?run(A,c):p;console.log(' ',['Sample','Lines','Spectral','Breath','Pluck'][s].padEnd(8),n,move?'moving':'still ',dist(a,p),'|',dist(p,f),'|',dist(a,f),'|',dist(p,lim(p)))}
if(plate){let w=[];for(let tr=-6;tr<=6;tr++){const c={src:1,n:8,plate,move:0,tr};w.push(tr+':'+dist(run(A,c),run(P,c)).trim())}console.log('  Lines, 8 still, Note shifted, plate limiter only:',w.join('  '))}
