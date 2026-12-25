"""Pocket Siege. Original 12-second cel animation for the title screen.
Run with Python 3.11 + skia-python. Optional frame numbers (0..719) for pose checks.
Coordinates live in the garden until the camera reveals the pot.
"""
import skia as sk, math, sys, random, re
from math import cos,sin,pi,exp,sqrt,tau,radians
from pathlib import Path
from functools import lru_cache
from contextlib import contextmanager
out=Path(__file__).resolve().parents[2]/'Previews'/'PocketSiege'
out.mkdir(exist_ok=True,parents=True)
I='27203a';cream='fff9d8';honey='ffc539';teal='104449';lime='c8fa53';white='ffffff'
def cl(v):return max(0,min(1,v))
def E(a,b):v=cl((t-a)/(b-a));return v*v*(3-2*v)
def P(a,w):return exp(-((t-a)/w)**2)
def lerp(a,b,v):return a+(b-a)*v
@lru_cache(None)
def col(a):return 0xff000000+int(a,16)
def paint(a,w=0,alpha=1):
 p=sk.Paint(AntiAlias=True)
 if isinstance(a,str):p.setColor(col(a))
 else:p.setShader(a)
 p.setAlphaf(cl(alpha))
 if w:p.setStyle(sk.Paint.kStroke_Style);p.setStrokeWidth(w);p.setStrokeJoin(sk.Paint.kRound_Join);p.setStrokeCap(sk.Paint.kRound_Cap)
 return p
def grad(y,z,*cc):return sk.GradientShader.MakeLinear([(0,y),(0,z)],list(map(col,cc)))
def glow(x,y,r,a,opacity=1):
 g=sk.GradientShader.MakeRadial((x,y),r,[col(a),col(a)&0xffffff])
 c.drawCircle(x,y,r,paint(g,alpha=opacity))
@contextmanager
def at(x=0,y=0,rot=0,s=1,h=None):
 c.save();c.translate(x,y);c.rotate(rot);c.scale(s,s if h is None else h)
 yield
 c.restore()
@lru_cache(256)
def svg(s):
 q=sk.Path();d=iter(re.findall('[MLQCZ]|-?[.0-9]+',s))
 for v in d:
  if v=='Z':q.close();continue
  a=[float(next(d)) for _ in range(dict(M=2,L=2,C=6,Q=4)[v])]
  dict(M=q.moveTo,L=q.lineTo,C=q.cubicTo,Q=q.quadTo)[v](*a)
 return q
def art(q,f,w=0,line=I,a=1):
 if isinstance(q,str):q=svg(q)
 if f:c.drawPath(q,paint(f,alpha=a))
 if w:c.drawPath(q,paint(line,w,a))
def stroke(data,line,w,a=1):art(data,None,w,line,a)
def oval(x,y,w,h,f,b=0,o=I,a=1):
 r=sk.Rect.MakeXYWH(x-w,y-h,2*w,2*h)
 if f:c.drawOval(r,paint(f,alpha=a))
 if b:c.drawOval(r,paint(o,b,a))
def dot(x,y,w,f,b=0,o=I,a=1):oval(x,y,w,w,f,b,o,a)
def seg(x,y,l,m,o,w,a=1):c.drawLine(x,y,l,m,paint(o,w,a))
def line(pts,o,w,a=1):
 p=sk.Path();p.moveTo(*pts[0])
 for j in pts[1:]:p.lineTo(*j)
 stroke(p,o,w,a)
def ribbon(start,mid,end,o,w,a=1):
 p=sk.Path();p.moveTo(*start);p.quadTo(*mid,*end);stroke(p,o,w,a)
def leaf(x,y,r,k,f='74cb46',shadow='219353',edge=I):
 with at(x,y,r,k):
  art('M0 0 Q-52 -54 10 -103 Q47 -22 0 0Z',f,4 if edge else 0,edge)
  art('M0 -1 Q-6 -40 10 -100 Q39 -27 0 -1Z',shadow)
  stroke('M-1 -4 Q-6 -46 6 -78','e2fc83',2.5)
def star(x,y,r,f=cream,angle=0):
 with at(x,y,angle,r*.01):
  art('M0 -100 Q8 -8 70 0 Q8 8 0 100 Q-8 8 -70 0 Q-8 -8 0 -100Z',f)
def daisy(x,y,k,r=0):
 with at(x,y,r,k):
  for j in range(8):
   with at(rot=j*45):oval(0,-19,10,18,cream,1.6,'e9be6c')
  dot(0,0,13,'ff9b1e');oval(-3,-4,8,6,'ffeb66')
def eye(x,y,k,dx=0,dy=0,blink=1):
 with at(x,y,0,k,k*max(.04,blink)):
  oval(0,0,13,18,I);oval(dx-4,dy-7,5,6,white);dot(dx+4,dy+8,2,'85eaff')
def boot(x,y,r,s):
 with at(x,y,r,s):
  art('M-28 -60 L21 -61 L25 -36 C64 -38 81 -21 65 0 L-29 0Z',grad(-60,0,'b75330','652836'),6)
  art('M-32 -15 Q12 -8 73 -17 L74 -3 Q42 13 -32 4Z','48233b',5)
  stroke('M-31 -54 L21 -55','fac257',10)
  stroke('M30 -30 Q54 -30 56 -24','fa9c52',6)
def fist(x,y,r):
 with at(x,y,r):
  art('M-28 -2 Q-32 -33 -12 -34 Q-7 -46 6 -37 Q18 -44 25 -32 Q43 -26 30 -4 Q14 27 -14 24Z','a54f32',5)
  art('M-29 9 Q-43 -11 -29 -21 Q-14 -26 -5 -11 L10 -5 Q13 11 -6 14','eb8840',4)
  stroke('M-14 -30 L-18 -24 M1 -33 L-1 -25 M15 -30 L13 -22',I,3)
def arm(x,y,m,n,d,l):
 for o,w in [(I,44),('ffe5a3',33)]:ribbon((x,y),(m,n),(d,l),o,w)
 seg(x,y,lerp(x,m,.65),lerp(y,n,.65),I,55)
 seg(x,y,lerp(x,m,.65),lerp(y,n,.65),'149e93',44)
def shovel(x,y,r):
 with at(x,y,r):
  art('M-10 -170 L10 -170 L10 86 L-10 86Z','d9863c',5)
  seg(-4,-120,-4,35,'ffd374',4)
  art('M-39 -209 Q-50 -149 0 -140 Q50 -149 39 -209Z','ad532e',5)
  art('M-22 -190 Q-22 -163 0 -160 Q22 -163 22 -190Z',teal,4)
  art('M-62 60 Q0 37 62 60 Q80 144 0 181 Q-80 144 -62 60Z',grad(46,180,'cdf9df','6092a3'),6)
  art('M0 68 L9 122 L51 64 Q67 138 0 170Z','407088')
  art('M-63 78 Q-61 151 0 176 Q49 153 61 97 Q34 140 0 152 Q-41 130 -63 78Z','ebfff8')
  art('M-15 35 L15 35 L7 114 L-7 114Z','87b2b4',4)
  dot(0,56,5,cream)
def face(blink,mood,gaze):
 # In profile, tufts and cheeks follow the jaw. No mouth prop.
 art('M-93 -62 C-127 7 -113 48 -79 63 Q-87 101 -48 88 Q-23 125 0 103 Q32 145 56 89 Q93 107 94 62 Q130 52 98 -32Z',grad(-40,95,'bbcbc5','fff4cc'),6)
 oval(-3,-19,99,84,grad(-80,55,'ab4e37','ffa05d','ffce83'),5)
 oval(-89,1,25,30,'f39353',5);stroke('M-100 -4 Q-84 -20 -83 9','bb4f39',5)
 oval(-44,16,22,11,'f8734d');oval(82,10,14,8,'f8734d')
 for x in (-57,-46,-35):seg(x,14,x-4,21,'ffd09a',3)
 for i,x in enumerate((-21,65)):
  eye(x+gaze*5,-6,1.05 if not i else .88,3,0,blink)
  with at(x,-38-6*mood,(1-2*i)*(20-31*mood)):
   art('M-19 1 Q-13 -12 12 -7 Q25 -1 14 5 Q-2 0 -19 6Z','fff0cb',3)
 # smile is recessed inside the beard
 art('M-8 57 Q22 71 54 50 Q39 85 14 76 Q2 73 -8 57Z',I)

 art('M23 36 C-16 5 -35 60 -80 32 Q-51 96 23 50 Q77 84 108 28 C74 47 61 9 23 36Z',grad(28,66,'fffef0','ffe7ae'),4,'582f32')
 oval(24,21,30,21,grad(0,40,'ffcd7a','ec6844'),4,'94392b');oval(15,13,10,5,'ffecac')
def cap(flutter):
 art('M-130 -4 Q-102 -130 -25 -129 Q70 -144 104 -8Z',grad(-136,-20,'ffbd35','eb6323','b73821'),6)
 stroke('M-80 -61 Q-61 -115 -18 -118','ffd25a',9)
 art('M-128 -36 Q-48 -59 92 -47 L108 -19 Q-10 -34 -132 -5Z','087474',5)
 stroke('M-118 -34 Q-62 -53 85 -45','52d889',5)
 with at(-9,-125,flutter):
  leaf(0,0,40,.72,'c9ec48','69ad35');leaf(0,0,-67,.51)
 art('M-161 -1 C-129 -59 99 -44 164 -18 Q191 -3 156 12 C59 7 -12 -6 -146 26 Q-178 25 -161 -1Z',grad(-35,24,'ffca48','ff7924','b84425'),6)
 stroke('M-150 -3 Q-61 -47 143 -18','ffe97a',5)
 for i in range(17):
  x=-145+18*i;y=-16+.00095*(x-12)**2
  seg(x,y,x+7,y-.8,'fff09c',3.7)
 daisy(-80,-45,.87,15)
def keeper():
 # Planted foot, bending knee, trailing hips and delayed swing of hat and shovel.
 kick=sum(P(b+.006,.115) for b in kicks);prep=sum(P(b-.215,.125) for b in kicks)
 back=E(3.88,4.45)-E(10.3,11.3)
 bounce=sin(beat)
 with at(-382,0,0,1.12):
  oval(0,3,146,22,'442139',a=.41)
  seg(-24,-118,-41,-42,I,55);seg(-24,-118,-41,-42,'105565',43)
  boot(-44,-6,0,1)
  with at(20,-111,-45*kick+47*prep-8*back,1,1+.14*kick):
   line([(0,0),(10,38),(5,72)],I,53)
   line([(0,0),(10,38),(5,72)],'147071',40)
   boot(7,104,6+19*kick-9*prep,1.06)
  with at(-14*kick,-127+16*prep-7*kick+3*bounce-12*back,7*prep-17*kick-19*back):
   arm(43,-44,112,-36,94,-100-35*kick)
   fist(94,-100-35*kick,27)
   art('M-67 24 Q-97 -82 -32 -118 Q63 -110 76 12 Q43 54 -67 24Z',grad(-90,40,'19bda6','06777f','17415e'),7)
   art('M-18 -84 L-3 -89 L12 -38 L50 -45 L41 -99 L54 -92 L68 -13 L-5 -7Z','934035',4)
   dot(8,-33,6,honey);dot(53,-39,6,honey)
   stroke('M-65 -4 Q0 21 73 -14',I,18)
   with at(30,-1,-11):art('M-16 -9 L16 -9 L16 9 L-16 9Z',honey,4)
   with at(6,-161+7*prep-4*kick,5*bounce-14*prep+7*kick-8*back):
    face(1-max(P(.46,.063),P(3.95,.09),P(8.74,.08)),back,.8)
    with at(0,-55-9*kick,-4+5*prep-4*back):cap(10*sin(beat-1)-24*kick)
   arm(-54,-57,-128,-29,-112,-14)
   shovel(-114,-13,-22+9*kick-17*prep+8*back-30*P(3.62,.17)+25*P(3.98,.117))
   fist(-110,-12,20)
def seed(i,dead):
 a,b=[('ffd049','c55825'),('ff7059','b41244'),('a2ebff','4543c4'),('8cf3cc','188681')][i]
 art('M0 -58 C19 -50 55 -19 48 17 C40 62 -39 62 -48 17 C-55 -19 -19 -50 0 -58Z',grad(-40,53,a,b),5)
 if i==0:
  art('M-52 -13 Q-46 -57 0 -53 Q49 -53 53 -14 Q0 6 -52 -13Z','874138',5)
  for x in range(-36,37,18):oval(x,-29,6,10,'c87737')
 if i==1:
  oval(0,-34,37,14,'922143',4)
  for x in (-37,-26,29,38):oval(x,1-(x%3)*5,3,5,I)
 if i==2:leaf(0,-42,23,.54,'64e9fa','309acf')
 else:leaf(0,-44,24,.37);leaf(-2,-44,-56,.25)
 for x in (-19,19):
  if dead:seg(x-7,-1,x+7,13,I,6);seg(x+7,-1,x-7,13,I,6)
  else:eye(x,5,.6)
  oval(1.56*x,18,7,3,'ff9c73')
 stroke('M-5 17 Q0 24 6 17',I,3)
def burst(x,y,age,r,kind=0):
 if age<=0 or age>=1:return
 rng=random.Random(34+kind)
 for j in range(23):
  an=tau*j/23;v=r*(age*(2-age))*rng.uniform(.46,1.12)
  a=x+cos(an)*v;b=y+sin(an)*v*.81+age*age*r*.23
  f=rng.choice([honey,cream,'ff7b36',lime])
  if j%3:star(a,b,(1-age)*r*.13,f,age*135)
  else:dot(a,b,(1-age)*r*.049,f)
def flight():
 for i,b in enumerate(kicks):
  p=cl((t-b)/.52);u=E(b-.42,b-.17) if i else 1
  if i==0 and t>=10.51:p=0;u=E(10.62,11.39)
  if (t>b+.52 and (i or t<10.51)) or not u:continue
  x=lerp(-212,166,p);h=52+236*sin(pi*p)+44*(1-u)
  if p>0:
   for m in [13,6]:
    ribbon((x-min(110,p*388),-h+min(98,p*710)*cos(pi*p)),(x-min(46,p*194),-h+min(26,p*320)*cos(pi*p)),(x,-h),honey if m==13 else cream,m)
  oval(x,4,47-18*sin(pi*p),8,'5a2e39',a=.38)
  with at(x,-h,-8*sin(beat)+p*440,u*(1-.26*P(b-.026,.055)),u*(1+.16*P(b,.065))):seed(i,p>0)
  burst(-218,-67,(t-b)*3.8,115,i)
 for i,b in enumerate(kicks):
  if t<b+.52:continue
  u=1-E(3.93,4.24)
  if u:
   with at(170+[-49,47,0,0][i]*u,-46+[-2,0,-70,-144][i]*u,6*sin(t*38+i),u*.9):seed(i,False)
  burst(166,-68,(t-b-.52)*2,162,i)
def frond(x,y,d,k):
 with at(x,y,d,k):
  art('M0 0 Q-94 -68 -46 -137 L-42 -110 Q-35 -170 20 -208 Q57 -169 40 -105 L61 -124 Q73 -52 0 0Z',grad(-199,0,'d5f649','58bb39','147260'),6)
  art('M0 0 Q-22 -90 18 -195 Q5 -109 18 -66 L44 -94 Q42 -48 0 0Z','207852')
  stroke('M0 -6 Q-15 -96 14 -174','f1fe78',4)
def ancient():
 z=(E(3.88,4.62)+.10*P(4.62,.12)-.046*P(4.8,.10))*(1-E(10.06,10.74))
 if z<.001:return
 power=E(6.27,7.11)-E(7.125,7.23);blast=P(7.22,.135);shine=P(4.61,.36)
 with at(170,0,0,1):
  oval(5,2,186,24,'552939',a=.42*z)
  glow(0,-194,465,'fff993',.65*shine)
  with at(0,0,-3*sin(phase*3)+6*power-12*blast,z,z-.06*power):
   for j in range(7):
    a=(j-3)*32+6*sin(beat+j)
    frond(0,-42,a,.87+.13*cos(j)+shine*.28)
   art('M-121 0 Q-23 -55 -66 -301 L52 -292 Q15 -83 125 -4 L72 -15 L32 5 L-8 -19 L-48 3 L-55 -24Z',grad(-290,0,'296253','875131','502337'),7)
   stroke('M-46 -36 Q-3 -129 -33 -237 M35 -39 Q5 -111 17 -173','e0a045',6)
   for j in [-1,1]:
    with at(0,-130,0,j,1):
     art('M14 15 Q88 -4 124 -98 L180 -78 L145 -119 L152 -196 L117 -148 L68 -171 L102 -122 Q80 -50 10 -30Z','744134',6)
     leaf(136,-108,64,.81);frond(112,-82,16,.8)
     frond(48,-30,83+sin(beat)*5,.83)
     daisy(44,-42,.54);daisy(111,-57,.34)
   with at(12,-301+7*sin(beat*.5)+15*power,4*sin(beat*.5)+5*blast):
    glow(0,0,286,'fff875',.37+power*.48)
    for j in range(14):
     with at(rot=360*j/14+9*sin(phase*2)+power*27,s=1+sin(phase*6+j)*.042+shine*.15):
      art('M0 -53 Q-72 -127 0 -195 Q59 -143 0 -53Z',grad(-184,-77,'fff793','ffbd19','f45914'),6,'812f28')
      art('M0 -84 Q-24 -133 0 -165 Q-12 -121 0 -84Z','fff6a1')
    dot(0,0,111,'e66024',7)
    dot(0,0,99,grad(-85,88,'65314a','251a36','854335'),6,'ffac26')
    for j in range(24):
     a=j*tau/24+phase;dot(90*cos(a),90*sin(a),4.8,cream)
    with at(16,0,0,.87,1):
     for j in [-1,1]:
      with at(j*38,-2,-24*j):
       oval(0,0,19,26,'ff7822');oval(2,0,13,21,'ffff95')
       glow(0,0,36,'fff56e',.61)
       seg(-26,-21,21,-21,'552243',14)
     art('M-20 36 Q-2 26 23 36 L6 55 L-6 55Z','ffce47',3)
    art('M-82 -45 L-118 -131 L-47 -97 L-1 -194 L47 -99 L119 -132 L82 -45 Q0 -93 -82 -45Z',grad(-179,-47,'fffecd','ffc134','f17021'),7,'713235')
    art('M-25 -95 L0 -134 L26 -95 L0 -60Z','f33040',5,cream)
    star(-5,-107,16)
    if power>0:
     glow(92,-3,213*power,'ffd420',.99)
     dot(99,0,62*power,cream)
     for j in range(16):
      a=j*tau/16+phase;v=(1-power)*161+66
      star(99+cos(a)*v,sin(a)*v,power*22,honey)
 burst(138,-196,(t-4.26)/1.08,426)
def bug():
 if t<4.22 or t>10.9:return
 hit=E(7.47,7.89);b=sin(beat*2)
 with at(1294-362*E(4.88,6.32)+hit*126+1320*E(9.67,10.87),-157-22*b-230*sin(hit*pi)-436*E(9.65,10.86),-12+4*sin(beat)+645*hit,.34+.85*E(4.77,5.72)-.83*hit):
  oval(0,146+21*b,164,20,'2c1428',a=.41*(1-hit))
  for j in (0,1):
   with at(65+45*j,-23,10+sin(beat*8+j)*28,.77,1):
    art('M0 0 C160 -330 362 -104 0 0Z','a1fcff',5,'155978',.84)
    stroke('M0 0 Q131 -135 198 -140','fffff3',5)
  for j in range(3):
   x=-51+j*70
   line([(x,32),(x+34,70),(x+36+32*cos(beat*2+j),124+21*sin(beat*2+j))],I,18)
  art('M-102 56 Q-100 -152 47 -130 L62 -164 L79 -131 Q193 -98 207 38 L237 63 Q89 30 54 95Z',grad(-138,81,'ef5d9e','862d8f','391653'),9)
  art('M-93 46 Q21 -74 154 -75 Q124 -126 57 -128 Q-10 -118 -93 46Z','f16ea6')
  for i in range(3):oval(38+56*i,-4-13*sin(i*1.7),20,26,'361d52',4,'ba4694')
  art('M-164 90 Q-233 142 -217 12 Q-193 74 -149 32Z','ffca83',8)
  art('M-167 -48 C-231 -46 -285 -135 -225 -225 Q-224 -171 -193 -155 L-168 -190 Q-175 -134 -142 -129 L-123 -150 L-124 -65Z',grad(-192,-51,'b28ced','562679','341940'),9)
  stroke('M-226 -177 Q-242 -122 -200 -99','fff4cb',6)
  oval(-78,0,121,112,grad(-106,90,'8b3f9e','442460','271539'),8)
  for x in (-153,-62):
   with at(x,-7,-26 if x==-62 else 27,.75 if x<-100 else 1):
    oval(0,0,33,43,'ff4a32',7,I)
    if hit<.14:
     oval(-4,1,22,27,'ffdf46');oval(-11,3,8,22,I)
     seg(-39,-31,41,-31,I,26)
    else:
     seg(-21,-22,21,22,cream,10);seg(21,-22,-21,22,cream,10)
  art('M-168 45 Q-126 63 -53 37 Q-57 98 -129 82Z',I)
  art('M-157 53 L-140 68 L-135 54 L-118 72 L-105 52 L-92 65 L-78 48Z',cream)
  stroke('M-169 -74 Q-97 -133 -32 -87','ee73bf',8)
  if hit>.8:
   for j in range(3):
    a=phase*5+j*tau/3;star(169*cos(a),-258+24*sin(a),31,honey)
def shot():
 p=cl((t-7.105)/.38)
 if 0<p<1:
  with at(284+502*p,-302+140*p,16):
   glow(0,0,221,'ffb616')
   art('M-338 0 L-73 -36 L-114 -62 Q81 -77 69 0 Q58 77 -142 52 L-82 29Z','ff7921')
   art('M-251 0 Q24 -78 49 -8 Q65 57 -251 0Z',cream)
   dot(0,0,47,'fffedd',9,honey)
   star(0,0,109,white,p*180)
 burst(764,-161,(t-7.49)*1.2,520)
 if 7.49<t<8.54:
  age=t-7.49
  glow(751,-162,591,'ffe697',cl(1-age*1.45))
  for j in range(12):
   a=j*tau/12;v=90+184*age;sz=(1-cl(age))*(81+33*sin(j*71))
   dot(756+v*cos(a),-160+v*sin(a),sz,'fff9d3',4,'f7b552')
def snail():
 with at(1590,-14+8*sin(beat),0,1.1):
  oval(0,5,300,32,'522332',a=.42)
  art('M-116 -171 Q-144 -364 -274 -311 Q-362 -273 -264 -165 Q-188 -118 -251 -20 Q-42 48 287 -20 Q140 -73 137 -160Z',grad(-270,-5,'f0fa84','8fbd47'),13)
  for i in (-1,1):
   x=-212+74*i;y=-395+23*i+18*sin(beat*.5+i)
   seg(-198+40*i,-280,x,y,I,28);seg(-198+40*i,-280,x,y,'c5ef55',18)
   dot(x,y,49,cream,10);eye(x-16,y+4,1.44,0,1,1-P(9.87,.112))
  stroke('M-291 -233 Q-264 -207 -248 -237',I,9)
  dot(31,-242,216,grad(-460,-30,'ffe2a5','f88a47','ab333e'),15)
  pts=[]
  for i in range(160):
   a=i*.085;d=i*1.28;pts.append((31+d*cos(a),-242+d*sin(a)))
  line(pts,'a33a40',28);line([(x,y-8) for x,y in pts],'ffcb65',9)
def pot():
 # A lip of soil fills the horizon on the close lens.
 oval(418,1904,2441,237,'17484b',a=.34)
 art('M-1010 241 L1882 241 L1462 1781 Q439 2011 -614 1772Z',grad(218,1860,'642632','d15032','f98640','d35930'),26,'592133')
 art('M-962 504 Q72 700 1790 452 L1681 839 Q381 1064 -873 830Z','a73d2a')
 stroke('M-812 1065 Q440 1291 1608 1065','ffb350',43)
 stroke('M-786 1145 Q440 1371 1583 1145','ffd47a',14)
 art('M-1130 0 Q-1035 -219 1946 -62 L1991 380 Q1920 615 457 610 Q-1033 597 -1117 460Z',grad(-50,590,'ffb95b','ff8d43','df5128'),32,'602038')
 oval(430,0,1560,166,'ffa354',23,'902e24')
 oval(430,0,1504,131,grad(-134,126,'432330','6a3030','aa5234'))
 stroke('M-1018 226 Q54 438 1912 214','ffcc79',28)
 for j in range(17):
  x=j*164-887;dot(x,440-(x-422)**2*.000058,32,'ffbc56')
 for j in (0,1):
  with at(440,882,0,1 if j else -1,1):
   stroke('M0 29 Q-170 77 -313 -63','ffcd62',13)
   for k in range(3):leaf(-108-84*k,26-23*k*k,-37,1.24,'ffdf76','ffb453',None)
 daisy(440,881,4.2)
 for j in range(32):
  x=-884+87*j
  if -46<x<304 or 498<x<960:continue
  with at(x,-99,0,.56+.12*cos(j*18)):
   for k in range(4):
    leaf(0,0,-56+k*35+10*sin(phase*3+j),.47+.27*sin(43*k+j),'65b84c','208055','235042')
   if j%4==2:daisy(6,-42,.43,j*64)
 for j in range(31):
  x=-1001+j*96
  if x< -710 or x>1250:
   leaf(x,-57,-23+31*sin(phase*2+j),1.6+.83*sin(j*423))
 if t>7.4:
  with at(1220*(1-E(7.58,8.48)),0):snail()
 for i in range(3):
  x=-924+128*i
  h=628+221*sin(i*4+phase*.9)
  d=157*cos(i*6+phase)
  ribbon((x,-24),(x-80,-320),(x+d,-h),'427039',30)
  leaf(x,-126,-59+60*i,2.42)
  daisy(x+d,-h,3.45,i*18+15*sin(phase*3))
 rng=random.Random(555)
 for j in range(194):
  x=rng.uniform(-1030,1850);y=rng.uniform(-102,122)*sqrt(max(0,1-((x-430)/1490)**2))
  oval(x,y,rng.uniform(3,18),rng.uniform(2,6),rng.choice(('582c32','ffbc61','431d2d')),a=.56)
 for x in range(-950,1760,139):
  if -737<x<335:continue
  for j in range(3):leaf(x,33,35*(j-1)+9*sin(phase*4+j+x),.31+.13*cos(x*j))
def landscape(wide,slide):
 rng=random.Random(732)
 c.drawRect(sk.Rect.MakeWH(1440,810),paint(grad(0,700,'368bab','8fe2d4','fff4a3','ffdfa0')))
 sunx=998-slide*.08
 glow(sunx,229,589,'fffba3',.96)
 dot(sunx,214,97,cream,a=.84)
 for j in range(5):
  x=129+300*j-20*cos(phase)-slide*.12
  with at(x,145+50*sin(j*8),0,.65):
   art('M-154 0 Q-141 -30 -72 -26 C-70 -137 44 -138 57 -60 Q132 -88 141 -18 Q234 -15 241 0Z',cream,a=.79)
 for i,f in enumerate(('67bdaa','339c87','157675')):
  for j in range(14):
   x=j*152-265-(.09+.091*i)*slide
   oval(x,730-128*wide+44*cos(j*67)+50*i,212,234+60*sin(j*38),f)
   if i==2:
    with at(x,620-wide*141+62*sin(j*73),0,rng.uniform(.54,1.1)):
     art('M-17 111 Q0 -29 -84 -138 L-10 -72 L14 -204 L32 -82 L70 -114 Q14 -53 18 120Z','28656b')
     for n in range(6):oval(47*cos(n*27),-161+55*sin(n*47),62,79,rng.choice(['3aa780','49b77b','64bf6b']))
 # the canopy frames the scene without fighting the buttons
 for side in (-1,1):
  with at(737+side*(689+179*wide)-slide*.19,167,0,-side,1):
   art('M-224 450 L-180 -320 L509 -230 Q164 -75 100 48 L39 119 L87 48 Q60 289 167 498Z',grad(-126,435,'16394b','28655c'))
   for j in range(74):
    x=rng.uniform(-150,545);y=-212+235*exp(-x/276)+rng.uniform(-78,41)
    oval(x,y,54+rng.random()*81,53+rng.random()*55,rng.choice(['13545d','28775e','489549','83b53f']))
   for j in range(26):
    x=rng.uniform(25,494);y=-139+240*exp(-x/236)
    leaf(x,y+14,193+24*sin(j+phase*2),rng.uniform(.6,1.2),'54a744','28855e',None)
   for j in range(19):
    leaf(rng.uniform(-70,149),630,31*sin(j*3)+8*sin(phase*2+j),rng.uniform(2.3,5.5),'167363','09505a',None)
 for i in range(6):
  with at(1080+i*85-slide*.08,-100,25+sin(phase)*4):
   c.drawRect(sk.Rect.MakeWH(24+23*sin(i),1140),paint('fff9b3',alpha=.14))
 for j in range(40):
  x=rng.uniform(0,1440)+58*sin(phase+j)-slide*.16;y=430+215*cos(phase*2+j*21)
  glow(x,y,18,cream,.5);dot(x,y,2+sin(phase*4+j),cream)
 # outdoor potting bench
 with at(0,lerp(893,681,wide)):
  c.drawRect(sk.Rect.MakeWH(1440,290),paint(grad(0,146,'f2984d','ffbd6c')))
  for j in range(52):
   y=rng.uniform(7,176);x=rng.uniform(-53,1320)
   seg(x,y,x+rng.uniform(24,165),y,'bd5b2f',2,a=.47)
def render(n):
 global c,t,beat,phase,kicks
 t=n/60;phase=t*tau/12;beat=phase*16;kicks=[1.125,1.875,2.625,3.375]
 canvas=sk.Surface(1440,810);c=canvas.getCanvas()
 kick=sum(P(b+.037,.06) for b in kicks)
 fill=E(3.42,4.98);push=E(4.98,5.79);duel=E(5.95,6.76)
 grow=E(3.81,4.62);fire=P(7.45,.32)
 wide=E(7.98,8.94)*(1-E(10.55,11.93))
 reset=E(10.51,10.98)
 focus=-216+85*E(.28,3.67)+290*fill+786*push-405*duel+18*fire
 focus=lerp(focus,430,wide)
 if reset:focus=lerp(focus,-216,reset*(1-wide))
 lens=0.938+.022*cos(phase*3)-.05*kick-.148*fill+.23*push-.379*duel
 lens=lerp(lens,0.96,reset)
 zoom=exp(lerp(math.log(lens),math.log(.164),wide))
 shake=9*P(4.48,.12)+6*kick+16*P(7.54,.116)
 sx=1004+shake*cos(t*71);sy=lerp(641+shake*sin(t*86)+41*push*(1-duel),414,wide)
 landscape(wide,focus+218)
 dark=(E(3.55,4.07)-E(8.07,8.8))*.62
 if dark:c.drawColor(sk.ColorSetARGB(int(255*dark),37,15,77))
 if 3.5<t<8.8:
  for j in range(34):
   with at(1003,386,360*j/34+phase*20):
    art('M-36 -1255 L0 -243 L62 -1243Z','ffe594',a=dark*(.21+fire*.36))
 with at(sx,sy,0,zoom):
  c.translate(-focus,0)
  with at(430,0,0,1+.6*(1-wide),1+.75*(1-wide)):
   c.translate(-430,0)
   pot()
  keeper()
  flight()
  burst(-510,-4,(t-3.97)*2.8,187)
  if 3.97<t<4.43:
   for j in range(3):
    a=cl((t-3.97-.041*j)*3.4)
    if a>0:star(-510+718*a,-9-54*sin(pi*a),31*(1-a),honey,j*17)
  ancient();bug();shot()
  burst(170,-80,(t-10.4)*1.6,425)
  # a canopy of petals scattering on impact
  if 7.49<t<10.51:
   for j in range(37):
    a=t-7.49;v=j*125
    x=720+620*a*sin(v);y=-167-a*(440+457*cos(v))+a*a*312
    if y<0:leaf(x,y,a*570+j,.38,'ffd632','ffa218',None)
 if t>=7.49 and t<7.65:c.drawColor(sk.ColorSetARGB(int(196*P(7.49,.062)),255,254,205))
 if wide:
  for j in range(2):
   x=586+j*729
   for k in range(7):
    leaf(x+45*k,856,25*cos(k+j*31)+4*sin(phase*2+k),1.7+sin(j+k),'7ac446','148c60',None)
   daisy(x+96,771,1.9,15*sin(phase))
 for x,j in [(0,1),(1440,-1)]:
  with at(x,824,0,j,1):
   for q in range(8):leaf(q*43,74,26*sin(q)+5*sin(phase*3+q),1.95+.77*sin(q*4),'187f61','114d4a',None)
   daisy(138,4,1.33,9*sin(phase*3))
 img=canvas.makeImageSnapshot().encodeToData(sk.EncodedImageFormat.kJPEG,89)
 (out/f'garden_{n+1:04d}.jpg').write_bytes(bytes(img))
if __name__=='__main__':
 if len(sys.argv)>1:
  for a in sys.argv[1:]:render(int(a))
 else:
  import multiprocessing
  with multiprocessing.Pool(5) as pool:pool.map(render,range(720))
