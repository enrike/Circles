const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1440,height:1000},deviceScaleFactor:2}),er=[];p.on('console',m=>m.type()=='error'&&er.push(m.text()));p.on('pageerror',e=>er.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(400);
await p.evaluate(()=>{const P=[[.2,.3,1,40,.4],[.42,.2,2,30,2.2],[.7,.24,5,46,2.6],[.86,.42,3,34,3.6],[.74,.74,1,38,4.2],[.5,.62,4,44,5.2],[.24,.72,5,36,5.8],[.4,.44,0,28,.9]],C=[[.32,.4],[.47,.33],[.6,.4],[.72,.5],[.63,.62],[.48,.72],[.34,.6],[.43,.5]];
 pads.forEach((q,i)=>{const[a,b2,src,hm,ha]=P[i];padField(q,{hx:a,hy:b2,src,hm,ha,x:C[i][0],y:C[i][1]})});setPadSample(pads[7],library[0].id);padField(pads[0],{tone:.5});padField(pads[1],{bands:1});padField(pads[2],{partials:7,harmonic:.6});padField(pads[3],{shimmer:.8});padField(pads[4],{tone:1});padField(pads[5],{bright:.8,rate:2});padField(pads[6],{partials:5,harmonic:1,blows:1.5});pads.forEach((q,i)=>q.selected=i==2);primaryId=pads[2].id;refreshPanel()});
await p.click('#play');await p.waitForTimeout(3600);await p.screenshot({path:process.argv[2],scale:'css'});await p.screenshot({path:process.argv[2].replace('.png','2x.png')});
await p.evaluate(async()=>{const c=document.createElement('canvas');c.width=1600;c.height=1360;const g=c.getContext('2d');let z=7;const R=()=>(z=(z*16807)%2147483647)/2147483647;g.fillStyle='#fbf4e4';g.fillRect(0,0,1600,1360);g.strokeStyle=g.fillStyle='#1b1b1b';g.lineCap='round';
 const staff=(x,y,w,bend,gap)=>{for(let k=0;k<5;k++){g.lineWidth=2.5;g.beginPath();for(let i=0;i<=80;i++){const t=i/80,X=x+w*t,Y=y+k*gap*(1-.75*t*(bend!==0))+bend*Math.sin(t*3.1);i?g.lineTo(X,Y):g.moveTo(X,Y)}g.stroke()}};
 const note=(x,y,r,up)=>{g.beginPath();g.ellipse(x,y,r*1.3,r,-.35,0,7);g.fill();g.lineWidth=3;g.beginPath();g.moveTo(x+(up?1:-1)*r*1.15,y);g.lineTo(x+(up?1:-1)*r*1.15,y+(up?-1:1)*80);g.stroke()};
 staff(90,150,760,0,20);staff(620,980,900,-170,24);staff(60,640,620,120,22);staff(1010,330,500,0,20);
 for(let i=0;i<9;i++)note(150+i*76,150+Math.round(R()*8)*10,11,R()>.4);for(let i=0;i<6;i++)note(1060+i*74,330+Math.round(R()*8)*10,11,R()>.5);
 g.lineWidth=9;g.beginPath();g.moveTo(1069+4,262);g.lineTo(1220,250);g.stroke();
 g.lineWidth=4;for(let k=0;k<3;k++){g.beginPath();g.moveTo(80,1200+k*18);g.bezierCurveTo(480,820-k*40,820,1420+k*22,1540,640+k*30);g.stroke()}
 g.beginPath();for(let a=0;a<44;a+=.1){const r=4+a*3.1;const X=960+r*Math.cos(a),Y=640+r*Math.sin(a);a?g.lineTo(X,Y):g.moveTo(X,Y)}g.lineWidth=3;g.stroke();
 [[330,460,58],[1330,700,40],[1420,1130,74],[250,1010,34],[760,360,26]].forEach(([x,y,r])=>{g.beginPath();g.arc(x,y,r,0,7);g.fill()});
 g.fillStyle='#c0392b';g.beginPath();g.moveTo(1180,120);g.lineTo(1480,190);g.lineTo(1210,215);g.fill();g.fillStyle='#1b1b1b';
 for(let i=0;i<150;i++){g.beginPath();g.arc(560+R()*330+R()*120,1130+R()*170,1.5+R()*4,0,7);g.fill()}
 for(let i=0;i<16;i++){g.lineWidth=2+i*.5;g.beginPath();g.moveTo(420+i*17,470);g.lineTo(420+i*17,470+30+110*R());g.stroke()}
 const b=await new Promise(r=>c.toBlob(r,'image/png'));await loadImage(new File([b],'graphic-score.png',{type:'image/png'}))});
await p.evaluate(()=>{st.image.amount=.5;Object.keys(st.open).forEach(k=>st.open[k]=k=='set');pads.forEach((q,i)=>q.selected=false);foldCards();refreshPanel();refresh();dirty=true});await p.waitForTimeout(3300);
await p.evaluate(()=>{const a=document.querySelector('aside');a.scrollTop=a.scrollHeight});await p.waitForTimeout(300);await p.screenshot({path:'/home/user/circles/docs/background.png'});console.log('image',await p.evaluate(()=>st.image.name+' '+st.image.amount));
console.log('errors',er);await b.close()})()
