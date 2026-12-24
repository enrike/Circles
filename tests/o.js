// output limiter candidates, offline, on the real signal before the output stage
const l=require('./lib.js'),{src,notes}=l.load();const i=src.indexOf('class Engine');
const E=l.make(src.slice(0,i)+src.slice(i).replace(/Math\.tanh\((\w\[i\] \* g)\)/g,'($1)'));
function lim([L,R],{rel,hold,lev}){const N=144,T=.89,n=L.length,o=new Float32Array(n);const k=1-Math.exp(-1/(rel*48)),H=N+hold*48|0;let g=1,sum=N,le=0;const need=new Float32Array(n),q=[],ring=new Float32Array(N).fill(1);
 for(let i=0;i<n;i++){let x=Math.max(Math.abs(L[i]),Math.abs(R[i])),pre=1;need[i]=x>T?T/x:1;while(q.length&&need[q[q.length-1]]>=need[i])q.pop();q.push(i);while(q[0]<=i-H)q.shift();const m=need[q[0]];g=m<g?m:g+(m-g)*k;sum+=g-ring[i%N];ring[i%N]=g;if(i>=N-1)o[i-N+1]=L[i-N+1]*sum/N}return o}
const s=+process.argv[2];for(const [n,plate,move] of [[8,0,0],[8,.5,0],[8,.5,1],[16,.5,0]]){const x=l.run(E,notes,{s,n,plate,move}),a=x[0].slice(0,-200),row=[];
 const f=(k,o)=>{o=o.slice(0,a.length);row.push(k+' '+l.dist(a,o).map(v=>v.toFixed(1)).join('/')+' pk'+l.db(l.peak(o)))};
 f('tanh',x[0].map(Math.tanh));for(const [rel,hold] of [[150,0],[400,0],[400,50],[1000,50]])f(rel+'+'+hold,lim(x,{rel,hold}));console.log(l.names[s].padEnd(8),n,'plate',plate,move?'mov':'   ','in',l.db(l.peak(a)),'|',row.join(' | '))}
