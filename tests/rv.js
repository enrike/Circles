const L=require('./lib.js');const {src}=L.load(process.argv[2]);const E=L.make(src);
// upward sweep 200->2000 Hz over 2 s: forwards the pitch goes up, reversed down
const N=96000,d=new Float32Array(N);let ph=0;for(let i=0;i<N;i++){ph+=2*Math.PI*(200+1800*i/N)/48000;d[i]=.6*Math.sin(ph)}
const zc=(o,a,n)=>{let c=0;for(let i=a+1;i<a+n;i++)if((o[i]>=0)!==(o[i-1]>=0))c++;return Math.round(c/2*48000/n)};
function go(name,near,late,first){const e=new E(48000);Object.assign(e.p,{plate:0,vol:.8});e.samples.set(1,{data:d,sr:48000});
 e.setPad(0,{active:true,sample:1,src:0,hx:.5,hy:.5,x:.5,y:.5,vol:.8,ha:0,hm:0,reverse:!!first});e.setPad(1,{active:true,sample:1,src:0,muted:true,hx:.5,hy:.5,x:near?.52:.95,y:near?.5:.95,vol:.8,ha:0,hm:0});
 e.playing=true;const l=new Float32Array(128),r=new Float32Array(128),o=[],p=[];for(let b=0;b<375*3;b++){if(late&&b==375)e.setPad(0,{reverse:true});e.process(l,r,128);o.push(...l);if(b%75==0)p.push(e.phase(e.pads[0]).toFixed(2))}
 console.log(name,'\n  phase each 0.2 s:',p.join(' '),'\n  Hz each 0.2 s:   ',[...Array(15)].map((_,k)=>zc(o,k*9600,4800)).join(' '))}
go('forward',1);go('reverse from the start',1,0,1);go('reverse pressed at 1 s',1,1);go('ALONE (silent)',0);
