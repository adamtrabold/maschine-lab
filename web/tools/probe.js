const {chromium}=require('playwright');
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const p=await b.newPage();
p.on('console',m=>console.log('console',m.text()));
await p.goto('http://localhost:8765/index.html');await p.click('#dk-snd');await p.waitForTimeout(1500);
await p.evaluate(()=>{window.__log=[];const n=AUD.node;const old=n.port.onmessage;n.port.onmessage=ev=>{if(ev.data.t!=='stats'||1)window.__log.push(JSON.stringify(ev.data));old(ev)}});
for(const pl of ['P','R']){await p.click(`#dk-pl button[data-pl="${pl}"]`);await p.waitForTimeout(200);
 await p.evaluate(()=>{noteOn('x',60,1)});await p.waitForTimeout(600);await p.evaluate(()=>noteOff('x'));await p.waitForTimeout(600);}
console.log((await p.evaluate(()=>window.__log)).join('\n'));await b.close()})();
