const {chromium}=require('playwright');(async()=>{
const b=await chromium.launch();const p=await b.newPage({viewport:{width:1280,height:950}});
const errs=[];p.on('console',m=>m.type()=='error'&&errs.push(m.text()));p.on('pageerror',e=>errs.push(''+e));
await p.goto('file:///home/user/circles/web/index.html');await p.waitForTimeout(1500);
const st=()=>p.evaluate(()=>pads.map(q=>q.src+':'+(getSample(q.sampleId)||{name:'-'}).name).join(' | '));
const m=()=>p.evaluate(()=>{const f=e=>{const r=e.getBoundingClientRect();return [r.left,r.right,r.width].map(Math.round)};return {card:f($('padCard')),mute:f($('muteSeg')),lock:f($('lockSeg')),muteL:f($('muteSeg').previousElementSibling),pe:getComputedStyle($('region')).pointerEvents,for:$('srcFor').textContent,cls:$('srcCard').className}});
console.log(await st());
await p.evaluate(()=>{pads.forEach(q=>q.selected=false);refreshPanel();});
console.log('none selected',await m());
await p.evaluate(()=>setSource(0));console.log('Sample button',await st());
const last=await p.evaluate(()=>{const s=$('sampleMenu');s.value=s.options[s.options.length-1].value;s.dispatchEvent(new Event('change'));return s.selectedOptions[0].text});
console.log('menu ->',last,await st());
const c=await p.evaluate(()=>{const r=canvas.getBoundingClientRect(),[x,y]=px(pads[0]);return [r.left+x,r.top+y]});
await p.mouse.click(...c);await p.waitForTimeout(300);
console.log('after click on pad 1',await st(),await p.evaluate(()=>pads[0].selected));
console.log(await m());console.log('errors',errs);await b.close()})()
