const l=require('./lib.js'),{src,notes}=l.load();const E=l.make(src);
// 8 pads playing, still; at 2 s a 9th is born near the centre. Attack: energy above ~2 kHz (2nd difference) against the steady state
function go({s,plate,how}){const e=new E(48000);Object.assign(e.p,{plate,vol:.8});e.samples.set(1,{data:l.sample,sr:48000});
 const pos=k=>[.5+((k%4)-1.5)*32/800,.5+((k/4|0)-.5)*32/600],vol=Math.pow(10,-1.4/20);
 const add=(k,x,y,o={})=>e.setPad(k,{active:true,sample:1,src:s,note:notes[k%8],hx:x,hy:y,x,y,ha:0,hm:0,vol,...o});
 const n0=how=='far'?2:8;for(let k=0;k<n0;k++){const [x,y]=pos(k);add(k,x,y)}e.playing=true;
 const L=new Float32Array(128),R=new Float32Array(128),o=[];const B=750;
 for(let b=0;b<1500;b++){if(b==B){if(how=='silent')add(8,.5,.5,{vol:0});else if(how=='kill')e.setPad(3,{active:false});else if(how!='none')add(8,.52,.48,{note:57})}e.process(L,R,128);for(const v of L)o.push(v)}
 const w=480,hf=[],lv=[];for(let i=2;i+w<o.length;i+=w){let h=0,a=0;for(let j=i;j<i+w;j++){h+=(o[j]-2*o[j-1]+o[j-2])**2;a+=o[j]**2}hf.push(Math.sqrt(h/w));lv.push(Math.sqrt(a/w))}
 const c=B*128/w|0,m=(a,x,y)=>Math.max(...a.slice(x,y)),med=a=>[...a].sort((x,y)=>x-y)[a.length>>1];
 return `hf burst x${(m(hf,c-1,c+12)/Math.max(med(hf.slice(c-60,c-2)),med(hf.slice(-60)))).toFixed(1)}  level ${l.db(med(lv.slice(c-60,c-2)))} -> peak ${l.db(m(lv,c-1,c+15))} -> ${l.db(med(lv.slice(-60)))}`}
module.exports={go};
if(require.main===module)for(const s of [1,0,2,4])for(const plate of [0,.5])for(const how of ['none','new','silent','far','kill'])console.log(l.names[s].padEnd(8),'plate',plate,how.padEnd(7),go({s,plate,how}))
