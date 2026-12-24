const l=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);
const run=(E,s,plate,add,stopped)=>{const e=new E(48000);Object.assign(e.p,{plate,vol:.3});e.samples.set(1,{data:l.sample,sr:48000});const P=(k,x,y,src)=>e.setPad(k,{active:true,sample:1,src,note:57+k,hx:x,hy:y,x,y,ha:0,hm:0,vol:.85});
 P(0,.45,.5,1);P(1,.55,.5,1);e.playing=!stopped;const L=new Float32Array(128),R=new Float32Array(128),o=[],pr=[];for(let b=0;b<900;b++){if(b==375&&add)P(2,.5,.48,s);e.process(L,R,128);if(b>=375){o.push(...L);pr.push([e.pads[0].d,e.pads[2].d])}}return {o,pr}};
const F={before:l.make(l.load('/tmp/claude-0/s/383313038043/scratchpad/before.html').src),now:l.make(l.load().src)};
for(const s of [0,1,2,3,4])for(const plate of [0,.5]){const v={};for(const k in F){const a=run(F[k],s,plate,true).o,b=run(F[k],s,plate,false).o,d=a.map((x,i)=>x-b[i]);const lev=(t0,t1)=>l.rms(d.slice(t0*48|0,t1*48|0));v[k]=[lev(0,60)/lev(900,1300),lev(60,150)/lev(900,1300)]}
 const f=x=>x.map(y=>(100*y).toFixed(0)+'%').join(' / ');ok(l.names[s]+' plate '+plate,v.now[0]<.1,`level in 0-60 / 60-150 ms against the settled one: before ${f(v.before)}  now ${f(v.now)}`)}
const A=run(F.before,1,0,true).pr,B=run(F.now,1,0,true).pr;ok('same sizes once grown',Math.abs(A[500][0]-B[500][0])<1e-3&&Math.abs(A[500][1]-B[500][1])<1e-3);
let st=0;B.forEach((q,i)=>{if(i)st=Math.max(st,Math.abs(q[0]-B[i-1][0]),Math.abs(q[1]-B[i-1][1]))});ok('no jump in the circles',st<2,'biggest step '+st.toFixed(2)+' units');
