// SPDX-License-Identifier: MIT
//
// Clowns and Clowns FX on the playground: their entries for index.html, in a file of their own.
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
//   roledef   engine roles no knob drives (ClownsEngine.h): the instrument has no In Gain
//   srcNote() the line under the effect input
//
// A new knob appended to the plug-in's table needs its key at the end of CLKEY.C / CLKEY.G (before
// 'patch') and a line in clKnobs().
"use strict";
(globalThis.LAB_PLUGINS=globalThis.LAB_PLUGINS||[]).push(function clowns(){
  const JACKS=['jb','jp','jz','jd','jt','jv','jr','jg'].flatMap(JACK4);   // Blend, Position, Size, Density, Texture, V/Oct, Freeze, Trig
  const PANEL=['mode','pos','size','ptch','dens','text','frz'],ENV=['eatk','edec','esus','erel'];
  const CLKEY={
    C:[...PANEL,'fb','dw','spr','rev','bto','qual','pitch','nbase','bend',...ENV,...JACKS,'lfoph','patch'],
    G:[...PANEL,'dw','spr','fb','rev','bto','ingain','qual','pitch','nbase',...ENV,...JACKS,'lfoph','bend','patch']};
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
  const GRAN=0,OLI=4,RES=5;
  const word=words=>(v,S)=>PCT(v)+(!NO_REDRAW&&words[S.mode]?' '+words[S.mode]:'');
  const densText=(v,S)=>NO_REDRAW||S.mode!==GRAN?PCT(v):v>.47&&v<.53?'Trig only':PCT(v)+(v<.5?' even':' random');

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
  const WIPES='A new Quality, or a mode other than Granular, Stretch and Loop, empties the memory and lets go of Freeze, as on the module.';
  function clKnobs(pl){
    const does=(id,x)=>Object.assign({note:S=>['In '+PL[pl].byId.mode.list[S.mode]+': '+DOES[id][S.mode]+'.']},x);
    const J=what=>what+' jack · adds to the knob';
    const L=[
      en('mode','playback_mode · 1–4 Clouds, 5–6 the Parasites firmware',{note:()=>[WIPES]}),
      pct('pos','position',does('pos')),
      pct('size','size',does('size',{q:[4],fmt:(v,S)=>S.mode===RES&&!NO_REDRAW?chord(v):PCT(v)})),
      {id:'ptch',t:'c',fmt:pitchText,range:MINUS+'24…+24 st, slower near the common intervals',dsp:'pitch, through the module’s own curve',...does('ptch')},
      pct('dens','density',does('dens',{q:[4],fmt:densText})),
      pct('text','texture',does('text')),
      en('frz','the FREEZE button',{note:S=>['In '+PL[pl].byId.mode.list[S.mode]+': '+DOES.frz[S.mode]+'.','If a mode or quality change let go of it, turn it Off and On again.']}),
      pct('fb','feedback',does('fb',{q:pl==='G'?[1,4]:[4],fmt:word({[OLI]:'rate',[RES]:'harm'})})),
      pct('dw','dry_wet · the dry sound goes through the module, so it is quieter and duller, as there',does('dw',{q:pl==='C'?[1,4]:[4],fmt:word({[RES]:'dist'})})),
      pct('spr','stereo_spread',does('spr',{q:[1,4],fmt:word({[OLI]:'diff'}),dim:S=>S.mode>0&&S.mode<4&&'does nothing in this mode'})),
      pct('rev','reverb',does('rev',{q:[1,4],fmt:word({[OLI]:'depth',[RES]:'scat'})})),
      en('bto','which of the four Blend settings the Blend jack moves',{q:[1]}),
      en('qual','recording time and sound: 16-bit, or 8-bit at half the rate',{q:[1],note:()=>[WIPES]}),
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
    L.push(en('patch','page-1 fallback: a named patching setup',{fb:true}));
    return fromTable(pl,L);
  }

  let held=false;   // the module's Freeze light, from the engine
  globalThis.clownsHeld=on=>{held=on;updScreens();if(PL[CUR].how)PL[CUR].how()};

  const jacksView=[['jp','Position'],['jz','Size'],['jd','Density'],['jt','Texture'],['jv','V/Oct'],['jb','Blend'],['jr','Freeze'],['jg','Trig']];
  const noteLabel=(k,a,i)=>k==='jv'?ST(Math.round(i*Math.sign(a)*a*a*a*a*10)/10)
    :k==='jz'&&S().mode===RES?chord(clamp(S().size+noteSteps(i*a)/16)):null;
  const mode=()=>PL[CUR].byId.mode.list[S().mode];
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
      {id:'o_trig',t:'Trig',v:mode()+': '+DOES.trig[st.mode]},
      {id:'o_pitch',t:'V/Oct',v:(st.pitch?PITCHFMT(st.pitch)+' (fixed)':midiName(PLAY.note))+' '+(v>=0?'+':MINUS)+Math.abs(v).toFixed(1)+' st'},
      {id:'o_vel',t:'Velocity goes to',v:src(6),faint:!on(6)},
      {id:'o_press',t:'Pressure goes to',v:src(7),faint:!on(7)},
      {id:'o_strip',t:'Strip goes to',v:src(4),faint:!on(4)},
      {id:'o_any',t:'Any knob',v:'mod recording, automation'}
    ],links:[...(fx?[['aud','o_rec']]:[]),['gate','o_trig',{dash:fx}],['gate','o_pitch',{dash:fx}],['bend','o_pitch'],
      ['vel','o_vel',{ghost:!on(6)}],['press','o_press',{ghost:!on(7)}],['strip','o_strip',{ghost:!on(4)}],['auto','o_any']]};
  }
  // The last note stays on V/Oct and shifts the feedback on every pass, so a drone only builds near C4 (Spectral excepted).
  function offPitch(){
    const st=S();if(st.mode>2)return '';
    const at=(st.pitch?st.pitch+11:PL.C.last??60)+pitchOf(st.ptch);   // st.pitch: step 1 = C0, MIDI 12
    return Math.abs(at-60)<.5?'':` <b>It’s at ${midiName(Math.round(at))} now, and a drone only builds at C4: tap C4, with Pitch at 0.</b>`;
  }
  function engline(){
    const st=S(),m=st.mode;
    const quiet=CUR==='G'||m===RES?'':m===OLI?' It needs sound coming in, so it is silent here: use it in Clowns FX.'
      :' Pads are silent here: nothing comes in. For a drone, turn Feedback to 100% and Density to 20%: it builds for 5 to 20 s, then gets loud.'+offPitch();
    return `<b>${mode()}</b> · A note: ${DOES.trig[m]}.${quiet} <b>${held?'Held.':st.frz?'Not held: a change emptied the memory. Turn Freeze Off and On again.':''}</b>`;
  }
  // "How it plays": what every knob does in the chosen mode, and Freeze as a switch.
  function how(){
    const st=S(),box=$('#howX'),b=PL[CUR].byId;
    const rows=[['trig',{name:'A note (Trig)'}],...['pos','size','ptch','dens','text','frz','fb','dw','spr','rev'].map(k=>[k,b[k]])];
    box.innerHTML=`<div class="sgrid"><div class="label">
      <h2 class="sec">Modes: what the knobs do</h2>
      <div class="lh"><b>Six modes</b><span class="ink2">${PL[CUR].code} knob 1</span></div>
      <div class="lf">Granular, Stretch, Loop and Spectral are the module’s · Oliverb and Resonestor are from the Parasites firmware</div>
      <div class="slip top"><b>Note</b>a Trig, with its pitch on V/OCT</div>
      <div class="slip"><b>Note off</b>the sound carries on: the module has no VCA</div>
      <div class="slip"><b>Freeze</b>holds what is in the memory</div>
      <div class="slip"><b>Memory</b>1 to 8 s, by Quality</div>
      <p class="oneline">${CUR==='C'?'No sound comes in, so play Resonestor, or turn Feedback up for a drone in the first four modes. Oliverb has nothing to work on here.':'The first four modes record what comes in and play it back. Oliverb and Resonestor work on it as it arrives.'}</p>
    </div><div class="work">
      <div class="figrow"><div class="seg" id="x-sel"><span class="k">Mode</span></div><span style="flex:1"></span>
        <label class="swrow" id="x-frz"><span class="sw${st.frz?' on':''}" role="switch" aria-checked="${!!st.frz}" aria-label="Freeze" tabindex="0"></span><span>Freeze</span></label></div>
      <div class="xrows">${rows.map(([k,p])=>`<div class="blk soft">${p.name} <span>${DOES[k][st.mode]}</span></div>`).join('')}</div>
    </div></div>`;
    b.mode.list.forEach((w,i)=>{const x=document.createElement('button');x.textContent=w;x.classList.toggle('on',i===st.mode);x.onclick=()=>setVal('mode',i,'how');$('#x-sel').appendChild(x)});
    drawJacks();
    const flip=e=>{e.preventDefault();setVal('frz',S().frz?0:1,'how')};
    $('#x-frz').onclick=flip;$('#x-frz .sw').onkeydown=e=>{if(e.key===' '||e.key==='Enter'){flip(e);$('#x-frz .sw').focus()}};
  }
  const srcNote=()=>({
    loop:TR.playing?'Drum loop playing (built in, follows Tempo). Turn Freeze on to hold a moment of it. Pads send a Trig and a pitch.':'Drum loop: turn it on.',
    pv:'Plates plays into Clowns FX. Pads play Plates (its knobs as set on the Plates tab).',
    mic:AUD.mic?'Microphone in. Use headphones, or it will feed back.':'Microphone: allow access when asked. Use headphones.',
    samples:'Your samples into Clowns FX, like the plug-in inserted on a Sound. Pads play their sample.'}[AUD.src]);
  const common={tight:true,wires,engline,how,noteLabel,jacks:jacksView,howName:'modes',jackPages:'pages 3–7',
    jackLine:'Blend, Position, Size, Density, Texture and V/Oct add to their knob. Freeze and Trig are gates.'};
  PL.C={roledef:{16:0},code:'Clowns',kind:'instrument · the Clouds module',line:'The whole Clouds panel, with a knob for each of the four Blend settings.',...common};
  PL.G={code:'Clowns FX',kind:'effect · the Clouds module',fx:true,srcNote,line:'Records what comes in and plays it back in pieces, or rings and echoes with it.',...common};
  PL.C.params=clKnobs('C');PL.G.params=clKnobs('G');
});
