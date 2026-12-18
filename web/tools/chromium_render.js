// node tools/chromium_render.js cases.json outdir  -> renders every case in headless Chromium (OfflineAudioContext)
const {chromium}=require('playwright');const fs=require('fs');
const cases=JSON.parse(fs.readFileSync(process.argv[2]));const out=process.argv[3];
const BASE=process.env.BASE||'http://localhost:8766/';
(async()=>{
  const b=await chromium.launch();const p=await b.newPage();const errs=[];
  p.on('console',m=>{if(m.type()==='error')errs.push(m.text())});p.on('pageerror',e=>errs.push(e.message));
  await p.goto(BASE+'test/offline.html');
  for(const c of cases){
    const notes=(c.notes?c.notes.split(','):[]).map(s=>s.split(':').map(Number));
    const wc={pl:c.pl,rate:c.rate,seconds:c.seconds,roles:c.roles,notes,source:c.source};
    const input=c.input?JSON.parse(fs.readFileSync(c.inputJson)):null;
    const r=await p.evaluate(([wc,input])=>renderCase(wc,input),[wc,input]);
    writeWav(out+'/'+c.id+'.web.wav',c.rate,r.L,r.R);
    console.log(c.id,'rendered, worklet rate',r.info.rate);
  }
  console.log('console errors:',errs.length?errs:'none');await b.close();
})();
function writeWav(file,rate,L,R){const n=L.length,b=Buffer.alloc(44+n*8);b.write('RIFF',0);b.writeUInt32LE(36+n*8,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(3,20);b.writeUInt16LE(2,22);b.writeUInt32LE(rate,24);b.writeUInt32LE(rate*8,28);b.writeUInt16LE(8,32);b.writeUInt16LE(32,34);b.write('data',36);b.writeUInt32LE(n*8,40);for(let i=0;i<n;i++){b.writeFloatLE(L[i],44+i*8);b.writeFloatLE(R[i],48+i*8)}fs.writeFileSync(file,b)}
