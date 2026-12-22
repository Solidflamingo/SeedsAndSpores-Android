"""Grow each of the map's tower records from a family and a botanical silhouette."""
from pathlib import Path
import json
tools=Path(__file__).resolve().parent
source=(tools/'garden_mesh.py').read_text()
exec(source.split('# Oversized')[0].replace("    mesh.update()","    mesh.update()\n    for f in mesh.polygons: f.use_smooth=True"))
exec('def leaves'+source.split('def leaves')[1].split('for j,name')[0])
out=tools.parents[1]/'Exports'/'Sprouts'
out.mkdir(exist_ok=True)
data=tools.parent/'Content'/'Data'
units=json.loads((data/'Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
display=json.loads((data/'Botanical Display Names.json').read_text(encoding='utf-8-sig'))['towers']
rose='ef5363';pink='ffc2cc';plum='592762';orange='fa7923';lilac='b777fe'
sky='72d4ff';blue='365fe6';white='fffbe2';yellow='ffd632';mint='35cba1';wine='941b49'
peach='ffaf64';jade='258456';tangerine='ed4618';purple='7136a9'
# Variant, head, petal accents. Petals rise asymmetrically above the eyes.
forms={}
def group(names,style,c,h):
    for key in names.split(): forms[key]=(style,c,h)
group('Amethyst','cap',purple,lilac)
group('Opal','shell','cc9668',cream)
group('Ruby','poppy','ed2923',orange)
group('Emerald','oak',leaf,lime)
group('Aquamarine','pond',mint,sky)
group('Diamond','star',white,'d5eacc')
group('Sapphire','bell',blue,sky)
group('Topaz','sun',yellow,orange)
group('h015 h04Y','bat','331d47','9354a4')
group('h01O h02U','star',cream,'eb977c')
group('h01N','cup','402746','a26686')
group('h01B h02W','lotus',pink,rose)
group('h018 h02L','vine',mint,sky)
group('h03X','cup','82bc54','ecffa4')
group('h040','passion',blue,white)
group('h017 h02P','cluster',pink,white)
group('h029','spider','ed2622',peach)
group('h01A h02O','fern','a8cfc0',white)
group('h016 h05E','ball','e73935',orange)
group('h019','lotus',white,cream)
group('h014 h02K','shoe',yellow,wine)
group('n000','bird',orange,blue)
group('n00C','thorn',rose,red)
group('n002','passion',purple,lilac)
group('n004 h053','iris',lilac,blue)
group('n008','hood',purple,blue)
group('n00E','horn',tangerine,yellow)
group('n001','dew',wine,rose)
group('n009','cup',white,sky)
group('n003','lotus',white,pink)
group('n00A','cluster',cream,white)
group('n00F h041','vine',blue,sky)
group('n005','bat',white,'d5efaf')
group('h04Z h04W h03Z','tree',pine,leaf)
group('hatw h051 h050 h05A','star',white,'badca3')
group('h059 h04V','horn',wine,cream)
group('h04U h02V h04S h03Y','fern',jade,lime)
group('h056 h055','iris',purple,pink)
group('h05D','lotus',sky,blue)
group('h04T h035','vine',lime,cream)
group('e006','spider',orange,yellow)
group('h058 h02Q h05F','lotus',rose,pink)
group('h02J','ball',rose,wine)
group('h05C','hood',white,cream)
group('h05G','star',pink,white)
group('h033','fern','92bc9d',cream)
group('h02M h05B','sun',lilac,pink)
group('h02R','sun',yellow,leather)
group('h057','lotus',cream,pink)
group('h052','poppy',blue,sky)
group('h04X','bell',blue,lilac)
group('h054','vine',sky,blue)
group('h02N','hood',orange,yellow)
group('h04A','rafflesia','bd3920','ffd09f')
def face(z,b,body):
    # Tilt the gaze towards the camera.
    oval(body,(8,0,z),(b,b*1.06,b),n=14)
    for k in (-1,1):
        y=k*b*.42
        oval('2d1f29',(8+b*.81,y,z+b*.42),(4,4.3,6.6),(0,-.45,0))
        oval(white,(10+b*.83,y+.9,z+b*.53),(1.6,1.6,1.8),n=7)
        oval('ec8c73',(8+b*.72,y*1.52,z+b*.19),(2.3,4.2,2.5),n=7)
    for k in (-1,1):
        rod(dark,(8+b,0,z+b*.12),(7+b,k*4,z+b*.18),1.25)
def petal(z,i,n,r,c,tilt,width,depth=8):
    a=i*tau/n+random.uniform(-.05,.05)
    oval(c,(r*cos(a)-4,r*sin(a),z+random.uniform(-2,2)-6*cos(a)),(r*.84,width,depth),(random.uniform(-.13,.13),-tilt,a),n=9)
for key,unit in units.items():
    if key=='n00H': continue
    family=unit['family'] or key
    style,c,h=forms[family]
    rank=['Chipped','Flawed','Normal','Flawless','Perfect','Great'].index(unit['grade']) if unit['grade'] else 4
    random.seed(key)
    z=66+rank*6
    rim=['89644b','a07253','92b969','7cc6d9','f0ae45','faec9b'][rank]
    ring('655043',0,56,10,n=9)
    ring(rim,8,57,6,n=9)
    ring('48352c',14,50,8,n=9)
    leaves(26,27)
    rod(leaf if style not in ('tree','oak') else leather,(0,0,18),(0,0,z),16,11)
    for k in (-1,1):
        oval(leaf,(0,k*28,z-19),(11,25,9),(k*.5,0,0))
        oval(lime,(1,k*31,z-13),(5,19,5),(k*.5,0,0))
    face(z,26,{'cap':'ffdfb0','shell':cream,'sun':'a95b24','oak':'ac7141','tree':'ab7343','rafflesia':'ed9661','pond':mint}.get(style,'b0d557'))
    top=z+20
    if style in ('cap','shell'):
        piece(c,(-7,0,top),[(-9,32),(-5,48),(1,49),(9,45),(21,33),(29,18),(31,6)],16,rot=(0,-.38,0))
        piece(h,(-7,0,top),[(-7,46),(-4,50),(-1,49)],16,rot=(0,-.38,0))
        for j in range(7):
            a=j*tau/7
            if style=='cap':
                oval(h,(-14+29*cos(a),29*sin(a),top+22+11*cos(a)),(6,6,4))
            else:
                oval(h,(-17+28*cos(a),28*sin(a),top+14+6*cos(a)),(21,15,7),(0,-.38,a))
    elif style in ('tree','oak','cluster','ball','pond'):
        for j in range(15):
            a=j*2.4;r=math.sqrt(j/15)*37
            x=r*cos(a);y=r*sin(a);p=(x-8,y,top+26-r*.65-x*.4)
            b=17 if style in ('oak','tree') else 12
            oval(c if j%3 else h,p,(b,b,b*.93),n=9,rough=.11)
            if style=='cluster' or style=='ball':oval(yellow,(p[0]+2,y,p[2]+10),(3,3,3),n=6)
        if style=='oak':rod(leather,(-12,0,top+20),(-21,4,top+52),5,3)
    elif style in ('bell','vine','horn','hood'):
        for j in range(4 if style=='vine' else 3):
            a=tau*j/3+.7;x=29*cos(a)-10;y=29*sin(a);b=top+8+j*7
            rod(jade,(-6,0,z),(x,y,b+8),4,3)
            piece(c,(x,y,b),[(-11,22),(-6,17),(8,13),(17,9),(19,3)],12,rot=(0,.4,a))
            for q in range(5):
                oval(h,(x+16*cos(q*tau/5),y+16*sin(q*tau/5),b-9),(6,6,5),n=7)
    elif style in ('iris','bat','bird','shoe'):
        for k in [-1,1]:
            for j in range(3):
                oval(c if j!=1 else h,(-8,k*(17+8*j),top+13-j*5),(13,11,32),(-k*(.25+.42*j),-.5,0))
            if style=='bat':
                rod(h,(-3,19*k,top),(-9,k*51,z-11),1.6)
                rod(h,(-10,k*48,z-9),(-6,k*42,z-30),1.4)
        oval(h,(-14,0,top+16),(12,16,28))
    else:
        n={'sun':17,'poppy':6,'rafflesia':5,'star':9,'cup':6,'lotus':12,'fern':13}.get(style,10)
        for j in range(n):
            width=min(23,110/n)
            petal(top,j,n,29,c if j%3 else h,.34 if style!='lotus' else .63,width)
            if style in ('spider','passion','dew','thorn'):
                a=tau*j/n
                end=(-8+46*cos(a),46*sin(a),top+24-13*cos(a))
                rod(h,(-5,0,top),end,1.7)
                oval(yellow if style!='dew' else rose,end,(4,4,4),n=6)
            if style=='rafflesia':
                a=tau*j/n
                for s in [-.18,.18]:
                    oval(h,(-4+37*cos(a+s),37*sin(a+s),top+10-6*cos(a)),(4,4,3),n=6)
        if style=='lotus':
            for j in range(8):petal(top+9,j,8,18,h,.88,10)
        oval(dark if style in ('poppy','sun') else yellow,(-6,0,top+9),(18,18,10))
    for i in range(rank):
        a=(i-(rank-1)/2)*.38
        oval(rim,(53*cos(a),53*sin(a),18),(6,6,6),n=7)
    save('SM_Sprout'+key)
# Three expressive pest silhouettes
for i in range(3):
    c=[wine,teal,orange][i]
    for j in (-1,1):
        for k in (-1,1):
            oval(dark,(k*14,j*17,9),(12,8,9))
    oval(c,(-12,0,25),(29,25,24),n=14)
    if i==0:
        for j in range(8):
            a=tau*j/8
            oval(dark,(-12+20*cos(a),16*sin(a),41),(5,5,5))
    if i==1:
        for j in [-1,1]:
            oval(sky,(-14,j*31,37),(17,29,6),(j*.48,0,0))
    if i==2:
        for j in range(4):
            oval(lime,(-17-j*13,0,23),(16,20-j*2,21-j*2))
    face(31,22,'e3a474')
    for j in [-1,1]:
        rod(dark,(9,j*10,45),(13,j*19,65),2)
        oval(c,(13,j*19,65),(5,5,5))
    save('SM_Pest'+str(i))
(out/'palette.txt').write_text(' '.join(palette))
assert len(palette)<=256
stage=(tools/'garden_detail.py').read_text().split('# Studio portraits for the command panel')[1]
exec(stage.replace("('SM_Keeper','SM_Flora','SM_Briar')","('SM_Sprout','SM_Pest')").replace("else .64","else .74").replace("else 1.52","else 1.78").replace("scene.cycles.samples=5","scene.cycles.samples=3").replace("=192","=128"))

