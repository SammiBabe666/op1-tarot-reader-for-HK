import sys; import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mock import *

def header(s,right=None,rc=GREY):
    s.text(6,5,'TAROT ORACLE',6.4,LILAC)
    if right: s.text(314,5,right,6.4,rc,'r')
    s.line(6,15.5,314,15.5,DIM,0.8)

# 1 STARTUP -----------------------------------------------------------
s=Scr()
s.text(160,12,'TAROT ORACLE',10,LILAC,'c')
s.line(110,27,210,27,DIM,0.8)
for i,(dx,ang) in enumerate([(-58,0),(0,0),(58,0)]):
    s.back(160+dx-24,36,48,78,DIM,GREY if i!=1 else LILAC)
s.text(160,119,'THE DECK IS WAITING',6.4,GREY,'c')
s.hints(['DRAW','','',''])
s.text(314,130,'SHIFT+HELP+1',6.4,DIM,'r')
frame(s.finish(),'1  Startup: three face-down cards drawn with lines only. Blue push (or Shift+Help+1) draws.',['DRAW','—','—','—'],'01_startup.png')

# 2 SHUFFLE (3 animation frames) ---------------------------------------
frames=[]
for f in range(3):
    s=Scr(); header(s,'SHUFFLING',BLUE)
    if f==0:
        for i in range(5): s.back(136+i*2-30+i*12,22+i*2,48,78,DIM,GREY)
    elif f==1:
        for i in range(7): s.back(136+(i%2)*14-7,22+i*1.5,48,78,DIM,BLUE if i==6 else GREY)
    else:
        for i,x in enumerate([25,133,241]): s.back(x+3,22,48,78,DIM,BLUE)
        s.toast('NEW READING',BLUE)
    s.text(160,116,['CUTTING','RIFFLING','DEALING'][f],6.4,BLUE,'c')
    s.hints(['NEW','','',''])
    frames.append(s.finish())
strip=Image.new('RGB',(W*3+20,H),(40,40,44))
for i,fr in enumerate(frames): strip.paste(fr,(i*(W+10),0))
big=strip.resize((strip.width*2,strip.height*2),Image.NEAREST)
cap=Image.new('RGB',(big.width,big.height+60),(214,216,220)); cap.paste(big,(0,0))
ImageDraw.Draw(cap).text((10,big.height+18),'2  Shuffle / redraw (~0.7 s, then the cards flip one by one Past → Present → Future). Blue push or the chord at any time.',font=ImageFont.truetype(FONT,22),fill=(30,30,34))
cap.save(OUT+'02_shuffle.png')

# 3 READING VIEW --------------------------------------------------------
def reading(sel):
    s=Scr(); header(s,'READING 07')
    xs=[25,133,241]
    for i,(n,rev,pos) in enumerate(READING):
        h=s.card(n,xs[i],20,54,rev,1.0 if i==sel else 0.45)
        if i==sel: s.rect(xs[i]-2.5,17.5,xs[i]+54+2.5,20+h+2.5,GREEN,1.2)
        c=GREEN if i==sel else GREY
        lab=pos
        s.text(xs[i]+27,117,lab,6.4,c,'c')
        if rev:  # small turned triangle = reversed
            tx=xs[i]+27+s.twidth(lab,6.4)/2+5
            s.line(tx-2.5,117,tx+2.5,117,c,0.9); s.line(tx-2.5,117,tx,121.5,c,0.9); s.line(tx+2.5,117,tx,121.5,c,0.9)
    s.hints(['NEW','PICK','DEPTH','REVEAL'])
    return s.finish()
frame(reading(1),'3  Reading: Past / Present / Future. Green turn moves the selection (others dim); ▽ marks a reversed card.',['NEW READING','◀ SELECT ▶ / OPEN','DEPTH','REVEAL'],'03_reading.png')

# 4/5 FOCUSED CARD ------------------------------------------------------
TXT={
 0:('GLANCE','Secrets · silence · the unrevealed',
    'A veil hangs before you now; what you seek is near, but not yet spoken.'),
 1:('REFLECTION','Secrets · silence · the unrevealed',
    'She keeps the scroll half hidden. In this hour the answer is not absent, only withheld. Silence and patience may show more than any question pressed too hard.'),
 2:('MEDITATION','Secrets · silence · the unrevealed',
    'What do you already know in the quiet, that you have not yet let yourself hear?'),
}
def focused(depth):
    s=Scr()
    h=s.card('The High Priestess',6,5,70.4)
    s.rect(4.5,3.5,6+70.4+1.5,5+h+1.5,GREEN,1.0)
    X=86
    s.text(X,5,'PRESENT',6.4,GREEN); s.text(314,5,'2/3',6.4,GREY,'r')
    s.text(X,17,'THE HIGH PRIESTESS',9,WHITE)
    s.text(X,32,'UPRIGHT',6.4,GREY)
    s.line(X+s.twidth('UPRIGHT',6.4)+5,32+6.4,X+s.twidth('UPRIGHT',6.4)+8,32,GREY,0.9)
    s.line(X+s.twidth('UPRIGHT',6.4)+8,32,X+s.twidth('UPRIGHT',6.4)+11,32+6.4,GREY,0.9)
    lvl,kw,body=TXT[depth]
    s.text(X,44,kw,6.4,LILAC)
    s.line(X,54,314,54,DIM,0.8)
    y=58
    for ln in s.wrap(body,6.6,228)[:5]:
        s.text(X,y,ln,6.6,WHITE); y+=10.6
    # depth pips (white)
    s.text(X,115,'DEPTH',6.4,GREY)
    for i in range(3):
        cx=X+38+i*9
        (s.dot if i<=depth else s.ring)(cx,118.2,2.4,WHITE,*(() if i<=depth else (0.9,)))
    s.text(X+68,115,lvl,6.4,WHITE)
    s.hints(['NEW','BACK','DEPTH','REVEAL'],x0=X,step=57)
    return s.finish()
frame(focused(0),'4  Focused card (green push): artwork, name, position, upright/reversed, Waite keywords, GLANCE text.',['NEW READING','◀ CARD ▶ / BACK','◀ DEPTH ▶','REVEAL'],'04_focus_glance.png')
frame(focused(1),'5  White turn → REFLECTION. Same cards, only the text changes.',['NEW READING','◀ CARD ▶ / BACK','◀ DEPTH ▶','REVEAL'],'05_focus_reflection.png')
frame(focused(2),'5b  MEDITATION depth: a contemplative question.',['NEW READING','◀ CARD ▶ / BACK','◀ DEPTH ▶','REVEAL'],'05b_focus_meditation.png')

# 6 REVEAL (orange) -----------------------------------------------------
FACETS=[('THE SECRET','Should the walls come down, they may fall more quietly than you fear; yet notice what still holds you captive.'),
        ('SYMBOL','A crowned tower struck by lightning; reversed, the ruin is lesser, but the walls may become a prison.'),
        ('SHADOW','Oppression and confinement: a strength that has turned into a cage.')]
def reveal(fi):
    s=Scr()
    s.rect(3,3,317,138,ORANGE,1.0)
    # small seal: an eye drawn in lines
    cx,cy=160,13
    for t in range(0,181,15):
        a=math.radians(t); b=math.radians(t+15)
        s.line(cx-14*math.cos(a),cy-5*math.sin(a),cx-14*math.cos(b),cy-5*math.sin(b),ORANGE,0.9)
        s.line(cx-14*math.cos(a),cy+5*math.sin(a),cx-14*math.cos(b),cy+5*math.sin(b),ORANGE,0.9)
    s.dot(cx,cy,2.6,ORANGE)
    h=s.card('The Tower',10,24,28,True)
    s.text(46,27,'A SECRET FROM',6.4,GREY)
    s.text(46,38,'THE TOWER',9,WHITE)
    s.text(46,52,'FUTURE · REVERSED',6.4,GREY)
    lab,txt=FACETS[fi]
    s.text(306,27,lab,6.4,ORANGE,'r')
    for i in range(3): (s.dot if i==fi else s.ring)(276+i*9,52+3.2,2.2,ORANGE,*(() if i==fi else (0.9,)))
    y=82
    for ln in s.wrap(txt,7,288)[:3]:
        s.text(160,y,ln,7,WHITE,'c'); y+=13
    s.text(160,126,'PUSH ORANGE AGAIN TO CLOSE',6.4,ORANGE,'c')
    return s.finish()
frame(reveal(0),'6  Orange push: the secret of this card, in this orientation, in this position (Waite-based). Orange turn: SECRET / SYMBOL / LIGHT or SHADOW.',['NEW READING','—','—','◀ FACET ▶ / CLOSE'],'06_reveal.png')
frame(reveal(2),'6b  Orange turned to SHADOW (Waite\'s challenging expression).',['NEW READING','—','—','◀ FACET ▶ / CLOSE'],'06b_reveal_shadow.png')

# 7 Colour-identity sheet + panels note -------------------------------
s=Scr(); header(s,'CONTROLS')
rows=[(BLUE,'BLUE','NEW READING','PUSH: SHUFFLE + DEAL 3'),(GREEN,'GREEN','SELECT','TURN: PAST/PRESENT/FUTURE/WHOLE  PUSH: OPEN'),
      (WHITE,'WHITE','DEPTH','TURN: GLANCE/REFLECTION/MEDITATION'),(ORANGE,'ORANGE','REVEAL','PUSH: SECRET  TURN: SECRET/SYMBOL/SHADOW')]
y=24
for c,nm,role,how in rows:
    s.dot(12,y+3.5,3.2,c); s.text(20,y,role,7,c); s.text(20,y+11,how,6,GREY); y+=27
s.text(160,130,'SHIFT + HELP + 1  =  NEW READING',6.4,LILAC,'c')
frame(s.finish(),'7  On-screen control legend (also the first page a new user sees after the splash, once).',['NEW READING','SELECT','DEPTH','REVEAL'],'07_legend.png')

# 8 WHOLE READING selected (4th green stop) + 9 synthesis reveal -------
s=Scr(); header(s,'READING 07')
xs=[25,133,241]
for i,(n,rev,pos) in enumerate(READING):
    h=s.card(n,xs[i],20,54,rev,1.0)
    s.text(xs[i]+27,117,pos,6.4,GREEN,'c')
s.line(25,112.5,295,112.5,GREEN,1.0)
for x in (25,295): s.line(x,108.5,x,112.5,GREEN,1.0)
s.line(79+8,66,133-8,66,GREEN,0.9); s.line(133-12,62,133-8,66,GREEN,0.9); s.line(133-12,70,133-8,66,GREEN,0.9)
s.line(187+8,66,241-8,66,GREEN,0.9); s.line(241-12,62,241-8,66,GREEN,0.9); s.line(241-12,70,241-8,66,GREEN,0.9)
s.hints(['NEW','WHOLE','DEPTH','REVEAL'])
frame(s.finish(),'8  Green turned past FUTURE: WHOLE READING (all three lit, arrows Past→Present→Future).',['NEW READING','◀ SELECT ▶','—','REVEAL WHOLE'],'08_whole.png')

s=Scr()
s.rect(3,3,317,138,ORANGE,1.0)
cx,cy=160,13
for t in range(0,181,15):
    a=math.radians(t); b=math.radians(t+15)
    s.line(cx-14*math.cos(a),cy-5*math.sin(a),cx-14*math.cos(b),cy-5*math.sin(b),ORANGE,0.9)
    s.line(cx-14*math.cos(a),cy+5*math.sin(a),cx-14*math.cos(b),cy+5*math.sin(b),ORANGE,0.9)
s.dot(cx,cy,2.6,ORANGE)
for i,(n,rev,pos) in enumerate(READING): s.card(n,114+i*34,23,24,rev)
s.text(160,70,'JOY  →  SILENCE  →  THE LESSER RUIN',6.4,GREY,'c')
y=83
for ln in s.wrap('A season of shared joy has gone quiet. What you learn in that silence may decide whether the walls ahead confine you, or simply fall.',7,288)[:3]:
    s.text(160,y,ln,7,WHITE,'c'); y+=13
s.text(160,126,'PUSH ORANGE AGAIN TO CLOSE',6.4,ORANGE,'c')
frame(s.finish(),'9  The whole reading: one rule-based synthesis sentence linking Past → Present → Future (offline).',['NEW READING','—','—','CLOSE'],'09_synthesis.png')
print('done')
