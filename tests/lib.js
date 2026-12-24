const fs=require('fs');
exports.load=(file='/home/user/circles/web/index.html')=>{const h=fs.readFileSync(file,'utf8');const g=id=>h.match(new RegExp('<script[^>]*id="'+id+'"[^>]*>([\\s\\S]*?)</script>'))[1];
 return {src:g('pitchgrid')+g('worklet'),notes:JSON.parse('['+h.match(/START_NOTES = \[([^\]]*)/)[1]+']')}};
exports.make=(src,sr=48000)=>new Function('sampleRate','AudioWorkletProcessor','registerProcessor',src+';return Engine;')(sr,class{},()=>{});
exports.sample=(()=>{const d=new Float32Array(96000).map((_,i)=>{let v=0;[110,165,220,275.5,330].forEach((f,k)=>v+=Math.sin(2*Math.PI*f*i/48000+k)/(k+1.5));return v});let p=0;for(const v of d)p=Math.max(p,Math.abs(v));return d.map(v=>v*.8/p)})();
exports.run=(E,notes,{s,n=8,plate=.5,move=0,blocks=1125,skip=150,sr=48000,vol=.8,tr=0,each})=>{const e=new E(sr);Object.assign(e.p,{plate,plateSize:.5,plateRing:.5,vol});e.samples.set(1,{data:exports.sample,sr:48000});
 for(let k=0;k<n;k++){const c=k%4,r=(k/4|0)%4,x=.5+(c-1.5)*32/800,y=.5+(r-.5)*32/600;e.setPad(k,{active:true,sample:1,src:s,note:notes[k%8]+tr,hx:x,hy:y,x,y,vol:Math.pow(10,-1.4/20),ha:Math.atan2(y-.5,x-.5),hm:move?25:0})}
 // the noise and plucks must be the same in every run
 e.playing=true;const L=new Float32Array(128),R=new Float32Array(128),o=new Float32Array((blocks-skip)*128),q=new Float32Array(o.length);for(let b=0;b<blocks;b++){if(each)each(e,b);e.process(L,R,128);if(b>=skip){o.set(L,(b-skip)*128);q.set(R,(b-skip)*128)}}return [o,q]};
exports.dist=(a,t,W=4800)=>{let w=0,all=[];for(let o=0;o+W<=a.length;o+=W){let sa=0,at=0,st=0;for(let i=o;i<o+W;i++){sa+=a[i]*a[i];at+=a[i]*t[i];st+=t[i]*t[i]}if(st/W<1e-6)continue;const c=at/sa;let r=0;for(let i=o;i<o+W;i++)r+=(t[i]-c*a[i])**2;all.push(100*Math.sqrt(r/st))}all.sort((x,y)=>x-y);return [all[all.length>>1]||0,all[all.length-1]||0]};
exports.db=x=>(20*Math.log10(Math.max(1e-9,x))).toFixed(1);
exports.peak=o=>o.reduce((m,v)=>Math.max(m,Math.abs(v)),0);exports.rms=o=>Math.sqrt(o.reduce((m,v)=>m+v*v,0)/o.length);
exports.names=['Sample','Lines','Spectral','Breath','Pluck'];
