const l=require('./lib.js'),{src,notes}=l.load('/tmp/claude-0/s/383313038043/scratchpad/old.html');
const a='Math.tanh(WL[i] * 1.8) * w / 1.8',b='Math.tanh(WR[i] * 1.8) * w / 1.8';if(!src.includes(a))throw 1;
const i=src.indexOf('class Engine'),lin=src.slice(0,i)+src.slice(i).replace(/Math\.tanh\((\w\[i\] \* g)\)/g,'($1)');
const sub=(g,pre)=>lin.replace(a,'WL[i]*w*G').replace(b,'WR[i]*w*G').replace('const d = d0 + dd * (i + 1), w = w0 + dw * (i + 1);','const d = d0 + dd * (i + 1), w = w0 + dw * (i + 1);'+g).replace('const d0 = Math.cos(m0',pre+';const d0 = Math.cos(m0');
const T='const cv=e=>e<1e-4?1:Math.tanh(1.8*e)/(1.8*e);';
const pk=(at,re)=>sub(`const x=Math.max(Math.abs(WL[i]),Math.abs(WR[i]));this.E=(this.E||0)+(x-(this.E||0))*(x>(this.E||0)?${1-Math.exp(-1/(at*48))}:${1-Math.exp(-1/(re*48))});const G=cv(this.E);`,T);
const mo=(k,at,re)=>sub('const G=g0+(g1-g0)*(i+1)/n;',T+`let q=0;for(let j=0;j<PLATE_MODES;j++){const v=this.level[j]*Math.max(Math.abs(this.l[j]),Math.abs(this.r[j]));q+=v*v}q=${k}*Math.sqrt(q);const E0=this.E||0;this.E=E0+(q-E0)*(1-Math.exp(-n/48/(q>E0?${at}:${re})));const g0=cv(E0),g1=cv(this.E)`);
const V={now:lin,'peak 5/250':pk(5,250),'peak 5/600':pk(5,600),'peak 15/600':pk(15,600),'mode x1.4 5/250':mo(1.4,5,250),'mode x1.4 10/600':mo(1.4,10,600)},L=l.make(sub('const G=1;',''));
const s=+process.argv[2];for(const move of [0,1]){const c={s,plate:1,move},ref=l.run(L,notes,c)[0];for(const k in V){const o=l.run(l.make(V[k]),notes,c)[0];console.log(l.names[s].padEnd(8),move?'moving':'still ',k.padEnd(17),l.dist(ref,o).map(x=>x.toFixed(1).padStart(5)).join(' /'),' peak',l.db(l.peak(o)),'rms',l.db(l.rms(o)),k=='now'?' (linear peak '+l.db(l.peak(ref))+')':'')}}
