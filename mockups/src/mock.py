# Tarot Oracle mockup renderer: draws OP-1 screens at true panel pixels (default panel 400x200 = 320x160 units x1.25)
import glob, os, math
from PIL import Image, ImageDraw, ImageFont, ImageEnhance
DECK = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'assets', 'cards', 'original', '')
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), '')
S = 1.25; SS = 4; K = S * SS          # units -> supersampled px
W, H = 400, 200
FONT = '/usr/share/fonts/truetype/google-fonts/ofl/montserrat/Montserrat[wght].ttf'
BLUE=(0x4D,0x9E,0xFF); GREEN=(0x00,0xED,0x95); WHITE=(255,255,255); ORANGE=(0xFF,0x3A,0x5D)
GREY=(0x7C,0x79,0x90); DIM=(0x45,0x43,0x52); LILAC=(0xDF,0xD9,0xFF)
ENC=[BLUE,GREEN,WHITE,ORANGE]
CW, CH = 88, 150                      # stored art, default-panel pixels (70.4 x 120 units)

_cache={}
def card_art(name, ncol=16):
    k=(name,ncol)
    if k in _cache: return _cache[k]
    im=Image.open(DECK+name+'.png').convert('RGBA')
    bg=Image.new('RGBA',im.size,(0,0,0,255)); bg.alpha_composite(im)
    q=bg.convert('RGB').resize((CW,CH),Image.LANCZOS).quantize(ncol,method=Image.MEDIANCUT,dither=Image.NONE).convert('RGB')
    _cache[k]=q; return q

def font(cap_units):
    # Montserrat cap height ~0.70 em; stands in for the OP-1 stock font (Text objects)
    f=ImageFont.truetype(FONT, max(4,int(round(cap_units*K/0.70))))
    try: f.set_variation_by_name('Medium')
    except Exception: pass
    return f

class Scr:
    def __init__(s):
        s.hi=Image.new('RGB',(W*SS,H*SS),'black'); s.d=ImageDraw.Draw(s.hi); s.bitmaps=[]
    def P(s,v): return v*K
    def line(s,x0,y0,x1,y1,c,w=1.0):
        s.d.line([s.P(x0),s.P(y0),s.P(x1),s.P(y1)],fill=c,width=max(1,int(round(w*K))))
    def rect(s,x0,y0,x1,y1,c,w=1.0):
        for a in [(x0,y0,x1,y0),(x1,y0,x1,y1),(x1,y1,x0,y1),(x0,y1,x0,y0)]: s.line(*a,c,w)
    def fill(s,x0,y0,x1,y1,c): s.d.rectangle([s.P(x0),s.P(y0),s.P(x1),s.P(y1)],fill=c)
    def dot(s,x,y,r,c): s.d.ellipse([s.P(x-r),s.P(y-r),s.P(x+r),s.P(y+r)],fill=c)
    def ring(s,x,y,r,c,w=1): s.d.ellipse([s.P(x-r),s.P(y-r),s.P(x+r),s.P(y+r)],outline=c,width=int(w*K))
    def text(s,x,y,t,cap,c,align='l'):
        f=font(cap); t=t.upper()
        wpx=s.d.textlength(t,font=f)
        X=s.P(x)-(wpx/2 if align=='c' else wpx if align=='r' else 0)
        asc=f.getbbox('H')[1]
        s.d.text((X,s.P(y)-asc),t,font=f,fill=c)
        return x+(wpx/K)*(0 if align!='l' else 1)
    def twidth(s,t,cap): return s.d.textlength(t.upper(),font=font(cap))/K
    def wrap(s,t,cap,maxw):
        out=[];cur=''
        for w in t.split():
            n=(cur+' '+w) if cur else w
            if cur and s.twidth(n,cap)>maxw: out.append(cur);cur=w
            else: cur=n
        if cur: out.append(cur)
        return out
    def card(s,name,x,y,wu,rev=False,dim=1.0):
        # card art written as native pixels (nearest downsample from the stored 96x164 like the runtime does)
        im=card_art(name)
        pw=int(round(wu*S)); ph=int(round(pw*CH/CW))
        im=im.resize((pw,ph),Image.NEAREST)
        if rev: im=im.rotate(180)
        if dim<1: im=ImageEnhance.Brightness(im).enhance(dim)
        s.bitmaps.append((im,int(round(x*S)),int(round(y*S))))
        return ph/S
    def back(s,x,y,wu,hu,c=DIM,acc=GREY):
        # face-down card: lines only (no image), lattice of diamonds
        s.rect(x,y,x+wu,y+hu,acc,1.0); s.rect(x+3,y+3,x+wu-3,y+hu-3,c,0.8)
        cx=x+wu/2; cy=y+hu/2
        for i in range(-4,5):
            s.line(x+3,cy+i*10-(wu-6)/2, x+wu-3, cy+i*10+(wu-6)/2, c,0.6) if False else None
        st=9
        for k in range(1,int((hu-6)/st)):
            yy=y+3+k*st
            s.line(cx-6,yy,cx,yy-4,c,0.7); s.line(cx,yy-4,cx+6,yy,c,0.7); s.line(cx+6,yy,cx,yy+4,c,0.7); s.line(cx,yy+4,cx-6,yy,c,0.7)
        s.ring(cx,cy,7,acc,0.9); s.dot(cx,cy,1.6,acc)
    def hints(s,labels,active=None,y=133,x0=8,step=79):
        for i,(lab) in enumerate(labels):
            if not lab: continue
            cx=x0+i*step
            c=ENC[i]
            if active is not None and i!=active: pass
            s.dot(cx+3,y,2.6,c)
            s.text(cx+9,y-3.2,lab,6.4,c)
    def toast(s,msg,c):
        w=s.twidth(msg,7)+18; x0=160-w/2
        s.fill(x0,56,x0+w,76,(0,0,0)); s.rect(x0,56,x0+w,76,c,1.2)
        s.text(160,62.5,msg,7,c,'c')
    def finish(s):
        img=s.hi.resize((W,H),Image.LANCZOS)
        for im,x,y in s.bitmaps: img.paste(im,(x,y))
        return img

def frame(img,caption,encl,fname):
    """OP-1-style presentation: screen at 3x nearest (each square = one panel pixel), encoders below."""
    Z=3; pad=40
    body=Image.new('RGB',(W*Z+pad*2,H*Z+pad*2+150),(214,216,220))
    d=ImageDraw.Draw(body)
    d.rectangle([pad-14,pad-14,pad+W*Z+14,pad+H*Z+14],fill=(18,18,20))
    body.paste(img.resize((W*Z,H*Z),Image.NEAREST),(pad,pad))
    yy=pad+int(139*S*Z)
    for x in range(pad,pad+W*Z,14): d.line([x,yy,x+6,yy],fill=(70,70,78),width=1)
    d.text((pad+W*Z-8,yy+8),'below here: OLED bottom margin, kept empty (Hundekraft safe area y 3..138)',font=ImageFont.truetype(FONT,15),fill=(95,95,105),anchor='ra')
    f=ImageFont.truetype(FONT,22); f2=ImageFont.truetype(FONT,17)
    for i,(c,lab) in enumerate(zip(ENC,encl)):
        cx=pad+W*Z*(i+0.5)/4; cy=pad+H*Z+70
        d.ellipse([cx-30,cy-30,cx+30,cy+30],fill=c if c!=WHITE else (245,245,245),outline=(90,90,95),width=3)
        d.text((cx,cy+48),lab,font=f2,fill=(40,40,45),anchor='mm')
    d.text((pad,pad+H*Z+128),caption,font=f,fill=(30,30,34))
    body.save(OUT+fname)

READING=[('Three of Cups',False,'PAST'),('The High Priestess',False,'PRESENT'),('The Tower',True,'FUTURE')]
