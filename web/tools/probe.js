// Plays one note on Plates and Frings with sound on and prints every message from the worklet.
// Needs the site served (python3 -m http.server 8765 -d site); URL=... to use another address.
const {chromium}=require('playwright');
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const p=await b.newPage();
p.on('console',m=>console.log('console',m.text()));
await p.addInitScript(()=>{try{localStorage.setItem('ml-sound','off')}catch(e){}});   // no first-visit Sound dialog
await p.goto(process.env.URL||'http://localhost:8765/index.html');await p.click('#dk-snd');await p.waitForTimeout(1500);
await p.evaluate(()=>{window.__log=[];const n=AUD.node;const old=n.port.onmessage;n.port.onmessage=ev=>{if(ev.data.t!=='stats'||1)window.__log.push(JSON.stringify(ev.data));old(ev)}});
for(const pl of ['P','R']){await p.click(`#nav [data-pl="${pl}"]`);await p.waitForTimeout(200);
 await p.evaluate(()=>{noteOn('x',60,1)});await p.waitForTimeout(600);await p.evaluate(()=>noteOff('x'));await p.waitForTimeout(600);}
console.log((await p.evaluate(()=>window.__log)).join('\n'));await b.close()})();
