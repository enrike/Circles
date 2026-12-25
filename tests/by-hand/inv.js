// every sound source and what each of its controls changes in the drawing of the pad
const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1100,height:760},deviceScaleFactor:2});await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(300);
await p.evaluate(()=>{const P={src:1,...SYNTH_DEFAULTS},rows=[
['Lines · Tone 0 / 50 / 100',[{tone:0},{tone:.5},{tone:1}].map(o=>({src:1,...o}))],
['Spectral · Bands: Continuous / Scale / Harmonic',[0,1,2].map(v=>({src:2,bands:v}))],
['Spectral · Shimmer 0 / 50 / 100',[0,.5,1].map(v=>({src:2,shimmer:v}))],
['Breath · Bands: Continuous / Scale / Harmonic',[0,1,2].map(v=>({src:3,bands:v}))],
['Breath · Shimmer 0 / 50 / 100',[0,.5,1].map(v=>({src:3,shimmer:v}))],
['Pluck · Brightness 0 / 50 / 100',[0,.5,1].map(v=>({src:4,bright:v}))],
['Pluck · Ring time 0 / 50 / 100',[0,.5,1].map(v=>({src:4,ringTime:v}))],
['Klang · Partials 2 / 7 / 12',[2,7,12].map(v=>({src:5,partials:v}))],
['Klang · Harmonic 0 / 50 / 100',[0,.5,1].map(v=>({src:5,harmonic:v}))],
['Klang · Ring time 0 / 50 / 100',[0,.5,1].map(v=>({src:5,decay:v}))]];
const c=document.createElement('canvas'),k=2;c.width=1100*k;c.height=760*k;c.style='position:fixed;inset:0;width:1100px;height:760px;z-index:99999;background:#fff';document.body.append(c);const g=c.getContext('2d');g.scale(k,k);window.inv=[];
rows.forEach(([t,ps],r)=>{const X=(r%2)*550,Y=30+Math.floor(r/2)*148;g.fillStyle='#0f172a';g.font='15px sans-serif';g.fillText(t,X+24,Y);ps.forEach((o,i)=>{const q={id:3,...P,t0:0,t1:1,...o},s=padShape(q);g.save();g.translate(X+90+i*150,Y+62);g.scale(2.6,2.6);g.fillStyle='#8fb0f5';g.strokeStyle='#0f172a';g.lineWidth=1;try{g.fill(s.path);g.stroke(s.path)}catch(e){inv.push(t+':'+e.message+':'+Object.keys(s))}if(s.marks){g.fillStyle='#0f172a';g.fill(s.marks)}g.restore()})});inv.push(Object.keys(padShape({id:1,...P})).join())});
console.log(await p.evaluate(()=>inv.join('\n')));await p.screenshot({path:'inv.png'});await b.close()})()
