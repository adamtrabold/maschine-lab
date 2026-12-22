// SPDX-License-Identifier: MIT
// One case for clowns_fidelity.py: the page's worklet Host in Node, with the test seed the native render uses.
const fs=require('fs');const ENV=Buffer.from('LAB_TEST_WANDER_SEED=12345\0');const RI=WebAssembly.Instance;
WebAssembly.Instance=function(m,im){let i=null;const w=im.wasi_snapshot_preview1;const mem=()=>i.exports.memory.buffer;
 w.environ_sizes_get=(c,s)=>{const v=new DataView(mem());v.setUint32(c,1,true);v.setUint32(s,ENV.length,true);return 0};
 w.environ_get=(p,b)=>{new DataView(mem()).setUint32(p,b,true);new Uint8Array(mem(),b,ENV.length).set(ENV);return 0};i=new RI(m,im);return i};
const R=require('path').join(__dirname,'../../site/');const {Host}=require(R+'engine-worklet.js');const wasm=fs.readFileSync(R+'mi.wasm');
const [,,pl,mode,q,out,inp]=process.argv;const rate=32000,N=rate*3;const h=new Host(wasm,rate);h.message({t:'active',pl});
h.message({t:'role',pl,role:0,v:+mode});h.message({t:'role',pl,role:12,v:+q});h.message({t:'role',pl,role:9,v:.4});h.message({t:'role',pl,role:10,v:.3});if(pl=='G')h.message({t:'source',src:'mic'});h.message({t:'reset',pl});
for(const [p,a,l] of [[60,.1,.3],[67,.6,.3],[72,.6,.4]]){h.message({t:'on',pl,pitch:p,id:p,vel:1,frame:Math.round(a*rate)});h.message({t:'off',pl,pitch:p,id:p,frame:Math.round((a+l)*rate)})}
let I=null;if(inp){const b=fs.readFileSync(inp);I=[new Float32Array(N),new Float32Array(N)];for(let i=0;i<N;i++){I[0][i]=b.readFloatLE(44+i*8);I[1][i]=b.readFloatLE(48+i*8)}}
const o=Buffer.alloc(N*8);const t=process.hrtime.bigint();for(let p=0;p<N;p+=128){const n=Math.min(128,N-p),l=new Float32Array(n),r=new Float32Array(n);if(p===48000-48000%128)h.message({t:'role',pl,role:6,v:1});h.process(l,r,n,I&&[I[0].subarray(p,p+n),I[1].subarray(p,p+n)]);for(let i=0;i<n;i++){o.writeFloatLE(l[i],(p+i)*8);o.writeFloatLE(r[i],(p+i)*8+4)}}
fs.writeFileSync(out,o);console.log(Number(process.hrtime.bigint()-t)/1e6);
