const {chromium}=require('/home/claude/.npm-global/lib/node_modules/playwright');
(async()=>{const b=await chromium.launch();
for(const [w,h] of [[390,844],[1440,900]]){const p=await b.newPage({viewport:{width:w,height:h},deviceScaleFactor:w<500?2:1,colorScheme:w<500?'dark':'light'});
p.on('console',m=>console.log(m.text()));
await p.goto('file:///home/claude/maschine-lab/design/site/concepts/sheet.html');
console.log(w,await p.evaluate(()=>{const bad=[],small=new Set();for(const e of document.querySelectorAll('body *')){if(e.scrollWidth>e.clientWidth+1&&e.clientWidth&&getComputedStyle(e).display!='inline')bad.push(e.className+':'+e.textContent.slice(0,30));if([...e.childNodes].some(n=>n.nodeType==3&&n.data.trim())&&parseFloat(getComputedStyle(e).fontSize)<12)small.add(e.className)}return JSON.stringify({sw:document.documentElement.scrollWidth,h:document.documentElement.scrollHeight,bad,small:[...small]})}));
await p.screenshot({path:`/tmp/sheet3-${w}.png`,fullPage:true});
for(const k of 'EABCD'){await p.locator('#'+k).screenshot({path:`/tmp/sheet3-${k}-${w}.png`})}}
await b.close()})()
