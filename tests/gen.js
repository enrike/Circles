// writes specs -> presets/*.json in the app's session format is done by the page (mk.js); here: the specs and an offline render
const D=Math.PI/180;const A=(s,...p)=>({s,p});const B={bounce:true};
const base={speed:1,reach:200,pitchMin:-12,pitchMax:12,grid:2,scale:6,plate:.5,plateSize:.5,plateRing:.5};
const P=(src,note,hx,hy,x,y,deg,hm,volDb,o={})=>({src,note,hx,hy,x,y,ha:deg*D,hm,volDb,...o});
const L=1,S=2,H=3,K=4,G=5;
exports.specs={
'1 Calm':{bounce:true,vol:.8,settings:{...base,speed:.8,reach:225,plate:.35,plateSize:.75,plateRing:.75},pads:[
 P(L,45,.18,.70,.40,.62,-25,45,0,{tone:.1,glide:.8}),
 P(L,57,.78,.30,.62,.42,150,38,-3,{tone:.05,glide:.85,detune:6}),
 P(H,57,.50,.14,.55,.28,65,42,-5,{bands:1,shimmer:.3}),
 P(S,45,.32,.36,.34,.45,20,34,-4,{bands:2,shimmer:.15}),
 P(G,45,.66,.76,.52,.70,-110,60,0,{partials:6,harmonic:.3,decay:.9,attack:.3}),
 P(G,57,.86,.58,.70,.60,195,72,-2,{partials:5,harmonic:.6,decay:.95,attack:.1})]},
'2 Rhythm':{bounce:true,vol:.8,settings:{...base,speed:.5,reach:460,pitchMin:-5,pitchMax:7,plate:.4,plateSize:.4,plateRing:.25},pads:[
 P(K,33,.30,.74,.44,.52,15,36,0,{ringTime:.35,bright:.4,rate:2,sync:1}),
 P(G,33,.52,.86,.50,.60,-80,24,-1.4,{partials:4,decay:.3,blows:1,sync:1}),
 P(K,45,.70,.66,.56,.45,200,48,-4,{ringTime:.3,bright:.75,rate:4,sync:1}),
 P(G,81,.84,.26,.66,.34,120,42,-10,{partials:12,decay:.12,blows:4,sync:1}),
 P(G,69,.62,.16,.48,.36,60,54,-7,{partials:6,harmonic:1,decay:.3,blows:3,sync:1}),
 P(K,57,.16,.30,.36,.40,-20,50,-5,{ringTime:.45,bright:.55,rate:1.5,sync:1}),
 P(G,57,.36,.18,.40,.62,-60,40,-6,{partials:9,decay:.2,blows:.5,sync:1})]},
'3 Melody':{bounce:true,vol:.8,settings:{...base,scale:5,speed:2.2,reach:260,plate:.3,plateSize:.35,plateRing:.5},pads:[
 P(K,60,.42,.86,.44,.70,-90,72,-1.4,{ringTime:.5,bright:.6,rate:3,sync:1}),
 P(K,60,.56,.12,.54,.25,90,54,-3,{ringTime:.55,bright:.45,rate:3,sync:1}),
 P(K,72,.72,.80,.62,.60,-90,80,-5,{ringTime:.4,bright:.7,rate:1.5,sync:1}),
 P(G,60,.24,.26,.36,.40,90,34,-4,{partials:6,harmonic:1,decay:.6,blows:.75,sync:1}),
 P(L,48,.14,.62,.48,.50,-90,22,-6,{tone:.2,glide:.25}),
 P(L,60,.88,.40,.68,.35,90,16,-9,{tone:.08,glide:.3})]},
};
{let z=11;const R=()=>(z=(z*16807)%2147483647)/2147483647,p=[],src=[L,S,H,K,G,G];
 for(let i=0;i<18;i++){const s=src[i%6],q=P(s,[24,36,45,57,69,81][Math.floor(R()*6)],+(0.06+R()*.88).toFixed(3),+(.07+R()*.86).toFixed(3),+R().toFixed(3),+R().toFixed(3),Math.round(R()*360),Math.round(25+R()*55),s<4?-18:-14,{detune:Math.round(30+R()*70)});
  Object.assign(q,s===L?{tone:.8+R()*.2,glide:R()}:s===S||s===H?{bands:Math.floor(R()*3),shimmer:.6+R()*.4}:s===K?{ringTime:R()*.8,bright:.7+R()*.3,rate:+(2+R()*10).toFixed(2)}:{partials:12,harmonic:R(),decay:.2+R()*.7,attack:R()*.4,blows:R()>.4?+(1+R()*11).toFixed(2):0});p.push(q)}
 exports.specs['4 Extreme']={bounce:false,vol:.8,settings:{...base,grid:0,speed:2.8,reach:170,pitchMin:-30,pitchMax:30,plate:.85,plateSize:.85,plateRing:.85},pads:p};}
const lib=require('./lib.js');
exports.render=(sp,secs=60,aspect=1.14)=>{const sr=48000,E=lib.make(lib.load().src,sr),e=new E(sr),{...s}=sp.settings;Object.assign(e.p,s,{vol:sp.vol,centsStep:10});e.aspect=aspect;e.bounce=sp.bounce;
 sp.pads.forEach((q,k)=>e.setPad(k,{active:true,...q,vol:Math.pow(10,q.volDb/20)}));e.playing=true;const n=Math.floor(secs*375),l=new Float32Array(128),r=new Float32Array(128);let pk=0;const sec=[],on=sp.pads.map(()=>0),w=[];let a=0;const o=new Float32Array(n*256);
 for(let b=0;b<n;b++){e.process(l,r,128);for(let i=0;i<128;i++){const v=Math.max(Math.abs(l[i]),Math.abs(r[i]));if(v>pk)pk=v;a+=l[i]*l[i]+r[i]*r[i];o[(b*128+i)*2]=l[i];o[(b*128+i)*2+1]=r[i]}sp.pads.forEach((q,i)=>{if(e.pads[i].prox>.05)on[i]++});if((b+1)%375===0){sec.push(10*Math.log10(a/96000+1e-9));a=0}}
 return{peak:+(20*Math.log10(pk)).toFixed(1),sec,together:on.map(x=>Math.round(x/n*100)),starts:sp.pads.map((q,i)=>e.pads[i].starts),o}};
if(require.main===module)for(const n in exports.specs){if(process.argv[2]&&!n.startsWith(process.argv[2]))continue;const r=exports.render(exports.specs[n],60);const s=[...r.sec].sort((a,b)=>a-b);console.log(n,'peak',r.peak,'dB rms min/med/max',s[0].toFixed(0),s[30].toFixed(0),s[59].toFixed(0),'| near %',r.together.join(' '),'| starts',r.starts.join(' '));console.log('   ',r.sec.filter((_,i)=>i%2==0).map(v=>v.toFixed(0)).join(' '))}
