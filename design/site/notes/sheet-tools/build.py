import math,random,re,os
OUT='/home/claude/maschine-lab/design/site/concepts/sheet.html'
OLD=open(OUT).read() if os.path.exists(OUT) else ''
def kept(k):
    """the director's block as it stands in the sheet now, so rebuilding never erases it"""
    m=re.search(rf'<!-- DIRECTOR {k} -->.*?<!-- /DIRECTOR {k} -->',OLD,re.S)
    return m.group(0) if m else None
random.seed(7)
def esc(s): return s
def j(a=.9): return random.uniform(-a,a)
def knob(name,val='',fr=.5,cls='',size=40):
    """hand-drawn knob: a ring that doesn't quite close, a pointer"""
    if cls=='free':
        ring='<circle cx="20" cy="20" r="14" class="dash"/>'
        return f'<div class="k free"><svg viewBox="0 0 40 40" width="{size}" height="{size}" aria-hidden="true">{ring}</svg><b>{name}</b><i>{val}</i></div>'
    pts=[]
    st=random.uniform(0,6.28)
    for n in range(0,23):
        a=st+n*6.5/22; r=14+j(.55)
        pts.append((20+r*math.cos(a),20+r*math.sin(a)))
    d='M'+' L'.join(f'{x:.1f} {y:.1f}' for x,y in pts)
    ang=math.radians(135+270*fr)
    p=f'M{20+3*math.cos(ang):.1f} {20+3*math.sin(ang):.1f} L{20+13*math.cos(ang):.1f} {20+13*math.sin(ang):.1f}'
    return f'<div class="k {cls}"><svg viewBox="0 0 40 40" width="{size}" height="{size}" aria-hidden="true"><path d="{d}"/><path d="{p}"/></svg><b>{name}</b><i>{val}</i></div>'
def knobs(l): return '<div class="ks">'+''.join(knob(*x) for x in l)+'</div>'
N=['C4','C♯4','D4','D♯4','G♯3','A3','A♯3','B3','E3','F3','F♯3','G3','C3','C♯3','D3','D♯3']
def pads(held=None,rows=4,h=''):
    n=N[(4-rows)*4:]
    return f'<div class="pads {h}">'+''.join(f'<span class="{"held" if x==held else ""}">{x}</span>' for x in n)+'</div>'
def rows(l,c=''):
    o=''
    for r in l:
        a,b=r[0],r[1]; k=r[2] if len(r)>2 else ''
        o+=f'<li class="{k}"><b>{a}</b><span>{b}</span></li>'
    return f'<ul class="rows {c}">{o}</ul>'
def frame(n,cap,body): return f'<figure><div class="ph">{body}</div><figcaption><em>{n}</em> {cap}</figcaption></figure>'
def btn(*a): return '<p class="btns">'+''.join(f'<span class="{"on" if x.startswith("*") else ""}">{x.lstrip("*")}</span>' for x in a)+'</p>'
def bar(l,r=''): return f'<div class="bar"><b>{l}</b><span>{r}</span></div>'
def say(t): return f'<p class="say">{t}</p>'
def q(t,d): return f'<blockquote>“{t}”<cite>Adam, {d}</cite></blockquote>'
def built(part,gap=True):
    g=f'<div class="bx gap"><b>{part}</b><span>written for each plug-in</span></div>'
    return ('<div class="flow"><p>You press a pad</p><div class="bx"><b>Shared shell</b><span>notes, knobs, saving · core/vst</span></div>'
      +g+'<div class="bx dash"><b>Mutable’s own code</b><span>Plaits, Rings, Beads or Clouds · never edited</span></div><p>Speaker</p></div>')
def dirblock(k):
    old=kept(k)
    if old: return f'<section class="dir" aria-label="Director on {k}">\n{old}\n</section>'
    return f'''<section class="dir" aria-label="Director on {k}">
<!-- DIRECTOR {k} -->
<h3>Director on {k}</h3><dl><dt>Score</dt><dd></dd><dt>Opinion</dt><dd></dd><dt>What I’d change</dt><dd></dd></dl>
<!-- /DIRECTOR {k} -->
</section>'''
def concept(k,name,what,weak,frames,desk,deskcap):
    return f'''<article id="{k}"><header><span class="let">{k}</span><h2>{name}</h2></header>
<p class="what">{what}</p><p class="weak"><b>Weak spot:</b> {weak}</p>
<div class="frames">{''.join(frames)}</div>
<div class="low"><figure class="desk"><div class="dt">{desk}</div><figcaption><em>Desktop</em> {deskcap}</figcaption></figure>{dirblock(k)}</div></article>'''

BEANS=[('Bank','Sine',.02),('Wave','25%',.25),('Size','364 ms',.75),('Pitch','+0.0 st',.5),('Density','Random 60%',.8),('Shape','50%',.5),('Freeze','Off',0),('Dry/Wet','50%',.5)]
PLATES=[('Engine','VA',.35),('Harmonics','50%',.5),('Timbre','50%',.5),('Morph','50%',.5),('Play Mode','Ping',0),('Decay','50%',.5),('Timbre Env','0%',.5),('Morph Env','0%',.5)]
def mark(l,m):  # m: index->class
    return [(*x,m.get(i,'')) for i,x in enumerate(l)]

# ---------- A
A=concept('A','The instrument','You land on a plug-in you can play, and every control explains itself when you let go of it.',
 'It answers one knob at a time, so you never see everything a plug-in does at once.',
 [frame(1,'The front door: press a pad.',
   bar('Plates ▾','page 1 of 7')+say('24 sound engines, from Mutable’s Plaits.')+knobs(PLATES)+pads('F3')),
  frame(2,'Let go of the strip, tap Others: the strip on all seven.',
   bar('Beans ▾','touch strip')+say('Strip moves <b>Wave</b>, until you patch the strip somewhere.')+btn('*Others','Why','Back to pads')+
   rows([('Plates','adds to Morph, or steps through chords'),('Frings','adds to Position, or steps through chords'),('Frings FX','nothing by default','q'),('Beans','moves Wave','me'),('Beans FX','nothing by default','q'),('Clowns','nothing by default','q'),('Clowns FX','nothing, until Strip Frz is on','q')])),
  frame(3,'Start a new one: it asks before it tells.',
   bar('New instrument','empty panel')+knobs([('Mode','you typed this',.1,'hot'),('+','','','free'),('+','','','free'),('+','','','free')])+
   say('Can you hear it, the way this one is played?')+btn('Yes','*No, it only changes sound coming in')+
   '<p class="ans">Then leave it out.</p>'+q('it shouldn’t be there at all','22 Dec 2026')+'<p class="sm">Clowns lost five of its six modes to this. They live in Clowns FX.</p>'+btn('Copy for an agent')),
  frame(4,'How it’s built, for the plug-in you’re on.',
   bar('Beans ▾','how it’s built')+built('Beans’ own part')+'<p class="sm">On this website the shell is skipped. On the Maschine+ it isn’t.</p>')],
 '<div class="two"><div>'+bar('Beans ▾','page 1 of 6')+knobs(mark(BEANS,{7:'hot'}))+pads('A3',2)+'</div><div>'+say('<b>Dry/Wet:</b> steady tone against grains.')+rows([('Effects','your sound ↔ the effect'),('Beans','tone ↔ grains','me'),('Clowns','wobble, distortion'),('Why','the rule: knob 8')])+'</div></div>',
 'Others and Why sit beside the pads.')

# ---------- B
free=('','yours',0,'free')
B=concept('B','The block','You land on the pattern every plug-in is cut from: the rules are inked in, and the blanks are yours to decide.',
 'A stranger meets a half-empty form before they hear anything.',
 [frame(1,'The front door: inked knobs are rules, dashed ones are free.',
   bar('The pattern','page 1')+knobs([('Kind of sound','if it has one',.3,'hot'),free,free,free,free,free,('Freeze','if it has one',0,'hot'),('Dry/Wet','if it has one',.5,'hot')])+
   btn('*1','2','3','4 on','last')+'<p class="sm">Drop one in and play it:</p>'+btn('Plates','Frings','Frings FX','Beans','Beans FX','Clowns','Clowns FX')+pads(None,2)),
  frame(2,'Beans dropped in, knob 8 open: same knob, all seven.',
   bar('Beans in the pattern','page 1')+knobs(mark(BEANS,{0:'hot',6:'hot',7:'hot open'}))+
   rows([('Frings FX','your sound ↔ the effect'),('Beans FX','your sound ↔ the effect'),('Clowns FX','your sound ↔ the effect *'),('Beans','steady tone ↔ grains','me'),('Clowns','string wobble and distortion'),('Plates','none; knob 8 is Morph Env','q'),('Frings','none; knob 8 is Pressure','q')],'tight')+'<p class="sm">* distortion in Resonestor mode</p>'),
  frame(3,'Fill a blank: a rule answers back.',
   bar('Your draft','page 1')+knobs([('Model','knob 1',.2,'hot'),('Reverb','you put it here',.4,'open'),free,free])+
   '<p class="ans">Reverb goes on page 2.</p><p class="sm">Page 1 is for the module’s main knobs. Page 2 is the rest of the sound.</p>'+
   rows([('Beans','page 2, knob 8'),('Clowns','page 2, knob 2'),('Clowns FX','page 2, knob 3')],'tight')+btn('Move it','Keep it, say why')),
  frame(4,'How it’s built: one pattern, one piece missing.',
   bar('The pattern','how it’s built')+built('A gap, cut to fit')+'<p class="sm">Drop a plug-in in the gap to see its own part:</p>'+btn('Plates','*Beans','Clowns'))],
 '<div class="three"><div>'+bar('Page 1')+knobs([('Sound','',.3,'hot'),free,free,free,free,free,('Freeze','',0,'hot'),('Dry/Wet','',.5,'hot')])+'</div><div>'+bar('Page 3')+knobs([('Attack','',.1,'hot'),('Decay','',.4,'hot'),('Sustain','',.7,'hot'),('Release','',.4,'hot'),free,free,free,free])+'</div><div class="wideonly">'+bar('Page 4')+knobs([('Source','',0,'hot'),('Amount','',.5,'hot'),('Shape','',0,'hot'),('Rate','',.4,'hot'),('Source','',0,'hot'),('Amount','',.5,'hot'),('Shape','',0,'hot'),('Rate','',.4,'hot')])+'</div></div>',
 'The pages lie side by side, like a pattern on a table.')

# ---------- C
def mean(n,t,who,val,fr): return f'<div class="mean"><span class="n">{n}</span><p>{t}<i>{who}</i></p>{knob("",val,fr)}<span class="pp">▶</span></div>'
C=concept('C','The words','You land on a word, like a dictionary, and every meaning of it can be played.',
 'You look things up in a dictionary; you don’t learn a whole plug-in from one.',
 [frame(1,'The front door: one word, open, three meanings to hear.',
   '<div class="srch">Look up a knob or behaviour</div><h4>Dry/Wet</h4><p class="sm">always knob 8</p>'+
   mean(1,'your sound against the effect','Frings FX, Beans FX, Clowns FX','100%',1)+mean(2,'steady tone against grains','Beans','50%',.5)+mean(3,'wobble and distortion','Clowns; Clowns FX in Resonestor','100% clean',1)+
   '<p class="sm">Next: Drone · Engine · Feedback · Freeze</p>'),
  frame(2,'A behaviour across the seven.',
   '<div class="srch">Freeze</div><h4>Freeze</h4><p class="sm">always knob 7</p>'+
   rows([('Beans','holds the grains sounding now'),('Beans FX','stops recording; grains read what it held'),('Clowns','swaps strings once; new notes restrike that one'),('Clowns FX','holds the recording, or the tail in Oliverb'),('Plates','none: not on the module','q'),('Frings','none: not on the module','q'),('Frings FX','none: not on the module','q')])+
   '<p class="unk">Not tested on the Maschine+: does a frozen sound come back when you reopen a project?</p>'),
  frame(3,'Deciding: type the name you have in mind.',
   '<div class="srch hot">Reverb</div><p class="ans">Taken, by four plug-ins.</p>'+
   rows([('Beans, Beans FX','page 2, knob 8'),('Clowns','page 2, knob 2'),('Clowns FX','page 2, knob 3')],'tight')+say('Is yours the same thing?')+btn('*Same: use the name','Different: rename it')+
   '<p class="sm">The rule: the same thing gets the same name in every plug-in, and two different things never share one.</p>'+btn('Copy for an agent')),
  frame(4,'How it’s built: each part is a word too.',
   '<div class="srch">How it’s built</div>'+built('The plug-in’s own part')+'<p class="sm">Look up: shell · knob table · upstream</p>')],
 '<div class="two rev"><div>'+'<div class="srch">Look up</div>'+rows([('Density',''),('Dry/Wet','','me'),('Feedback',''),('Freeze',''),('Position','')],'tight')+'</div><div><h4>Dry/Wet</h4>'+mean(1,'your sound against the effect','Frings FX +2','100%',1)+mean(2,'steady tone against grains','Beans','50%',.5)+'</div></div>',
 'The word list stays open on the left.')

# ---------- D
def item(n,t): return f'<div class="item"><p><b>{n}</b><i>{t}</i></p><span class="pp">▶</span></div>'
D=concept('D','The plain one','You land on a list of the seven, each with a pad to press, and three pages to read: Compare, Rules, How it’s built.',
 'It explains the rules but never makes you use one.',
 [frame(1,'The front door: seven names, seven pads.',
   ''.join(item(*x) for x in [('Plates','24 engines, from Plaits'),('Frings','strings you strum, from Rings'),('Frings FX','your sound through those strings'),('Beans','a tone and a cloud of grains, from Beads'),('Beans FX','your sound, cut into grains'),('Clowns','plucked chords and drones, from Clouds'),('Clowns FX','your sound through six modes')])+btn('Compare','Rules','How it’s built')),
  frame(2,'Compare: pick one thing, read seven rows.',
   bar('Compare')+btn('Strip','Pads','Freeze','Outputs','*Saving')+
   rows([('Plates','every knob'),('Frings','every knob'),('Frings FX','every knob; not the held pitch'),('Beans','knobs and frozen grains'),('Beans FX','knobs and the frozen recording'),('Clowns','knobs only'),('Clowns FX','knobs, and a recording held by Freeze (four modes)')])+
   '<p class="unk">Not tested on the Maschine+: frozen sound after a reopen.</p>'),
  frame(3,'Rules: four questions, answers short.',
   bar('Rules')+'<p class="qq open">Should this knob exist?</p><p class="ans">Only if you can hear it, the way the plug-in is played.</p>'+q('Any mode should not give me settings that don’t do anything.','22 Dec 2026')+
   '<p class="sm">Clowns lost five of its six modes. A knob another setting switches on is fine.</p>'+btn('Copy for an agent')+'<p class="qq">Where does it go?</p><p class="qq">What’s it called?</p><p class="qq">What can never change?</p>'),
  frame(4,'How it’s built: one drawing, then the detail.',
   bar('How it’s built')+built('The plug-in’s own part')+'<p class="sm">Next: where files live · what gets saved · adding a plug-in</p>')],
 '<div class="two"><div>'+bar('Beans','page 1 of 6')+knobs(BEANS)+pads('A3',2)+'</div><div>'+rows([('Pads','one note; newest wins'),('Strip','moves Wave'),('Freeze','holds the grains'),('Saves','knobs, frozen grains')])+'</div></div>',
 'A plug-in’s page: play on the left, how it behaves on the right.')


# ---------- E
def hp(n,note,held=False): return f'<span class="hp {"held" if held else ""}">{note}</span>'
SEVEN=[('Plates','24 engines, from Plaits','C3',True),('Frings','strings you strum, from Rings','C3',False),('Frings FX','your sound through those strings','loop',False),('Beans','a tone and a cloud of grains, from Beads','C3',False),('Beans FX','your sound, cut into grains','loop',False),('Clowns','plucked chords and drones, from Clouds','C3',False),('Clowns FX','your sound through six modes','loop',False)]
def door(): return '<div class="doors">'+''.join(f'<div class="door"><p><b>{a}</b><i>{b}</i></p>{hp(a,c,d)}</div>' for a,b,c,d in SEVEN)+'</div>'
def links(): return '<ul class="links"><li><b>Compare</b> what each one does</li><li><b>Rules</b> how to decide</li><li><b>How it’s built</b> parts, files, patterns</li></ul>'
EB=mark(BEANS,{0:'hot',6:'hot',7:'hot open'})
def strips(): return '<div class="strips"><div><i>Bend</i><span class="st mid"></span></div><div><i>Touch strip</i><span class="st"></span></div></div>'
def pager(): return '<div class="pager"><span>◀</span><b>Page 1 of 6</b><span>▶</span></div>'
TW=[('Pads','sets the pitch, starts the tone and grains'),('Voices','one note, newest wins; up to 32 grains'),('Release','the tone fades; grains ring on'),('Velocity','level of the steady tone only'),('Pressure','nothing, until you patch it','q'),('Bend','pitch, 2 semitones each way'),('Strip','adds to Wave, until you patch it'),('Freeze','holds the grains sounding now'),('Outputs','a plain stereo pair'),('Saves','knobs and held grains'),('Loses','reverb tail, grains not held'),('Unknown','frozen sound after a reopen: not tested on the unit yet')]
P1=[('Kind of sound','if it has one',.3,'hot')]+[(x,'',0,'free') for x in ('Where in the sound','Size','Pitch','Density','Texture or shape')]+[('Freeze','if it has one',0,'hot'),('Dry/Wet','if it has one',.5,'hot')]
NO='~nothing until you patch it'
NAMES=[x[0] for x in SEVEN]
TABLE=[
('Pads','plays that pitch','strums a string at that pitch','sets the pitch','sets the pitch, starts the tone and grains',NO,'plucks a tuned string','sets the pitch and triggers, in any mode'),
('Voices','4; choose Mono, Legato, 2, 4, 6 or 8','2; choose 1 to 4','1; choose 1 to 4','one note, newest wins; up to 32 grains','newest note counts','one pitch at a time; two string voices take turns','one pitch at a time'),
('Release','on most engines, Ping ignores letting go; Gate, ADSR and Drone end the note','nothing stops; strings ring on','the pitch stays','the tone fades; grains ring on','ends only what you patched','rings on; Density sets how long','rings on; the pitch stays'),
('Velocity','loudness and brightness','the click of the strike',NO,'level of the steady tone only',NO,NO,NO),
('Pressure','adds to Timbre','adds to Damping',NO,NO,NO,NO,NO),
('Bend',*['pitch, 2 semitones']*4,NO,*['pitch, 2 semitones']*2),
('Strip','adds to Morph; steps through chords on chord engines','adds to Position; steps through chords on some models',NO,'adds to Wave',NO,NO,'~nothing until you patch it or turn Strip Frz on'),
('Freeze',*['~none: not on the module']*3,'holds the grains sounding now','stops recording; grains read what it held','new notes restrike one string voice','holds the recording, or the tail in Oliverb'),
('Outputs','two different: OUT and AUX; starts on OUT','two different: ODD left, EVEN right','two different: ODD left, EVEN right',*['a plain stereo pair']*4),
('Saves','every knob','every knob','every knob','knobs and held grains','knobs and the held recording','knobs only','knobs, and a recording held by Freeze in four modes'),
('Loses','ringing notes','ringing strings','the held pitch','reverb tail, grains not held','reverb tail, recording not held','ringing strings, the last pitch','sound held in Oliverb or Resonestor, or by the strip'),
('Unknown','is pressure per note?','is pressure per note?','do pads and strip reach it?','does frozen sound come back?','do pads and strip reach it? does frozen sound come back?','is pressure per note?','do pads and strip reach it? does frozen sound come back?')]
for t in TABLE: assert len(t)==8,t
def table():
    c=lambda x:f'<td class="q">{x[1:]}</td>' if x.startswith('~') else f'<td>{x}</td>'
    return '<div class="scroll" tabindex="0" role="region" aria-label="Behaviour of all seven plug-ins"><table><thead><tr><th></th>'+''.join(f'<th scope="col">{n}</th>' for n in NAMES)+'</tr></thead><tbody>'+''.join(f'<tr class="{"u" if t[0]=="Unknown" else ""}"><th scope="row">{t[0]}</th>'+''.join(c(x) for x in t[1:])+'</tr>' for t in TABLE)+'</tbody></table></div>'
def across(topic):
    t=next(x for x in TABLE if x[0]==topic)
    return rows([(n,x.lstrip('~'),'q' if x.startswith('~') else '') for n,x in zip(NAMES,t[1:])])
def part(n,what,verdict,c=''): return f'<div class="bx part {c}"><b>{n}</b><span>{what}</span><em>{verdict}</em></div>'
def mean2(n,t,who,where,val,fr,held=False): return f'<div class="mean"><span class="n">{n}</span><p>{t}<i>{who}</i></p>{knob("",val,fr,"hot")}{hp("",where,held)}</div>'
Ef=[
 frame(1,'Front door: hold a pad to hear it, tap a name to open it.',
  '<p class="ttl"><b>Maschine+ plug-ins</b><u>code on GitHub</u></p>'+door()+links()),
 frame(2,'A plug-in: you’ve just let go of Dry/Wet, so the top line explains it. Thick knob: a rule fixed its place. Box: the one you touched.',
  bar('Beans ▾','instrument')+'<p class="say line2"><b>Dry/Wet:</b> steady tone against grains.<br><u>Rule: always knob 8</u></p>'+knobs(EB)+pager()+strips()+pads()+'<p class="sm">More: tempo, octave, velocity</p><h5>How it behaves</h5>'+rows(TW,'tight')+'<p class="sm">Tap a name to compare all seven.</p>'),
 frame(3,'Compare, on the strip: one behaviour, all seven. Tap a row to play it there.',
  bar('Compare')+'<p class="pick"><b>Strip</b><span>▾</span></p><p class="sm">Pick a behaviour, or a knob name plug-ins share.</p>'+across('Strip')+
  '<p class="sm">Patch the strip to a jack and its usual job stops.</p><p class="unk">Not tested on the unit yet: does the strip reach an effect?</p>'),
 frame(4,'Compare, on a knob name: one name, three meanings, each one playable.',
  bar('Compare')+'<p class="pick"><b>Dry/Wet</b><span>▾</span></p><p class="sm">Pick a behaviour, or a knob name plug-ins share.</p>'+
  mean2(1,'your sound against the effect','Frings FX, Beans FX, Clowns FX','loop','100%',1)+
  mean2(2,'steady tone against grains','Beans','C3','50%',.5,True)+
  mean2(3,'wobble and distortion','Clowns, and Clowns FX in Resonestor','C3','100% clean',1)+
  rows([('Plates','none; knob 8 is Morph Env','q'),('Frings','none; knob 8 is Pressure','q')],'tight')+
  '<p class="sm">One name, three different things. The rules say new plug-ins shouldn’t do this.</p>'),
 frame(5,'Rules: “Where does it go?” opens the pattern. Drop in a plug-in, or name a knob of your own.',
  bar('Rules')+'<p class="qq first">Should this knob exist?</p><p class="qq openq">Where does it go?</p>'+q('What rules can we write about knob order so all of our plugins follow a similar ux pattern','22 Dec 2026')+
  btn('*Page 1','2','3','4 on','Last')+knobs(P1)+'<p class="sm">Knobs 2 to 6 go in this order. A module without these keeps its own order.</p>'+
  '<p class="lab">Drop one in</p>'+btn(*NAMES)+
  '<p class="lab">Or name your own</p><div class="srch hot">Reverb</div><p class="ans">Goes on page 2.</p><p class="sm">Page 2 is the rest of the sound. In Beans it’s knob 8 there.</p>'+btn('Copy for an agent')+
  '<p class="qq">What’s it called?</p><p class="qq">What can never change?</p>'),
 frame(6,'Two of the seven, dropped in. × means it isn’t where the rule puts it.',
  bar('Plates, dropped in','page 1')+knobs(mark(PLATES,{0:'hot'}))+'<p class="ans">Fits.</p><p class="sm">No Freeze and no Dry/Wet, so knobs 7 and 8 are its own to use.</p>'+
  '<div class="gapv"></div>'+bar('Beans, dropped in','page 4')+
  knobs([('Wave Src','Random',.9,'hot'),('Wave LFO','Sine',0,'brk'),('Wave Rate','1 bar',.1,'brk'),('Note Base','C3',.4,'brk'),('Size Src','Random',.9,'hot'),('Size LFO','Sine',0,'brk'),('Size Rate','1 bar',.1,'brk'),('LFO Phase','Free',0,'brk')])+
  '<p class="ans">Breaks it, for a reason.</p><p class="sm">The rule: source, amount, shape, rate. Here the amounts are on page 2, because they’re knobs on the module’s own panel. That moves everything after Src.</p>'),
 frame(7,'How it’s built: follow a pad press down, open one part at a time.',
  bar('How it’s built','Beans ▾')+'<div class="flow left"><p>You press a pad</p>'+
  part('Wrapper','takes notes and knobs from the Maschine+','Change it? Carefully: it moves all seven')+
  '<div class="bx part gap opened"><b>Beans’ own part</b><span>feeds the module’s code: notes, knobs, strip, Freeze, what gets saved</span><ul class="files"><li>BeadsEngine.cpp <i>how it’s fed</i></li><li>BeadsParams.h <i>its knobs: add at the end, never reorder</i></li><li>BeadsPlugin.cpp <i>joins it to the wrapper</i></li></ul><em>Change it? Yes, this is where you work</em></div>'+
  part('The module’s own code','Beads, by Mutable Instruments','Change it? Never')+'<p>Speaker</p></div>'+
  rows([('Shared pieces','core/engine: levels, timing, patching. Check every plug-in that uses one')],'tight')+
  '<p class="sm">This website skips the wrapper and plays the rest.</p><p class="qq">Patterns to reuse</p>'+btn('Two different outputs','Instrument + effect','Jacks')),
 frame(8,'A pattern to reuse, with a real one to try.',
  bar('Two different outputs','pattern')+say('For a module whose two outputs are different sounds, not left and right.')+
  '<div class="try">'+knobs([('Out > Aux','50%',.5,'hot'),('Spread','+100%',1,'hot')])+hp('','C3')+'</div><p class="sm">On Plates, set like this: OUT on the left, AUX on the right. Spread at −100% swaps them.</p>'+
  rows([('Where','the end of the last page'),('Level','matched when a blend gets quieter'),('Plates','starts on OUT only, mono'),('Frings ×2','start ODD left, EVEN right'),('Not for','Beans, Clowns: true stereo pairs','q'),('File','core/engine/OutputPair.h')],'tight')+
  q('when there are two separate outs that are different than standard stereo out it should work like this','21 Dec 2026')+btn('Copy for an agent')),
]
Ed2='<div class="two"><div>'+bar('Beans ▾','page 1 of 6')+'<p class="say"><b>Dry/Wet:</b> steady tone against grains. <u>Rule</u></p>'+knobs(EB)+strips()+pads()+'</div><div><h5>How it behaves</h5>'+rows(TW,'tight')+'</div></div>'
E=f'''<article id="E" class="pickme"><p class="flag">E · recommended to look at first</p><header><span class="let">E</span><h2>The list and the pattern</h2></header>
<p class="what">You land on the seven with a pad each, read what each one does right under its pads, and make decisions on a pattern you can fill in.</p>
<p class="weak"><b>Weak spot:</b> the full panel is one tap further away than today.</p>
<div class="frames">{''.join(Ef)}</div>
<figure class="tab"><div class="ph">{bar('Compare','everything at once')}{table()}</div><figcaption><em>Desktop</em> The whole behaviour table: seven plug-ins, twelve behaviours. Grey: nothing on its own. Unknown: not tested on the Maschine+ yet. <span class="ponly">On your phone, swipe the table sideways; the first column stays put.</span></figcaption></figure>
<div class="desks"><figure class="desk"><div class="dt">{Ed2}</div><figcaption><em>Desktop</em> A plug-in: play on the left, all twelve behaviours on the right.</figcaption></figure>
{dirblock('E')}</div></article>
<div class="r1"><h2>Round 1: the four ideas it came from</h2><p>Kept so you can see what was tried and what was said about each.</p></div>'''

CSS='''
:root{color-scheme:light;--bg:#E6E4DF;--paper:#F8F7F4;--ink:#1B1B19;--ink2:#5F5D58;--rule:#A9A69E;--on:#23863F}
*{box-sizing:border-box;margin:0;padding:0}
html{background:var(--bg);-webkit-text-size-adjust:100%}
body{background:var(--bg);color:var(--ink);font:16px/1.45 Inter,-apple-system,"Helvetica Neue",Arial,sans-serif;padding:24px 16px 64px;overflow-wrap:anywhere}
i,em,cite{font-style:normal}h1{font-size:26px;line-height:1.15;letter-spacing:-.01em}
.top p{margin-top:8px;max-width:60ch}.top nav{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:20px}
.top a{color:inherit;text-decoration:none;border-bottom:1.5px solid var(--ink);padding:12px 0;font-weight:600}
article{margin-top:64px;padding-top:20px;border-top:3px solid var(--ink)}
article header{display:flex;align-items:center;gap:12px}
.let{width:40px;height:40px;border:2px solid var(--ink);border-radius:52% 48% 50% 50%/48% 53% 47% 52%;display:grid;place-items:center;font-weight:700;font-size:20px;flex:none}
h2{font-size:24px;line-height:1.2}.what{font-size:18px;line-height:1.4;margin-top:14px;max-width:44ch}.weak{margin-top:8px;color:var(--ink2);max-width:56ch}.weak b{color:var(--ink)}
.frames{display:grid;gap:28px;margin-top:24px}
.ph,.dt{background:var(--paper);border:2px solid var(--ink);border-radius:18px 14px 20px 13px/13px 20px 14px 18px;padding:14px;font-size:14px;line-height:1.35}
.ph>*+*,.dt>div>div>*+*{margin-top:11px}
figcaption{margin-top:10px;font-size:15px;line-height:1.35}figcaption em{font-weight:700;margin-right:4px}
.bar{display:flex;justify-content:space-between;gap:8px;align-items:baseline;border-bottom:1.5px solid var(--ink);padding-bottom:6px}.bar b{font-size:16px}.bar span{color:var(--ink2);font-size:13px;text-align:right}
.ks{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px 2px}
.k{text-align:center;font-size:12px;line-height:1.2;overflow-wrap:normal;padding:2px 0}.k svg{display:block;margin:0 auto 2px;fill:none;stroke:var(--ink);stroke-width:1.3;stroke-linecap:round}.k b,.k i{display:block}.k b{font-weight:600}.k i{color:var(--ink2)}
.k.hot svg{stroke-width:2.8}.k .dash{stroke-dasharray:3 4;stroke:var(--ink2)}.k.free{color:var(--ink2)}.k.free b{font-weight:400}
.k.open{border:1.5px solid var(--ink);border-radius:9px 12px 8px 11px}
.pads{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}.pads span{border:1.4px solid var(--ink);border-radius:5px 8px 4px 7px/7px 4px 8px 5px;height:44px;padding:4px 6px;font-size:12px;display:flex;align-items:flex-end}.pads .held{background:var(--on);color:#fff;border-color:var(--on);font-weight:700}
.say{font-size:15px;line-height:1.35;padding:2px 0}.sm{font-size:13px;color:var(--ink2)}.ans{font-size:18px;font-weight:700;line-height:1.25}
.btns{display:flex;flex-wrap:wrap;gap:6px}.btns span{border:1.3px solid var(--ink);border-radius:7px 10px 6px 9px/9px 6px 10px 7px;padding:5px 9px;font-size:13px}.btns .on{background:var(--ink);color:var(--paper)}
.rows{list-style:none}.rows li{display:grid;grid-template-columns:78px minmax(0,1fr);gap:8px;padding:7px 0;border-bottom:1px solid var(--rule);font-size:14px;line-height:1.3}.rows.tight li{padding:5px 0}
.rows .q{color:var(--ink2)}.rows .q b{font-weight:400}.rows .me{border-bottom:1.5px solid var(--ink)}.rows .me span{font-weight:600}
blockquote{font-size:16px;line-height:1.35}cite{display:block;font-size:13px;color:var(--ink2);margin-top:2px}
.flow p{text-align:center;font-weight:600;font-size:14px}.flow .bx{position:relative;border:1.6px solid var(--ink);border-radius:6px 9px 5px 8px;padding:9px 10px;margin:20px 8px 0;text-align:center}.flow .bx::before,.flow p:last-child::before{content:"↓";position:absolute;left:0;right:0;top:-21px;text-align:center;font-weight:400;line-height:20px}.flow p:last-child{position:relative;margin-top:20px}
.flow .bx b,.flow .bx span{display:block}.flow .bx span{font-size:13px;color:var(--ink2)}.flow .gap{margin-left:30px;margin-right:30px;border-radius:16px}.flow .dash{border-style:dashed}
.srch{border:1.6px solid var(--ink);border-radius:16px 19px 15px 18px;padding:7px 12px;color:var(--ink2)}.srch.hot{color:var(--ink);font-weight:700}
h4{font-size:24px;line-height:1.1}h4+.sm{margin-top:3px}
.mean{display:grid;grid-template-columns:14px minmax(0,1fr) 52px 40px;gap:8px;align-items:center;border-top:1px solid var(--rule);padding-top:8px}.mean .n{font-weight:700;align-self:start}.mean p i{display:block;color:var(--ink2);font-size:13px}.mean .k b{display:none}
.pp{width:40px;height:40px;border:1.5px solid var(--ink);border-radius:6px 9px 5px 8px;display:grid;place-items:center;font-size:13px}
.item{display:grid;grid-template-columns:minmax(0,1fr) 40px;gap:10px;align-items:center;border-bottom:1px solid var(--rule);padding-bottom:7px}.item b{font-size:16px;display:block}.item i{font-size:13px;color:var(--ink2)}.item+.item{margin-top:7px!important}
.unk{border-left:0;border:1.3px dashed var(--ink);border-radius:8px;padding:7px 9px;font-size:13px}
.qq{border-top:1.5px solid var(--ink);padding-top:9px;font-weight:600;font-size:15px}.qq.open{border-top:0;padding-top:0;font-size:16px}
.low{display:grid;gap:28px;margin-top:32px}.two,.three{display:grid;gap:14px;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr)}.rev{grid-template-columns:minmax(0,1fr) minmax(0,1.6fr)}.three{grid-template-columns:1fr 1fr}
.dt .rows li{font-size:13px;grid-template-columns:1fr;gap:0}.wideonly{display:none}
.dt .mean{grid-template-columns:12px minmax(0,1fr) 40px}.dt .mean .k{display:none}
.dir{border:2px dashed var(--ink2);border-radius:12px;padding:16px}.dir h3{font-size:17px}.dir dl{display:grid;gap:10px;margin-top:10px}.dir dt{font-weight:600;font-size:14px}.dir dd{min-height:28px;border-bottom:1px solid var(--rule)}
.flag{font-weight:700;margin-bottom:14px}.r1{margin-top:88px}.r1 p{margin-top:6px}.r1+article{margin-top:32px}
.ttl b{display:block;font-size:20px;line-height:1.2}.ttl u,.say u{font-size:13px;text-underline-offset:3px}
.door{display:grid;grid-template-columns:minmax(0,1fr) 76px;gap:10px;align-items:center;padding:6px 0;border-bottom:1px solid var(--rule)}.door b{font-size:17px;display:block;line-height:1.2}.door i{font-size:13px;color:var(--ink2)}
.hp{height:48px;border:1.5px solid var(--ink);border-radius:6px 9px 5px 8px/8px 5px 9px 6px;display:flex;align-items:flex-end;padding:4px 7px;font-size:12px}.hp.held{background:var(--on);border-color:var(--on);color:#fff;font-weight:700}
.links{list-style:none}.links li{padding:7px 0;font-size:13px;color:var(--ink2)}.links b{color:var(--ink);font-size:15px;display:block;text-decoration:underline;text-underline-offset:4px;text-decoration-thickness:1.5px}
.line2{min-height:42px}.pager{display:flex;align-items:center;justify-content:center;gap:16px;font-size:13px}.pager span{border:1.4px solid var(--ink);border-radius:6px 8px 5px 7px;width:44px;height:34px;display:grid;place-items:center;font-size:12px}
.strips{display:grid;grid-template-columns:1fr 1fr;gap:8px;font-size:12px}.strips i{display:block;margin-bottom:3px}.st{display:block;height:34px;border:1.4px solid var(--ink);border-radius:5px 8px 4px 7px;position:relative}.st::after{content:"";position:absolute;top:0;bottom:0;left:2px;width:3px;background:var(--ink)}.st.mid::after{left:calc(50% - 1px)}
h5{font-size:16px;border-bottom:1.5px solid var(--ink);padding-bottom:5px}.pick{display:flex;justify-content:space-between;border:1.6px solid var(--ink);border-radius:8px 11px 7px 10px;padding:8px 12px;font-size:20px}.pick+.sm{margin-top:5px}
#E .mean{grid-template-columns:12px minmax(0,1fr) 48px 56px}.first{border-top:0;padding-top:0}.openq{font-size:19px;font-weight:700}
.k.brk{position:relative}.k.brk::after{content:"×";position:absolute;top:-5px;right:calc(50% - 25px);font-size:20px;line-height:1;font-weight:700}.gapv{height:14px}
.flow.left .bx{text-align:left}.part em{display:block;font-weight:600;font-size:13px;margin-top:5px}.flow .opened{margin-left:8px;margin-right:8px;padding:12px}.files{list-style:none;margin-top:8px}.files li{font-size:13px;font-weight:600;border-top:1px solid var(--rule);padding:5px 0}.files i{font-weight:400;color:var(--ink2)}
.try{display:grid;grid-template-columns:minmax(0,1fr) 76px;gap:12px;align-items:center;margin-top:0}.try .ks{grid-template-columns:1fr 1fr}
.lab{font-weight:700;font-size:14px}.lab+*{margin-top:6px}
.tab{margin-top:32px}.scroll{overflow-x:auto;-webkit-overflow-scrolling:touch}.scroll:focus-visible{outline:2px solid var(--ink)}
table{border-collapse:separate;border-spacing:0;width:100%;min-width:1010px;font-size:13px;line-height:1.3}
th,td{text-align:left;vertical-align:top;padding:8px 10px 8px 0;border-bottom:1px solid var(--rule);font-weight:400;overflow-wrap:normal}thead th{font-weight:700;font-size:14px;border-bottom:1.5px solid var(--ink)}
tr>th:first-child{position:sticky;left:0;background:var(--paper);width:80px;min-width:80px;font-weight:700;z-index:1}td{width:13%}td.q{color:var(--ink2)}tr.u td{border-bottom:0}tr.u th{border-bottom:0}
@media(min-width:1100px){.ponly{display:none}}
.desks{display:grid;gap:28px;margin:32px 0 28px}.r1 h2{font-size:22px}.dt .links li{padding:4px 0}
@media(max-width:599px){.dt .door{grid-template-columns:minmax(0,1fr) 48px;padding:3px 0}.dt .door i{display:none}.dt .door b{font-size:13px}.dt .hp{height:26px;padding:2px 5px}.dt .strips{gap:4px}.dt .strips i{display:none}.dt .st{height:16px}.dt .ttl b{font-size:14px}.dt .ttl u{font-size:12px}.dt .links li{font-size:12px}.dt .links b{font-size:13px}.dt h5{font-size:13px}#E .dt .rows li{font-size:12px;padding:3px 0}#E .dt .rows li span{display:none}#E .dt .pads span{height:22px}#E .dt .say{font-size:12px}.dt{padding:10px}.dt .k b,.dt .k i{display:none}.dt .k svg{width:27px;height:27px}.dt .ks{gap:4px 0}.dt .pads{gap:4px}.dt .pads span{height:26px;padding:2px 4px}.dt .bar span{display:none}.dt .say{font-size:13px}.dt .srch{padding:4px 9px;font-size:12px}.dt .rows li{font-size:12px}.two,.three{gap:12px}.dt h4{font-size:18px}.three{grid-template-columns:repeat(3,minmax(0,1fr))}.wideonly{display:block}.three .ks{gap:4px 0}.three .k svg{width:23px;height:23px}}
@media(min-width:700px){.frames{grid-template-columns:1fr 1fr;align-items:start}body{padding:40px 32px 80px}.top nav{grid-template-columns:repeat(5,auto);gap:20px}}
@media(min-width:1200px){.desks{grid-template-columns:1.25fr 1fr;gap:24px;align-items:start}#E .dt .rows li{grid-template-columns:70px 1fr;gap:8px}#E .dir{max-width:760px}body{padding:48px}main,.top{max-width:1344px;margin:auto}.frames{grid-template-columns:repeat(4,minmax(0,1fr));gap:24px}.low{grid-template-columns:minmax(0,1.4fr) minmax(0,1fr);gap:24px;align-items:start}.three{grid-template-columns:repeat(3,1fr)}.wideonly{display:block}h1{font-size:34px}h2{font-size:28px}}
'''
html=f'''<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="color-scheme" content="light"><title>Five ways the site could work</title><style>{CSS}</style></head><body>
<header class="top"><h1>Five ways the site could work</h1><p>Start with E: it’s new, and it takes the best parts of the others. A to D were round 1. These are rough sketches, to compare ideas rather than looks. The knobs, words and values are real. Nothing here plays.</p>
<nav aria-label="Concepts"><a href="#E">E · The list and the pattern</a><a href="#A">A · The instrument</a><a href="#B">B · The block</a><a href="#C">C · The words</a><a href="#D">D · The plain one</a></nav></header>
<main>{E}{A}{B}{C}{D}</main></body></html>'''
open(OUT,'w').write(html)
