// Samples source: open a folder, kit mapping, play into Frings FX, reassign, loop. Screens at 390 and 1440.
// node web/tools/samples_test.js <folder of WAVs with subfolders, e.g. sd/Kit A, sd/Kit B>
const {chromium}=require('playwright');
const DIR=process.argv[2]||'/tmp/sd';
const OUT=require('path').join(__dirname,'../out/shots/');require('fs').mkdirSync(OUT,{recursive:true});
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const errs=[];
for(const [w,h,tag] of [[390,844,'phone'],[1440,900,'desk']]){
 const ctx=await b.newContext({viewport:{width:w,height:h},deviceScaleFactor:2,hasTouch:w<600,isMobile:w<600});const p=await ctx.newPage();
 p.on('console',m=>{if(m.type()==='error'||m.type()==='warning')errs.push(tag+': '+m.text())});p.on('pageerror',e=>errs.push(tag+' '+e.message));
 await p.addInitScript(()=>{try{localStorage.setItem('ml-sound','off')}catch(e){}});   // no first-visit Sound dialog
 await p.goto((process.env.URL||'http://localhost:8765/index.html')+'#frings-fx');await p.evaluate(()=>document.fonts.ready);
 await p.click('#dk-snd');await p.waitForTimeout(1000);
 await p.click('#dk-srcsel button[data-s="samples"]');await p.waitForTimeout(200);
 await p.screenshot({path:`${OUT}${tag}-16-samples-empty.png`});
 await p.setInputFiles('#smp-dir',DIR);await p.waitForTimeout(1500);
 console.log(tag,'info:',await p.$eval('#smp-info',e=>e.textContent));
 console.log(tag,'pads:',(await p.$$eval('.pd .nn',es=>es.map(e=>e.textContent))).join(' | '));
 console.log(tag,'scroll',await p.evaluate(()=>document.documentElement.scrollWidth));
 const strums0=await p.evaluate(()=>window.__strums=0);
 await p.evaluate(()=>{const n=AUD.node;const old=n.port.onmessage;n.port.onmessage=ev=>{if(ev.data.t==='strum')window.__strums++;old(ev)}});
 const pad=await p.$('.pd[data-i="0"]');await pad.scrollIntoViewIfNeeded();const bb=await pad.boundingBox();
 await p.mouse.click(bb.x+bb.width/2,bb.y+8);await p.waitForTimeout(700);
 console.log(tag,'strums after pad 1:',await p.evaluate(()=>window.__strums),'|',await p.$eval('#f-live',e=>e.textContent),'|',await p.$eval('#dk-stat',e=>e.textContent));
 await p.fill('#smp-q','snare');await p.waitForTimeout(100);
 await p.click('#smp-list button:first-child');await p.waitForTimeout(300);
 const pad5=await p.$('.pd[data-i="4"]');await pad5.scrollIntoViewIfNeeded();const b5=await pad5.boundingBox();await p.mouse.click(b5.x+b5.width/2,b5.y+20);await p.waitForTimeout(300);
 console.log(tag,'pad 5 now:',await p.$eval('.pd[data-i="4"] .nn',e=>e.textContent));
 await p.click('#smp-looprow');await p.waitForTimeout(100);const c5=async()=>{await pad5.scrollIntoViewIfNeeded();const q=await pad5.boundingBox();await p.mouse.click(q.x+q.width/2,q.y+20)};await c5();await p.waitForTimeout(400);
 console.log(tag,'pad 5 lit while looping:',await p.$eval('.pd[data-i="4"]',e=>e.classList.contains('on')));
 const d=await p.$('#deck');await d.scrollIntoViewIfNeeded();await d.screenshot({path:`${OUT}${tag}-17-samples-kit.png`});
 await p.evaluate(()=>{window.__calls=[];document.querySelector('.pd[data-i="4"]').addEventListener('pointerdown',()=>__calls.push('down'))});await c5();await p.waitForTimeout(300);console.log(tag,'downs',await p.evaluate(()=>__calls));
 console.log(tag,'pad 5 lit after stop:',await p.$eval('.pd[data-i="4"]',e=>e.classList.contains('on')),await p.evaluate(()=>JSON.stringify({playing:SMP.playing.map(Boolean),loop:SMP.loop,held:[...HELD.keys()]})));
 await p.selectOption('#smp-folder','sd/Kit B');await p.waitForTimeout(500);
 console.log(tag,'Kit B pads 1-4:',(await p.$$eval('.pd .nn',es=>es.map(e=>e.textContent))).slice(12).join(' | '));
 await ctx.close()}
console.log('errors',errs.length?errs:'none');await b.close()})();
