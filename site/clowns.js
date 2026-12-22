// SPDX-License-Identifier: MIT
//
// Clowns (Resonestor only: what notes can play) and Clowns FX (all six modes) on the playground: their entries for index.html, in a file of their own.
// Loaded before the page's script; the page calls each function in LAB_PLUGINS once, right after it has
// made its own plug-in list (PL), so everything index.html declared above that point can be used here.
// Names, ranges, defaults and lists come from param-tables.js like every other knob's.
//
// What an entry can bring beyond the usual code / kind / params / line (index.html, "PL[CUR]."):
//   fx        true: takes the effect inputs (loop, Plates, microphone, samples)
//   jacks     its jacks for the patch diagram; noteLabel(jack, amount, step) for the pads under it
//   wires()   the "Pads → knobs" diagram; engline() the line under the screens
//   how()     draws its "how it plays" section into #howX; howName its name in the links
//   tight     true: ten-letter values fit a phone's screens
//   roledef   engine roles no knob drives (ClownsEngine.h): the instrument has no Mode and no In Gain
//   srcNote() the line under the effect input
//
// A new knob appended to the plug-in's table needs its key at the end of CLKEY.C / CLKEY.G (before
// 'patch') and a line in clKnobs().
"use strict";
(globalThis.LAB_PLUGINS=globalThis.LAB_PLUGINS||[]).push(function clowns(){
  const JACKS=['jb','jp','jz','jd','jt','jv','jr','jg'].flatMap(JACK4);   // Blend, Position, Size, Density, Texture, V/Oct, Freeze, Trig
  const PANEL=['pos','size','ptch','dens','text','frz'],ENV=['eatk','edec','esus','erel'];
  const CLKEY={
    C:[...PANEL,'fb','dw','spr','rev','bto','qual','pitch','nbase','bend','lfoph',...ENV,...JACKS,'patch'],
    G:['mode',...PANEL,'dw','spr','fb','rev','bto','ingain','qual','pitch','nbase',...ENV,...JACKS,'lfoph','bend','auto','sfrz','patch']};
  TABLE.C=LAB_PARAM_TABLES.clowns;TABLE.G=LAB_PARAM_TABLES['clowns-fx'];
  Object.assign(ROWKEY,CLKEY);

  // clouds/resources/lookup_tables.py, quantized_pitch: the Pitch pot lingers near these intervals.
  const NOTCH=[-24,-12,-7,-4,-3,-1,-.1,0,0,.1,1,3,4,7,12,24];
  const LUT=(()=>{const t=[],n=NOTCH.length-1;
    for(let i=0;i<n;i++){const a=Math.floor(i/n*1025),b=Math.floor((i+1)/n*1025);
      for(let k=a;k<b;k++){const x=(k-a)/(b-a-1);t[k]=NOTCH[i]+(NOTCH[i+1]-NOTCH[i])*(.8*(.5-.5*Math.cos(x*Math.PI))+.2*x)}}
    return t})();
  const pitchOf=v=>{const x=Math.min(v,.99999)*1024,i=Math.floor(x);return LUT[i]+(LUT[i+1]-LUT[i])*(x-i)};
  const pitchText=v=>{const s=Math.round(pitchOf(v)*10)/10;return s===0?'0.0 st':(s>0?'+':MINUS)+Math.abs(s).toFixed(1)+' st'};
  // The texts that follow the mode (ClownsParams.h formatForMode).
  const CHORD=['Unison','Fat','Superfat','Fat Power','Fat Oct','Octaves','Power','Major','Major 7','Minor 7','Minor','Sus2','Major','Minor 9','Major 9','Min + 10','Maj + 10'];
  const chord=v=>{const x=v*16,i=Math.floor(x);return CHORD[i+(x-i>=.25&&i<16?1:0)]};
  const GRAN=0,SPEC=3,OLI=4,RES=5,GAPS=5;
  const at=S=>S.mode??RES;   // Clowns has no Mode knob: it is Resonestor
  const word=words=>(v,S)=>PCT(v)+(!NO_REDRAW&&words[at(S)]?' '+words[at(S)]:'');
  const densText=(v,S)=>NO_REDRAW||at(S)!==GRAN?PCT(v):v>.47&&v<.53?'Trig only':PCT(v)+(v<.5?' even':' random');

  // What each knob does, by mode (design/clowns/spec.md section 2).
  const DOES={
    pos:['how far back the grains start','how far back it plays','delay time · frozen: where the loop starts','which stored spectrum it writes and plays','gap before the reverb · with a clock at Trig: steps of it','the burst: longer and darker left, shorter and brighter right · silent at 0 and 100% if nothing comes in'],
    size:['grain length','window length','pitch shifter’s window · frozen: loop length','bends the spectrum · 50% = straight','room size','the chord'],
    ptch:['pitch of the grains','pitch, same speed','pitch shifter · frozen: speed and pitch','shifts the spectrum','shifts the tail on every pass','root · 0 st = C4'],
    dens:['more grains to either side: even left, random right · none in the middle','smearing','smearing','how fast the spectra refresh','length of the tail · above about 77% it feeds itself','how long the strings ring · from about 86% they never stop'],
    text:['shape of the grains · above 75% adds smearing','low-pass left, high-pass right','low-pass left, high-pass right','coarser left · weakens the strong partials right','low-pass left, high-pass right','low-pass left · 50% open · band-pass right'],
    frz:['stops recording','stops recording','the delay becomes a loop','the stored spectra stop changing','mutes the input and holds the tail','swaps voice once, then Trig stops swapping'],
    fb:['output back into the input','output back into the input','output back into the input','output back into the input','speed of the movement','harmonics: a second tap on each string'],
    dw:['dry to wet','dry to wet','dry to wet','dry to wet','dry to wet','distortion · none at 0 or 100%'],
    spr:['pans each grain at random','nothing','nothing','nothing','diffusion','50% centre · up: strings left and right · down: one voice each side'],
    rev:['reverb','reverb','reverb','reverb','depth of the movement','scatter: late strings, new at each Trig'],
    trig:['one grain now','jumps to the oldest sound, then travels to Position','sets the delay to the time between Trigs · frozen: restarts the loop','a glitch while held','the clock for Position','swaps to the other voice and fires a burst of noise'],
  };
  const DOESC={pos:'the pluck: longer and darker left, shorter and brighter right · below 13% and above 97% it stays the same',frz:'every note plays on one voice, instead of two taking turns'};
  const doing=(pl,id,S)=>pl==='C'&&DOESC[id]||DOES[id][at(S)];
  const inMode=(pl,id,S)=>{const t=doing(pl,id,S)+'.';return pl==='C'?t[0].toUpperCase()+t.slice(1):'In '+PL[pl].byId.mode.list[S.mode]+': '+t};
  const WIPES='A new Quality, or a mode other than Granular, Stretch and Loop, empties the memory and lets go of Freeze, as on the module.';
  function clKnobs(pl){
    const does=(id,x)=>Object.assign({note:S=>[inMode(pl,id,S)]},x);
    const J=what=>what+' jack · adds to the knob';
    const L=[
      ...(pl==='G'?[en('mode','playback_mode · 1–4 Clouds, 5–6 the Parasites firmware',{note:()=>[WIPES]})]:[]),
      pct('pos','position',does('pos')),
      pct('size','size',does('size',{q:[4],fmt:(v,S)=>at(S)===RES&&!NO_REDRAW?chord(v):PCT(v)})),
      {id:'ptch',t:'c',fmt:pitchText,range:MINUS+'24…+24 st, slower near the common intervals',dsp:'pitch, through the module’s own curve',...does('ptch')},
      pct('dens','density',does('dens',{q:[4],fmt:densText})),
      pct('text','texture',does('text')),
      en('frz','the FREEZE button',{note:S=>[inMode(pl,'frz',S),...(pl==='G'?['If a mode or quality change let go of it, turn it Off and On again.']:[])]}),
      pct('fb','feedback',does('fb',{q:pl==='G'?[1,4]:[4],fmt:word({[OLI]:'rate',[RES]:'harm'})})),
      pct('dw',pl==='C'?'dry_wet · here it is distortion: a wobble of the strings':'dry_wet · the dry sound goes through the module, so it is quieter and duller, as there',does('dw',{q:pl==='C'?[1,4]:[4],fmt:(v,S)=>PCT(v)+(!NO_REDRAW&&at(S)===RES?(v<.024||v>.976?' clean':' dist'):'')})),
      pct('spr','stereo_spread',does('spr',{q:[1,4],fmt:word({[OLI]:'diff'}),dim:S=>S.mode>0&&S.mode<4&&'does nothing in this mode'})),
      pct('rev','reverb',does('rev',{q:[1,4],fmt:word({[OLI]:'depth',[RES]:'scat'})})),
      en('bto','which of the four Blend settings the Blend jack moves',{q:[1]}),
      en('qual',pl==='C'?'16-bit, or 8-bit at half the rate':'recording time and sound: 16-bit, or 8-bit at half the rate',{q:[1],note:()=>pl==='C'?[]:[WIPES]}),
      pitchK(),nbaseK(),int('bend',v=>v+' st','0–24 st','pitch-bend range · adds to V/Oct',{q:[1]}),
      ...envKnobs(),lfophK(),
      ...jack('jb','BLEND jack · moves the setting Blend To names'),
      ...jack('jp',J('POSITION')),...jack('jz',J('SIZE')),
      ...jack('jd','DENSITY jack · adds to the knob · slow, as on the module'),
      ...jack('jt','TEXTURE jack · adds to the knob · slow, as on the module'),
      ...jack('jv','V/OCT jack · adds to the note · 100% = 24 st'),
      ...jack('jr','FREEZE jack · high holds, low lets go'),
      ...jack('jg','TRIG jack · going high is a Trig'),
    ];
    if(pl==='G')L.push(int('ingain',v=>(v>0?'+':v<0?MINUS:'')+Math.abs(v)+' dB',MINUS+'18…+6 dB','the INPUT GAIN pot',{q:[1]}));
    if(pl==='G'){
      const no=S=>S.mode===RES&&'not in Resonestor: it holds nothing';
      L.push(en('auto','added, not on the module · holds the sound by itself',{dim:no,note:S=>[S.auto===GAPS?'You hear what comes in. When it stops for a beat, the last beat hangs until it starts again.'
        :S.auto?'It listens for a beat, then holds that beat until the time is up. Freeze or the strip takes over while it holds.':'Bars: catches one beat and holds it for the rest. Gaps: fills the silences.',
        ...(S.auto&&S.mode<SPEC?['While it holds, Position picks a spot in the caught beat, skipping the quiet parts.']:[])]}));
      L.push(en('sfrz','added, not on the module · the touch strip holds the sound',{dim:no,note:S=>['Touch the strip past its first fifth: the sound holds. '+(S.mode<SPEC?'Slide to pick the spot, newest to oldest, skipping the quiet parts. ':'')+'Slide home to let go.']}));
    }
    L.push(en('patch','page-1 fallback: a named patching setup',{fb:true}));
    return fromTable(pl,L);
  }

  let held=0;   // who holds the sound, from the engine (Engine::heldBy())
  const HOLDER=['','Held.','Held by the strip.','Held by AutoFreeze.'];
  globalThis.clownsHeld=by=>{held=by;if(isFx(CUR)&&S().auto===GAPS&&by===3)return;updScreens();updStrips()};   // Gaps holds between hits: too quick to read

  const jacksView=[['jp','Position'],['jz','Size'],['jd','Density'],['jt','Texture'],['jv','V/Oct'],['jb','Blend'],['jr','Freeze'],['jg','Trig']];
  const noteLabel=(k,a,i)=>k==='jv'?ST(Math.round(i*Math.sign(a)*a*a*a*a*10)/10)
    :k==='jz'&&at(S())===RES?chord(clamp(S().size+noteSteps(i*a)/16)):null;
  const mode=()=>CUR==='C'?'Resonestor':PL.G.byId.mode.list[S().mode];
  function wires(){
    const st=S(),fx=CUR==='G',on=k=>jacksView.filter(([j])=>st[j+'src']===k).map(([,n])=>n).join(', ');
    const src=k=>on(k)||'nothing yet: pick it on a jack';
    const v=PLAY.bend*st.bend;
    return{ins:[
      ...(fx?[{id:'aud',t:'Audio in',r:'rack: IN',v:'In Gain '+PL.G.byId.ingain.fmt(st.ingain)}]:[]),
      {id:'gate',t:fx?'MIDI note':'Note',r:'rack: TRIG + V/OCT',q:fx?3:null,pad:true},
      {id:'bend',t:'Pitch bend',r:'rack: V/OCT',sl:['bend',-1,1,.01]},
      {id:'vel',t:'Velocity',r:'a source for the jacks',sl:['vel',1,127]},
      {id:'press',t:'Pressure',r:'a source for the jacks',q:2,sl:['press',0,127]},
      {id:'strip',t:'Touch strip',r:'a source for the jacks',sl:['strip',0,127]},
      {id:'auto',t:'Automation',r:'rack: hand-turned CV',v:'any knob'}
    ],outs:[
      ...(fx?[{id:'o_rec',t:st.mode<OLI?'The recording':mode(),v:held?'held':st.mode<OLI?'always recording':'works on it as it arrives'}]:[]),
      {id:'o_trig',t:'Trig',v:(CUR==='C'?'':mode()+': ')+DOES.trig[at(st)]},
      {id:'o_pitch',t:'V/Oct',v:(st.pitch?PITCHFMT(st.pitch)+' (fixed)':midiName(PLAY.note))+' '+(v>=0?'+':MINUS)+Math.abs(v).toFixed(1)+' st'},
      {id:'o_vel',t:'Velocity goes to',v:src(6),faint:!on(6)},
      {id:'o_press',t:'Pressure goes to',v:src(7),faint:!on(7)},
      {id:'o_strip',t:'Strip goes to',v:src(4),faint:!on(4)},
      {id:'o_any',t:'Any knob',v:'mod recording, automation'}
    ],links:[...(fx?[['aud','o_rec']]:[]),['gate','o_trig',{dash:fx}],['gate','o_pitch',{dash:fx}],['bend','o_pitch'],
      ['vel','o_vel',{ghost:!on(6)}],['press','o_press',{ghost:!on(7)}],['strip','o_strip',{ghost:!on(4)}],['auto','o_any']]};
  }
  function engline(){
    const st=S();
    if(CUR==='C')return `<b>Each pad plays a chord.</b> Size picks it. For a drone, turn Density above 86%: the strings never stop.${st.frz?' <b>Freeze is on: every note plays on one voice.</b>':''}`;
    return `<b>${mode()}</b> · A note: ${DOES.trig[st.mode]}. <b>${held?(held===3&&st.auto===GAPS?'':HOLDER[held]):st.frz?'Not held: a change emptied the memory. Turn Freeze Off and On again.':''}</b>`;
  }
  // "How it plays": what every knob does in the chosen mode, and Freeze as a switch.
  function how(){
    const st=S(),box=$('#howX'),b=PL[CUR].byId,fx=CUR==='G';
    const rows=[['trig',{name:'A note (Trig)'}],...['pos','size','ptch','dens','text','frz','fb','dw','spr','rev'].map(k=>[k,b[k]])];
    box.innerHTML=`<div class="sgrid"><div class="label">
      <h2 class="sec">${fx?'Modes: what the knobs do':'What the knobs do'}</h2>
      ${fx?`<div class="lh"><b>Six modes</b><span class="ink2">${PL.G.code} knob 1</span></div>
      <div class="lf">Granular, Stretch, Loop and Spectral are the module’s · Oliverb and Resonestor are from the Parasites firmware</div>`
      :`<div class="lh"><b>Tuned strings</b><span class="ink2">two voices, four strings each</span></div>
      <div class="lf">Resonestor, from the Parasites firmware for the module · the modes that work on a sound are in Clowns FX</div>`}
      <div class="slip top"><b>Note</b>${fx?'a Trig, with its pitch on V/OCT':'plucks the strings at that pitch'}</div>
      <div class="slip"><b>Note off</b>the sound carries on: the module has no VCA</div>
      ${fx?`<div class="slip"><b>Freeze</b>holds what is in the memory</div>
      <div class="slip"><b>AutoFreeze</b>holds by itself, in time or in the gaps</div>
      <div class="slip"><b>Strip Frz</b>the touch strip holds, and picks the spot</div>
      <div class="slip"><b>Memory</b>1 to 8 s, by Quality · 4 s in full quality</div>
      <p class="oneline">The first four modes record what comes in and play it back. Oliverb and Resonestor work on it as it arrives.</p>`
      :`<div class="slip"><b>Drone</b>Density above 86%</div>`}
    </div><div class="work">
      <div class="figrow">${fx?'<div class="seg" id="x-sel"><span class="k">Mode</span></div><span style="flex:1"></span>':''}
        <label class="swrow" id="x-frz"><span class="sw${st.frz?' on':''}" role="switch" aria-checked="${!!st.frz}" aria-label="Freeze" tabindex="0"></span><span>Freeze</span></label></div>
      <div class="xrows">${rows.map(([k,p])=>`<div class="blk soft">${p.name} <span>${doing(CUR,k,st)}</span></div>`).join('')}</div>
    </div></div>`;
    if(fx)b.mode.list.forEach((w,i)=>{const x=document.createElement('button');x.textContent=w;x.classList.toggle('on',i===st.mode);x.onclick=()=>setVal('mode',i,'how');$('#x-sel').appendChild(x)});
    drawJacks();
    const flip=e=>{e.preventDefault();setVal('frz',S().frz?0:1,'how')};
    $('#x-frz').onclick=flip;$('#x-frz .sw').onkeydown=e=>{if(e.key===' '||e.key==='Enter'){flip(e);$('#x-frz .sw').focus()}};
  }
  const srcNote=()=>({
    loop:TR.playing?'Drum loop playing (built in, follows Tempo). Turn Freeze on to hold a moment of it. Pads send a Trig and a pitch.':'Drum loop: turn it on.',
    pv:'Plates plays into Clowns FX. Pads play Plates (its knobs as set on the Plates tab).',
    mic:AUD.mic?'Microphone in. Use headphones, or it will feed back.':'Microphone: allow access when asked. Use headphones.',
    samples:'Your samples into Clowns FX, like the plug-in inserted on a Sound. Pads play their sample.'}[AUD.src]);
  // The strip while Strip Frz is on: its first fifth is live (ClownsHolds.h kStripLive).
  const stripNote=()=>S().sfrz&&S().mode!==RES&&!JACKS.some(k=>k.endsWith('src')&&S()[k]===4)?(PLAY.strip/127<.2?'live':held===2?'holding':'touch it again to hold'):'';
  const common={tight:true,wires,engline,how,noteLabel,jacks:jacksView,howName:'modes',jackPages:'pages 3–7',
    jackLine:'Blend, Position, Size, Density, Texture and V/Oct add to their knob. Freeze and Trig are gates.'};
  PL.C={roledef:{0:RES,16:0},code:'Clowns',kind:'instrument · the Clouds module’s strings',line:'Plucked chords, or drones that never stop, played from the pads.',...common,howName:'knobs in detail'};
  PL.G={stripNote,code:'Clowns FX',kind:'effect · the Clouds module',fx:true,srcNote,line:'Records what comes in and plays it back in pieces, or rings and echoes with it.',...common};
  PL.C.params=clKnobs('C');PL.G.params=clKnobs('G');
});
