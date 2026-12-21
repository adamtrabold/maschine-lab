// Screenshots of the deck and the live diagrams: 390x844 and 1440x900, deviceScaleFactor 2.
const {chromium}=require('playwright');
const URL=process.env.URL||'http://localhost:8765/index.html';
const OUT=require('path').join(__dirname,'../out/shots/');require('fs').mkdirSync(OUT,{recursive:true});
(async()=>{
  const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});
  const errs=[];
  for(const [w,h,tag] of [[390,844,'phone'],[1440,900,'desk']]){
    const ctx=await b.newContext({viewport:{width:w,height:h},deviceScaleFactor:2,hasTouch:w<600,isMobile:w<600});
    const p=await ctx.newPage();
    p.on('console',m=>{if(m.type()==='error'||m.type()==='warning')errs.push(tag+': '+m.text())});
    p.on('pageerror',e=>errs.push(tag+' PAGEERR: '+e.message));
    await p.goto(URL);await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);
    const sw=await p.evaluate(()=>[document.documentElement.scrollWidth,document.documentElement.clientWidth]);
    console.log(tag,'scrollWidth/clientWidth',sw);
    const deck=async name=>{const e=await p.$('#deck');await e.scrollIntoViewIfNeeded();await p.waitForTimeout(200);await e.screenshot({path:OUT+tag+'-'+name+'.png'})};
    const el=async(name,sel)=>{const e=await p.$(sel);await e.scrollIntoViewIfNeeded();await p.waitForTimeout(250);await e.screenshot({path:OUT+tag+'-'+name+'.png'})};
    const hold=async(i,dy=0)=>{const pad=await p.$(`.pd[data-i="${i}"]`);await pad.scrollIntoViewIfNeeded();const bb=await pad.boundingBox();await p.mouse.move(bb.x+bb.width/2,bb.y+8);await p.mouse.down();if(dy)await p.mouse.move(bb.x+bb.width/2,bb.y+8-dy,{steps:4});};
    await p.screenshot({path:OUT+tag+'-00-page-top.png'});
    await deck('01-deck-sound-off');
    // first visit: the page asks (#snd-ask); answering Sound on starts the audio
    console.log(tag,'asks on first visit',await p.evaluate(()=>document.querySelector('#snd-ask').open));await p.click('#snd-yes');await p.waitForTimeout(1200);
    // P-Voice: hold a pad with pressure
    await hold(5,40);await p.waitForTimeout(600);
    await deck('02-pvoice-pad-held-pressure');
    await el('03-modes-live-playhead','#howP .sgrid');
    await el('04-wires-live','#play');
    await p.mouse.up();
    // chord: 3 pads via keyboard (desk) or quick taps
    if(tag==='desk'){for(const k of ['KeyZ','KeyD','KeyR'])await p.keyboard.down(k);await p.waitForTimeout(300);await deck('05-pvoice-chord-keys');await el('06-voices-live','#howP .sgrid:nth-of-type(2)');for(const k of ['KeyZ','KeyD','KeyR'])await p.keyboard.up(k);}
    else{await p.evaluate(()=>{noteOn('a',48,.9);noteOn('b',52,.7);noteOn('c',55,.8)});await p.waitForTimeout(300);await el('06-voices-live','#howP .sgrid:nth-of-type(2)');await p.evaluate(()=>allOff())}
    // page 2
    await p.click('#dk-pgr');await p.waitForTimeout(150);await deck('07-pvoice-page2');await p.click('#dk-pgl');
    // R-Res: strum a few notes, incl. a chord
    await p.click('#nav button[data-pl="R"]');await p.waitForTimeout(200);
    for(const n of [0,4,7]){await hold(n);await p.mouse.up();await p.waitForTimeout(250)}
    await p.evaluate(()=>{noteOn('c1',60,.9);noteOn('c2',64,.9);noteOn('c3',67,.9);setTimeout(allOff,200)});await p.waitForTimeout(500);
    await deck('08-rres-deck');await el('09-rres-strum-live','#howR .sgrid');
    await p.click('#dk-pgr');await p.click('#dk-pgr');await p.waitForTimeout(150);await deck('10-rres-page3-clip');
    // R-Res FX with the drum loop
    await p.click('#nav button[data-pl="F"]');await p.waitForTimeout(1500);
    await deck('11-fx-drumloop');await el('12-fx-chain-live','#howF .sgrid');
    await p.click('#dk-srcsel button[data-s="pv"]');await p.waitForTimeout(200);await hold(3);await p.waitForTimeout(400);await deck('13-fx-pvoice-into-fx');await p.mouse.up();
    await el('14-wander-transport','#wander');
    console.log(tag,'stat',await p.$eval('#dk-stat',e=>e.textContent));
    await ctx.close();
  }
  console.log('console errors/warnings:',errs.length?errs:'none');
  await b.close();
})();
