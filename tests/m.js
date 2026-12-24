const fs=require('fs');const h=fs.readFileSync('/home/user/circles/web/index.html','utf8');
const g=id=>h.match(new RegExp('<script[^>]*id="'+id+'"[^>]*>([\\s\\S]*?)</script>'))[1];
let src=g('pitchgrid')+g('worklet');
// linear tap: same engine, tanh replaced by identity in Engine.process only
const mk=(lin)=>{let s=src;if(lin){const a=s.indexOf('class Engine'),b=s.indexOf('class Sampler');s=s.slice(0,a)+s.slice(a,b).replace(/Math\.tanh/g,'(x=>x)')+s.slice(b)}
 return new Function('sampleRate','AudioWorkletProcessor','registerProcessor',s+';return Engine;')(48000,class{},()=>{})};
const E=mk(false),EL=mk(true),notes=JSON.parse('['+h.match(/START_NOTES = \[([^\]]*)/)[1]+']');
const names=['Sample','Lines','Spectral','Breath','Pluck'];
function run(C,{src,n,plate,move}){const e=new C(48000);Object.assign(e.p,{plate,plateSize:.5,plateRing:.5,vol:.8});
 const d=new Float32Array(96000).map((_,i)=>{let v=0;[110,165,220,275.5,330].forEach((f,k)=>v+=Math.sin(2*Math.PI*f*i/48000+k)/(k+1.5));return v});let pk=0;for(const v of d)pk=Math.max(pk,Math.abs(v));for(let i=0;i<d.length;i++)d[i]*=.8/pk;e.samples.set(1,{data:d,sr:48000});
 for(let k=0;k<n;k++){const W=800,c=k%4,r=k/4|0,x=.5+(c-1.5)*32/W,y=.5+(r-.5)*32/600;e.setPad(k,{active:true,sample:1,src,note:notes[k%8],hx:x,hy:y,x,y,vol:Math.pow(10,-1.4/20)})}
 e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=[];for(let b=0;b<3750;b++){e.process(L,R,128);if(b>400)o.push(...L)}return o}
const db=x=>(20*Math.log10(x)).toFixed(1);
for(const plate of [0,.5,1])for(let s=0;s<5;s++)for(const n of [2,4,8,16]){
 const seed=Math.random;const a=run(EL,{src:s,n,plate}),t=a.map(Math.tanh);
 let p=0,over=0,sa=0,st=0,at=0;for(let i=0;i<a.length;i++){const v=Math.abs(a[i]);p=Math.max(p,v);if(v>.5)over++;sa+=a[i]*a[i];st+=t[i]*t[i];at+=a[i]*t[i]}
 const c=at/sa;let r=0;for(let i=0;i<a.length;i++)r+=(t[i]-c*a[i])**2;
 console.log('plate',plate,names[s].padEnd(8),'pads',String(n).padStart(2),'peak in',db(p),'dB  dist',(100*Math.sqrt(r/st)).toFixed(1)+'%')}
