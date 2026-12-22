// How loud Clowns and Clowns FX are at the speakers: a tap on the node that feeds them, in the real page.
//
//   python3 -m http.server 8765 -d site &
//   node web/tools/clowns_loudness.js [url]          # about 3.5 minutes; needs Playwright
//
// RMS in dBFS (100 ms steps, clipped at full scale as the browser does), peaks before clipping. Look for:
// no overs, and a drone's "end" no more than 10 dB above the default note's "loudest 100ms".
const {chromium}=require('playwright');const URL=process.argv[2]||'http://localhost:8765/index.html';
const TAP=`registerProcessor('tap',class extends AudioWorkletProcessor{constructor(){super();this.s=0;this.n=0;this.p=0;this.o=0;this.d=0;this.last=0}
process(i){const L=i[0][0],R=i[0][1]||L;if(!L)return true;for(let k=0;k<L.length;k++){const a=Math.max(Math.abs(L[k]),Math.abs(R[k]));if(a>this.p)this.p=a;if(a>1)this.o++;
const l=Math.max(-1,Math.min(1,L[k])),r=Math.max(-1,Math.min(1,R[k]));this.s+=(l*l+r*r)/2;if(++this.n===Math.round(sampleRate/10)){this.port.postMessage([this.s/this.n,this.p,this.o]);this.s=this.n=this.p=this.o=0}}return true}})`;
const db=x=>x>1e-10?10*Math.log10(x):-100;
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const p=await(await b.newContext({viewport:{width:1440,height:900}})).newPage();const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto(URL+'#clowns');await p.waitForTimeout(300);await p.click('#snd-yes');await p.waitForTimeout(1200);
await p.evaluate(async T=>{await AUD.ctx.audioWorklet.addModule('data:text/javascript,'+encodeURIComponent(T));const t=new AudioWorkletNode(AUD.ctx,'tap');window.R=[];t.port.onmessage=e=>R.push(e.data);AUD.node.connect(t);t.connect(AUD.ctx.destination)},TAP);
const set=(pl,o)=>p.evaluate(([pl,o])=>{if(CUR!==pl)setPlugin(pl);for(const q of PL[pl].params)STATE[pl][q.id]=q.def;Object.assign(STATE[pl],o);emit('x');R.length=0},[pl,o]);
const get=()=>p.evaluate(()=>R.slice());const rep=(n,r,x='')=>{const v=r.map(q=>db(q[0]));let jump=0;for(let i=1;i<v.length;i++)if(v[i]>-40)jump=Math.max(jump,v[i]-Math.max(v[i-1],-60));
 console.log(n.padEnd(40),'end '+db(r.slice(-10).reduce((a,q)=>a+q[0],0)/Math.min(10,r.length)).toFixed(1),'loudest 100ms '+Math.max(...v).toFixed(1),'peak '+(20*Math.log10(Math.max(...r.map(q=>q[1]))+1e-9)).toFixed(1),'overs '+r.reduce((a,q)=>a+q[2],0),'steepest 100ms '+jump.toFixed(1),x)};
const stat=()=>p.$eval('#dk-stat',e=>e.textContent.replace(/.*peak/,'peak'));
await set('C',{});await p.evaluate(()=>noteOn('t',60,1));await p.waitForTimeout(1500);rep('C default note',await get(),await stat());await p.evaluate(()=>noteOff('t'));
const M=['Granular','Stretch','Loop','Spectral','Oliverb','Resonestor'];
for(const [m,t] of [[0,10],[1,24],[2,26],[3,12],[4,10]]){await set('C',{mode:m,dens:.2,fb:1});await p.waitForTimeout(t*1000);{const r=await get();rep('C '+M[m]+' Fb 100 Dens 20',r,await stat());const v=r.map(q=>db(q[0]));let k=v.length-1;while(k>0&&!(v[k]>-24&&v[k-1]<=-24))k--;console.log('   crossing -24:',v.slice(Math.max(0,k-6),k+10).map(x=>x.toFixed(0)).join(' '),' at',k/10,'s')}}
await set('C',{mode:5,dens:1,fb:0});for(let i=0;i<8;i++){await p.evaluate(i=>noteOn('t'+i,48+5*i,1),i);await p.waitForTimeout(400)}await p.waitForTimeout(2000);rep('C Resonestor Dens 100, 8 notes',await get(),await stat());await p.evaluate(()=>allOff());
await set('C',{mode:0,dens:1,fb:1});await p.waitForTimeout(8000);rep('C Granular Fb 100 Dens 100',await get(),await stat());
await set('C',{mode:0,dens:.2,fb:1});await p.waitForTimeout(9000);await p.evaluate(()=>{setPlugin('P')});await p.waitForTimeout(1500);await p.evaluate(()=>{R.length=0;setPlugin('C')});await p.waitForTimeout(4000);{const r=await get();rep('C drone, back from Plates',r);console.log('   per 100 ms:',r.slice(0,22).map(q=>db(q[0]).toFixed(0)).join(' '))}
for(let m=0;m<6;m++){await set('G',{mode:m});await p.waitForTimeout(6000);rep('G '+M[m]+' defaults, drum loop',await get(),await stat())}
for(let m=0;m<6;m++){await set('G',{mode:m,fb:1,dens:.6,ingain:6});await p.waitForTimeout(8000);rep('G '+M[m]+' Fb 100, In Gain +6',await get(),await stat())}
await set('G',{mode:0,dw:0});await p.waitForTimeout(4000);rep('G dry drum loop',await get(),await stat());
for(const [pl,n] of [['P','Plates'],['R','Frings']]){await set(pl,{});await p.evaluate(()=>noteOn('t',60,1));await p.waitForTimeout(1500);rep(n+' default note',await get());await p.evaluate(()=>noteOff('t'))}
console.log('errors',errs);await b.close()})()
