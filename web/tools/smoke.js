// Loads the page at 390 and 1440, taps Sound on, plays pads, reports errors + basic numbers.
const {chromium}=require('playwright');
const URL=process.env.URL||'http://localhost:8765/index.html';
const OUT=require('path').join(__dirname,'../out/shots/');require('fs').mkdirSync(OUT,{recursive:true});
(async()=>{
  const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required','--use-fake-ui-for-media-stream','--use-fake-device-for-media-stream']});
  const errs=[];
  for(const [w,h,tag] of [[390,844,'phone'],[1440,900,'desk']]){
    if(process.argv[2]&&process.argv[2]!==tag)continue;
    const ctx=await b.newContext({viewport:{width:w,height:h},deviceScaleFactor:2,hasTouch:w<600,isMobile:w<600});
    const p=await ctx.newPage();
    p.on('console',m=>{if(m.type()==='error'||m.type()==='warning')errs.push(tag+': '+m.text())});
    p.on('pageerror',e=>errs.push(tag+' PAGEERR: '+e.message));
    await p.goto(URL);await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);
    console.log(tag,'scroll',await p.evaluate(()=>[document.documentElement.scrollWidth,document.documentElement.clientWidth]));
    await p.screenshot({path:OUT+tag+'-00-off.png'});
    // first visit: the page asks (#snd-ask); answering Sound on starts the audio
    console.log(tag,'asks on first visit',await p.evaluate(()=>document.querySelector('#snd-ask').open));await p.click('#snd-yes');await p.waitForTimeout(1500);
    console.log(tag,'stat:',await p.$eval('#dk-stat',e=>e.textContent));
    const pad=await p.$('.pd[data-i="0"]');await pad.scrollIntoViewIfNeeded();const bb=await pad.boundingBox();
    await p.mouse.move(bb.x+bb.width/2,bb.y+5);await p.mouse.down();await p.waitForTimeout(150);
    await p.mouse.move(bb.x+bb.width/2,bb.y-40,{steps:5});await p.waitForTimeout(400);
    await p.screenshot({path:OUT+tag+'-01-padheld.png'});
    await p.mouse.up();await p.waitForTimeout(800);
    console.log(tag,'stat:',await p.$eval('#dk-stat',e=>e.textContent));
    if(tag==='desk'){await p.keyboard.down('KeyZ');await p.keyboard.down('KeyC');await p.waitForTimeout(300);console.log('held keys lit',await p.$$eval('.pd.on',e=>e.length));await p.keyboard.up('KeyZ');await p.keyboard.up('KeyC');}
    for(const pl of ['R','F','C','G','B','BX']){await pad.scrollIntoViewIfNeeded();await p.click(`#nav button[data-pl="${pl}"]`);await p.waitForTimeout(300);await p.mouse.click(bb.x+bb.width/2,bb.y+10);await p.waitForTimeout(1200);console.log(tag,pl,'stat:',await p.$eval('#dk-stat',e=>e.textContent));}
    // Beans FX: the grain diagram draws, and Freeze stops its line
    await p.evaluate(()=>document.querySelector('#grains').scrollIntoView());await p.waitForTimeout(600);
    const line=()=>p.evaluate(()=>document.querySelector('#string path').getAttribute('d'));const moving=await line();await p.waitForTimeout(400);const moved=moving!==await line();
    await p.click('#g-frz');await p.waitForTimeout(400);const held=await line();await p.waitForTimeout(400);console.log(tag,'BX line moves',moved,'stops when frozen',held===await line(),'·',await p.$eval('#g-log',e=>e.textContent));
    console.log(tag,'f-live',await p.$eval('#f-live',e=>e.textContent));
    // every plug-in reopens on its own tab after a reload; older addresses still work
    for(const pl of await p.$$eval('#nav [data-pl]',e=>e.map(b=>b.dataset.pl))){await p.click(`#nav button[data-pl="${pl}"]`);await p.reload();await p.waitForTimeout(200);const on=await p.$eval('#nav button.on',b=>b.dataset.pl);if(on!==pl)errs.push(`${tag}: ${pl} reopens as ${on}`);else console.log(tag,'reopens',pl,await p.evaluate(()=>location.hash))}
    for(const [h,pl] of [['#r-res','R'],['#rings','R'],['#r-res-fx','F'],['#rings-fx','F']]){await p.goto('about:blank');await p.goto(URL+h);const on=await p.$eval('#nav button.on',b=>b.dataset.pl);if(on!==pl)errs.push(`${tag}: ${h} opens ${on}`)}
    // the answer is remembered: a reload doesn't ask again
    await p.reload();await p.waitForTimeout(400);
    console.log(tag,'asks again after reload',await p.evaluate(()=>document.querySelector('#snd-ask').open),'remembered',await p.evaluate(()=>localStorage.getItem('ml-sound')));
    await ctx.close();
  }
  console.log('errors:',errs.length?errs:'none');
  await b.close();
})();
