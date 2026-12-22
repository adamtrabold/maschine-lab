// SPDX-License-Identifier: MIT
// One tap switches every on/off knob, on the knob and on its screen, in every plug-in (docs/STANDARDS.md 6).
//   python3 -m http.server 8765 -d site &   node web/tools/tap_switches.js [url]
const {chromium}=require('playwright');const URL=process.argv[2]||'http://localhost:8765/index.html';
(async()=>{const b=await chromium.launch();let bad=0,done=0;
for(const touch of [true,false]){const p=await(await b.newContext(touch?{viewport:{width:390,height:844},hasTouch:true,isMobile:true}:{viewport:{width:1440,height:900}})).newPage();
  p.on('pageerror',e=>{bad++;console.log('FAIL page error',e.message)});await p.goto(URL);await p.click('#snd-no');
  for(const pl of await p.evaluate(()=>Object.keys(PL))){await p.evaluate(k=>setPlugin(k),pl);
    const found=await p.evaluate(()=>pagesFor(CUR).flatMap((ids,g)=>ids.filter(i=>isSwitch(prm(i))).map(i=>[i,g])));
    for(const [id,page] of found){await p.evaluate(g=>goPage(g),page);
      for(const part of ['c','w']){const el=(await p.evaluateHandle(([i,k])=>cells.find(c=>c.p.id===i)[k],[id,part])).asElement();const at=()=>p.evaluate(i=>S()[i],id);
        const seen=[await at()];for(let n=0;n<2;n++){await(touch?el.tap():el.click());seen.push(await at());await p.waitForTimeout(n?0:60)}   // two quick taps: on, off again
        const ok=seen[1]===1-seen[0]&&seen[2]===seen[0];bad+=!ok;done++;if(!ok)console.log('FAIL',touch?'touch':'mouse',pl,id,part==='c'?'knob':'screen',seen)}
      const k=await p.evaluate(i=>{const c=cells.find(c=>c.p.id===i).c;c.focus();return S()[i]},id);await p.keyboard.press('Space');const v=await p.evaluate(i=>[S()[i],cells.find(c=>c.p.id===i).c.getAttribute('aria-checked')],id);
      if(v[0]!==1-k||v[1]!==String(!!v[0])){bad++;console.log('FAIL Space',pl,id,k,v)}}
    if(touch)console.log(pl,found.map(f=>f[0]).join(', ')||'no on/off knob')}
  // any other knob: a tap still only selects it
  const other=await p.evaluate(()=>{setPlugin('C');return S().dens});const w=(await p.evaluateHandle(()=>cells.find(c=>c.p.id==='dens').w)).asElement();await(touch?w.tap():w.click());
  if(await p.evaluate(()=>S().dens)!==other){bad++;console.log('FAIL a tap moved Density')}}
console.log(`${done} taps checked, ${bad} failures`);await b.close();process.exit(bad?1:0)})()
