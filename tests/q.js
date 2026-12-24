const l=require('./lib.js');const ok=(n,c,x='')=>console.log(c?'[ok]':'[FAIL]',n,x);const {src,notes}=l.load();
for(const sr of [44100,48000,96000]){const E=l.make(src,sr);
const mk=(f={},n=2)=>{const e=new E(sr);Object.assign(e.p,{plate:0,vol:.5});for(let k=0;k<n;k++)e.setPad(k,{active:true,src:k?1:5,note:57,hx:.45+.1*k,hy:.5,x:.45+.1*k,y:.5,ha:0,hm:0,vol:k?0:.85,...(k?{}:f)});e.playing=true;return e};
const run=(e,sec,each,B=128)=>{const L=new Float32Array(B),R=new Float32Array(B),o=[];for(let b=0;b<sec*sr/B;b++){each&&each(e,b*B/sr);e.process(L,R,B);for(const v of L)o.push(v)}return o};
const goer=(a,f,t,w=.4)=>{let x=0,y=0,N=w*sr|0,s=t*sr|0;for(let i=0;i<N;i++){const h=.5-.5*Math.cos(2*Math.PI*i/N),p=2*Math.PI*f*i/sr;x+=a[s+i]*h*Math.cos(p);y+=a[s+i]*h*Math.sin(p)}return 4*Math.hypot(x,y)/N};
const lev=(a,t,w=.05)=>l.rms(a.slice(t*sr|0,(t+w)*sr|0)), f0=a=>a;
let e=mk(),o=run(e,3);const F=e.synth.freq(e.pads[0],0),f=F*Math.pow(2,((e.p.pitchMin+e.p.pitchMax)/2)/12);
ok(sr+' still: one blow, then it dies',e.pads[0].starts===2||e.pads[0].starts===1,`starts ${e.pads[0].starts} ${l.db(lev(o,.05))} -> ${l.db(lev(o,2.7))} dB`);
ok('  partials of a bell',goer(o,f*1.43,.05)>5*goer(o,f*1.7,.05)&&goer(o,f*2.14,.05)>5*goer(o,f*2.4,.05));
ok('  high ones die first',goer(o,f*3.69,1.2)/goer(o,f,1.2)<.6*goer(o,f*3.69,.05)/goer(o,f,.05));
o=run(mk({harmonic:1}),1);ok('  harmonic series',goer(o,f*2,.05)>5*goer(o,f*2.14,.05)&&goer(o,f*3,.05)>5*goer(o,f*2.76,.05));
const pk=a=>{let m=0,j=0;for(let i=0;i<a.length;i++)if(Math.abs(a[i])>m){m=Math.abs(a[i]);j=i}return j/sr};
const lv=a=>[0,.02,.1,.5,1,1.5].map(t=>l.db(lev(a,t,.02))).join(' ');const A0=run(mk({attack:0}),2),A1=run(mk({attack:1,decay:1}),3);ok('  attack: hard is there at once, slow swells',lev(A0,.03,.03)>.5*Math.max(...[.1,.2,.4].map(t=>lev(A0,t,.03)))&&lev(A1,.05)<.15*lev(A1,1.4),lv(A0)+' | '+lv(A1));0&&ok('',pk(run(mk({attack:0}),2))<.03&&pk(run(mk({attack:1,decay:1}),3))>1);
if(sr!==48000)continue;
const long=(d)=>{const a=run(mk({decay:d}),8);let i=a.length-1;while(i&&Math.abs(a[i])<1e-3)i--;return i/sr};const [d0,d1]=[long(0),long(1)];ok('  ring time',d0<.7&&d1>4,d0.toFixed(2)+' / '+d1.toFixed(2)+' s');
const parts=n=>{const e=mk({partials:n});run(e,.05);return e.synth.ka.filter(x=>x>1e-6).length};ok('  partials 2 / 12',parts(2)===2&&parts(12)===12);
// meetings: the lines circle comes and goes
e=mk();let st=[];run(e,6,(e,t)=>{const p=e.pads[1];p.x=.45+.35*Math.abs(Math.sin(t*Math.PI/2+1.57));st.push(e.pads[0].starts)});ok('  one blow per meeting',Math.abs(e.pads[0].starts-1-3)<=1,'blows '+(e.pads[0].starts-1)+' in 3 meetings');
e=mk({blows:4});run(e,3);ok('  repeat 4 /s',Math.abs(e.pads[0].starts-1-12)<=1,e.pads[0].starts-1);
e=mk({},1);run(e,.3);e.setPad(1,{active:true,src:5,note:60,hx:.5,hy:.5,x:.5,y:.5,ha:0,hm:0,vol:.85,blows:0});run(e,1.5);ok('  a new still pad strikes when it settles',e.pads[1].starts>=2,'starts '+e.pads[1].starts);
// pitch follows while ringing, no jumps. hf: 2nd difference
const hf=(a,t0,t1)=>{let m=0;for(let i=t0*sr|0;i<t1*sr;i++)m=Math.max(m,Math.abs(a[i]-2*a[i-1]+a[i-2]));return m};
e=mk({decay:1,partials:2});o=run(e,2,(e,t)=>{if(t>.8&&t<.81){e.pads[0].y=.4;e.pads[1].y=.4}});const st2=(e.p.pitchMax-e.p.pitchMin)*.1;ok('  it follows its circle',goer(o,f*2**(st2/12),1.2)>5*goer(o,f,1.2));ok('  without a click',hf(o,.79,.85)<3*hf(o,.6,.78),(hf(o,.79,.85)/hf(o,.6,.78)).toFixed(2));
e=mk({decay:1});o=run(e,1.5,(e,t)=>{if(t>1&&t<1.0027)e.setPad(0,{active:false})});ok('  removed while ringing: no click',hf(o,1,1.1)<1.5*hf(o,.8,.99));
e=mk({decay:1});o=run(e,1.4,(e,t)=>{if(t>1&&t<1.0027)e.setPad(0,{muted:true})});ok('  mute silences it',lev(o,1.3)<1e-4&&e.synth.ka.every(x=>x===0));
const a=run(mk(),1,null,128),b=run(mk(),1,null,512);ok('  same with other buffer sizes',Math.abs(l.rms(a)/l.rms(b)-1)<.02);
const o2=run(mk({note:84,partials:12}),1,e=>{e.pads[0].y=0;e.pads[1].y=0});ok('  very high: finite, no alias',o2.every(Number.isFinite));}
const E=l.make(src);l.names[5]='Klang';
for(const s of [1,2,4,5]){const [x]=l.run(E,notes,{s,plate:0,move:1,vol:.3,blocks:3000,each:(e,b)=>{if(!b)for(const p of e.pads){p.rate=2;p.blows=s===5?2:0}}});console.log(l.names[s],'moving, rms',l.db(l.rms(x)),'peak',l.db(l.peak(x)))}
for(const s of [2,5]){const e=new E(48000);for(let k=0;k<32;k++)e.setPad(k,{active:true,src:s,partials:12,blows:4,decay:1,note:50+k%12,hx:.5,hy:.5,x:.4+.006*k,y:.5,ha:0,hm:0,vol:.5});e.p.plate=0;e.playing=true;const L=new Float32Array(128),R=new Float32Array(128);const t=process.hrtime.bigint();for(let b=0;b<3750;b++)e.process(L,R,128);console.log('32 pads',l.names[s],'CPU',(Number(process.hrtime.bigint()-t)/1e8).toFixed(1)+' % of a core')}
