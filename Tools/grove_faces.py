"""Mature garden spirits. Sculpt in a plane tilted up toward the game camera.
The small nursery portraits deliberately keep the simpler baby expression.
"""
from mathutils import Matrix
# Assign by botanical identity, with the same identity for an evolved form.
spirits={}
def cast(ids,role,aspect,gaze,mouth,detail,roll=0):
    for code in ids.split():
        assert code not in spirits
        spirits[code]=(role,aspect,gaze,mouth,detail,roll)

cast('Emerald','warden',1.10,'stern','moustache','bark',-.04)
cast('Amethyst','seer',.90,'cyclops','smirk','moon',.17)
cast('Aquamarine','skipper',1.21,'frog','laugh','spots',-.14)
cast('Diamond','lynx',1.06,'closed','cat','ears',.08)
cast('Opal','librarian',1.06,'specs','pout','tassels',-.09)
cast('Ruby','bandit',1.04,'fierce','tooth','mask',.14)
cast('Sapphire','singer',.86,'dream','sing','lashes',-.22)
cast('Topaz','sunny',1.1,'joy','laugh','freckles',.18)
cast('h015 h04Y','fruitbat',1.12,'fiery','fang','bat',-.13)
# Bloodroot has a real disc of stamens instead of a character face.
faceless={'h01O','h02U'}
cast('h01N','dusk',1.02,'dream','pout','veil',-.12)
cast('h01B h02W','monk',1.02,'closed','serene','lotus')
cast('h018 h02L','gecko',1.23,'lizard','tongue','horns',.21)
cast('h03X','beetle',1.1,'beady','fang','feelers',-.24)
cast('h040','astrolabe',1,'core','none','solar')
cast('h017 h02P','poet',.99,'wistful','smirk','floral',.13)
cast('h029','spider',1.12,'six','fang','mask',-.13)
cast('h01A h02O','wind',.93,'stern','beard','silver',.04)
cast('h016 h05E','comet',1.06,'fiery','laugh','blaze',-.25)
cast('h019','eclipse',1,'core','none','moon')
cast('h014','duck',1.16,'side','bill','freckles',-.19)
cast('n000','crane',.92,'bird','beak','plume',.13)
cast('n00C','lion',1.09,'stern','cat','sun',.05)
cast('n002','dial',1,'core','none','violet')
cast('n004','fencer',.9,'knight','none','helm',-.08)
cast('n008','shade',.86,'glow','none','hood',.19)
cast('n00E','herald',1.1,'joy','trumpet','tassels',.18)
cast('n001','sticky',1.12,'big','tongue','spots',-.21)
cast('n009','luna',1,'dream','serene','moon',.37)
cast('n003','jewel',1,'core','none','amber')
cast('n00A','sage',1.08,'specs','beard','silver',.06)
cast('n00F','viper',1.12,'lizard','snake','mask',-.22)
cast('n005','wisp',.78,'glow','sing','veil',.26)
cast('h04V','gobbler',1.24,'beady','chomp','spots',-.11)
cast('h04Z','thorn',1.07,'fierce','buck','bark',.16)
cast('h04W','pine',.9,'closed','beard','bark',-.05)
cast('h03Z','wyvern',1.16,'lizard','fang','horns',.09)
cast('h035','panda',1.15,'big','cat','mask',.15)
cast('h04U','kiss',.86,'joy','pout','freckles',.31)
cast('h059','ogre',1.21,'cyclops','chomp','bark',.02)
cast('h02K','slipper',.92,'side','smirk','lashes',.21)
cast('h056','dancer',.91,'dream','smirk','floral',-.19)
cast('h053','shogun',1.17,'knight','none','horns',.1)
cast('h05D','ripple',1,'core','none','aqua')
cast('h057','prince',1.14,'frog','pout','lotus',.04)
cast('h058','dahlia',1,'core','none','solar')
cast('h05F','protector',1.18,'stern','beard','helm')
cast('h02Q','romance',1.04,'closed','pout','floral',.3)
cast('h05C','whisper',.81,'glow','none','moon',-.25)
cast('h02N','lantern',1,'core','none','amber')
cast('h04X','snooze',.98,'dream','sing','spots',.42)
cast('h02J','rooster',.95,'fierce','bill','blaze',.16)
cast('h05A','constellation',1,'core','none','moon')
cast('h05G','bride',.91,'closed','serene','veil',-.18)
cast('h033','dust',1.1,'beady','moustache','silver',.18)
cast('h02V','imp',1.15,'cyclops','tooth','ears',-.08)
cast('h03Y','fan',1,'core','none','aqua')
cast('h04S','ancient',1.2,'stern','moustache','horns',-.05)
cast('h04T','summit',.94,'knight','none','sun')
cast('h054','lark',.9,'bird','bill','plume',-.12)
cast('h041','mite',1.04,'specs','buck','feelers',.16)
cast('h051','nocturne',1.07,'glow','smirk','bat',.22)
cast('e006','torch',.97,'fiery','tooth','blaze',.25)
cast('hatw','pinwheel',1,'core','none','aqua')
cast('h050','sprite',.94,'big','cat','lashes',-.23)
cast('h02M','frost',1,'core','none','violet')
cast('h02R','scout',1.03,'side','tooth','freckles',-.19)
cast('h04A','maw',1.12,'none','maw','spots',.11)
cast('h052','yeti',1.18,'beady','buck','ears',-.15)
cast('h055','pixie',.91,'wistful','cat','horns',.17)
cast('h05B','nova',1.1,'joy','sing','sun',-.28)
cast('n00H','regent',1.08,'stern','beard','bark',.035)
assert {u['family'] or code for code,u in units.items() if code not in faceless}==set(spirits)

tan='ffdc98'; charcoal='211730'; pearl='fffce3'; berry='ff6b79'; ember='ff4f23'
ice='96fff4'; honey='ffbd38'; mulberry='631b40'; bark='703520'; dusk='432764'
def face(p,r,c,mood=0,wide=1):
    if young:
        return nursery_face(p,r,c,mood,wide)
    role,width,gaze,smile,accent,tilt=spirits[family]
    # Face axes: normal, horizontal, vertical. Slight three quarter tilt.
    R=Euler((tilt,-.73,.105)).to_matrix()
    base=V(p)+V((r*.19,0,r*.04))
    r*=1.12 if family in grades_by_family else 1.19
    if role in ('warden','seer','librarian','skipper','singer'):
        base+=V((r*.16,0,r*.03))
    if role=='warden':base+=V((8,0,0))
    if role=='librarian':base+=V((4,0,-1))
    if role=='sticky':base+=V((6,0,-3))
    if role=='lynx':base+=V((4,0,0))
    if role=='skipper':base+=V((4,0,1))
    if role=='crane':base+=V((2,1,1))
    body={'fencer':'312a5f','shogun':ink,'wisp':'374374','shade':ink,'whisper':'33506c','fruitbat':'67307e','spider':'6c223c','comet':'ed5338','dusk':mulberry,'seer':'c399ef','ripple':teal,'bandit':'832439','panda':cream,'gecko':'49cf96','skipper':'2dbfb2','warden':'ad5d2b','librarian':'ffdfb1','singer':'8673dc','sunny':'cd6a20','lynx':cream,'gobbler':'d73b47','viper':'51bc98','poet':'e7879b','sticky':'a4d845','sage':straw}.get(role,c)
    def pos(y,z,x):return base+R@V((x,y,z))*r
    def ball(col,y,z,x,a,b=None,d=None,angle=0,n=10):
        rot=(R@Matrix.Rotation(angle,3,'X')).to_quaternion()
        oval(col,pos(y,z,x),((d or a)*r,a*r,(b or a)*r),rot,n=n)
    def stroke(col,coords,w,end=None):
        stalk(col,[pos(*pt) for pt in coords],r*w,r*(end if end!=None else w))
    def point(col,A,B,b,t=.005):
        rod(col,pos(*A),pos(*B),b*r,t*r)
    def gem(col,y,z,x,s):
        piece(col,pos(y,z,x),[(-.5*s*r,.06*s*r),(.06*s*r,s*r),(.92*s*r,.05*s*r)],6,rot=V(R.col[0]).to_track_quat('Z','Y'))
        ball(white,y-.18*s,z+.31*s,x+.69*s,.16*s)
    if gaze=='core':
        # Sacred flowers open into rotating-looking radial seed heads, with no eyes.
        outer,inner,heart,n={'solar':(blue,ivory,gold,10),'moon':(dusk,sky,ivory,6),'amber':(wine,orange,yellow,7),'violet':(plum,lilac,ice,12),'aqua':(teal,sky,white,8)}[accent]
        ball(outer,0,0,.12,1.04,1.04,.54)
        for j in range(n):
            a=tau*j/n
            if role=='eclipse':
                ball(honey,.9*cos(a),.9*sin(a),.54,.095)
            else:
                ball(inner,.78*cos(a),.78*sin(a),.5,.39,.148,.126,a+.35)
            ball(heart,.58*cos(a),.58*sin(a),.77,.077)
        if role=='eclipse':
            ball(ivory,0,0,.7,.7,.7,.21)
            ball(dusk,.22,.13,.89,.6,.6,.155)
            gem(sky,.12,.17,1,.23)
        else:
            gem(heart,0,0,.78,.47)
        return
    height=.9 if width>1.05 else 1.02
    if gaze=='frog':height=.72
    ball(body,0,0,0,width,height,.91,n=18)
    if accent=='bat':
        for s in [-1,1]:
            point(body,(s*.67,.4,0),(s*1.04,1.29,.21),.42)
            point('ec8aa8',(s*.69,.55,.29),(s*.99,1.13,.35),.225)
    if accent in ['horns','ears','feelers','plume']:
        for s in [-1,1]:
            if accent=='horns':
                stroke(honey,[(s*.7,.27,.27),(s*1.12,.57,.14),(s*1.21,1.08,.05)],.21,.015)
            elif accent=='ears':
                point(body,(s*.61,.44,.06),(s*.94,1.12,.11),.39)
                point(pink,(s*.64,.52,.37),(s*.88,.99,.31),.175)
            elif accent=='feelers':
                stroke(ink,[(s*.34,.56,.32),(s*.5,1.06,.29),(s*.84,1.22,.25)],.05)
                ball(honey,s*.84,1.22,.25,.16)
            elif accent=='plume':
                ball(blue,s*.51,.47,.16,.23,.64,.25,-s*.58)
    if accent=='moon':
        ball(cream,0,.62,.72,.22,.22,.07)
        ball(body,.079,.715,.78,.18,.18,.054)
    if accent in ('floral','veil','lotus','helm','sun','blaze','hood'):
        band={'veil':cream,'helm':gold,'sun':orange,'hood':purple,'lotus':straw,'blaze':yellow,'floral':rose}[accent]
        for s in [-1,1]:
            if accent in ('helm','veil','hood'):
                ball(band,s*.79,.18,.39,.22,.84,.23,.31*s)
                ball(band,s*.42,.65,.55,.59,.19,.25,.34*s)
            elif accent=='floral':
                for j in range(5):ball(band,s*.76+.19*cos(1.26*j),.54+.19*sin(1.26*j),.57,.16)
                ball(cream,s*.76,.54,.69,.14)
            else:
                ball(band,s*.41,.65,.44,.2,.53,.14,-s*.87)
        if accent!='floral':gem(ice if accent=='helm' else honey,0,.67,.81,.23)
    if accent=='bark':
        for s in [-1,1]:
            for j in range(2):ball(bark,s*(.81+j*.11),-.24+.35*j,.4,.14,.41,.16,s*.25)
    if accent=='tassels':
        for s in [-1,1]:
            ball(straw,.94*s,-.23,.29,.15,.35,.15)
            ball(white,.97*s,-.57,.28,.16)
    # Readable eye masses with different spacing, lids, iris direction and shape.
    for s in [-1,1]:
        a=.45*s;b=.18
        if accent=='mask':ball(ink,s*.49,.12,.72,.49,.365,.195,s*.23)
        if gaze=='cyclops':
            if s==1:continue
            ball(dusk,0,.08,.87,.56,.47,.17)
            ball(white,0,.08,.97,.48,.38,.16)
            ball(purple,.08,.075,1.075,.31,.34,.11)
            ball(ink,.12,.08,1.15,.18,.27,.095)
            ball(white,.05,.22,1.235,.082)
            ball(dusk,0,.438,.982,.57,.116,.12,-.14)
        elif gaze in ['closed','joy','dream','wistful']:
            if gaze=='joy':
                stroke(ink,[(.65*s,.03,.76),(.42*s,.247,.91),(.217*s,.03,.92)],.072)
            else:
                stroke(ink,[(s*.18,.166,.93),(s*.35,.048,.92),(s*.51,.047,.87),(s*.71,.166,.72)],.065,.055)
                if gaze=='dream':
                    ball(ink,s*.62,.113,.81,.195,.055,.054,s*.44)
                    if role=='singer':ball(sky,s*.66,-.06,.755,.071,.119,.061)
                if gaze=='wistful':ball(mulberry,s*.42,.375,.8,.203,.056,.055,-s*.4)
            ball(blush,.62*s,-.157,.72,.18,.092,.077)
        elif gaze=='frog':
            ball(body,s*.64,.41,.38,.48,.5,.42)
            ball(cream,s*.64,.44,.74,.363,.365,.196)
            ball(ink,s*.59,.45,.904,.193,.242,.12)
            ball(white,s*.57,.565,1,.063)
        elif gaze=='glow':
            ball(ice,s*.364,.076,.863,.118,.282,.081,-s*.12)
            ball(white,s*.354,.106,.93,.052,.17,.037)
        elif gaze in ('fiery','stern','knight','fierce','six'):
            hot=gaze in ('fiery','six','knight')
            if gaze=='knight':ball(ink,a,b,.78,.52,.33,.139,s*.31)
            ecol=ice if gaze=='knight' else ('ffdc5a' if hot else ivory)
            ball(ecol,a,.056,.914,.307,.191,.095,s*.33)
            if gaze!='knight':
                ball(ink,a-s*.055,.045,1.002,.103,.166,.063)
                if hot:ball(white,a-s*.085,.135,1.06,.038)
            brow={'warden':lime,'wind':white,'pine':cream,'ancient':lime,'protector':straw}.get(role,ink)
            ball(brow,a,.303,.954,.427,.103,.132,s*.405)
            if gaze=='six':
                for j in range(2):ball(honey,s*(.74-.26*j),.5+.12*j,.695,.109)
        elif gaze=='bird':
            ball(blue,.49*s,.23,.755,.389,.264,.121,s*.41)
            ball(ivory,.408*s,.175,.88,.252,.215,.133)
            ball(ink,.408*s+.082,.16,.99,.116,.155,.088)
            ball(white,.408*s+.044,.226,1.07,.044)
        elif gaze=='specs':
            ball(bronze,a,.093,.84,.436,.415,.108)
            ball(cream,a,.093,.892,.364,.347,.118)
            ball(ink,a,.071,.987,.104,.15,.074)
            ball(white,a-.12,.226,1,.063)
            ball(cream,s*.49,.52,.67,.26,.09,.13,-.31*s)
        elif gaze in ['big','side','lizard','beady']:
            t=.155 if gaze=='beady' else .335
            x=s*(.53 if gaze=='beady' else .433)
            b=.19 if gaze!='beady' else .28
            if gaze!='beady':
                ball(honey if gaze=='lizard' else ivory,x,b,.83,t,t*1.06,.143)
            ball(ink,x+(.114 if gaze=='side' else -.025),b,.944 if gaze!='beady' else .774,
                 .079 if gaze=='lizard' else .57*t,.79*t,.09)
            ball(white,x+(.09 if gaze=='side' else -.065),b+.099,1.014 if gaze!='beady' else .81,.059)
        if accent in ('spots','freckles','blaze'):
            for j in range(3):ball(cream if accent!='spots' else jade,s*(.59+.125*j),-.189+.1*(j%2),.753-.074*j,.061)
    if smile in ('beard','moustache'):
        hair='f3edd0' if accent!='bark' else 'ffca74'
        if smile=='beard':
            for i in range(-2,3):
                point(hair,(i*.214,-.35,.75),(i*.25,-1.4+abs(i)*.33,.76),.255)
        for s in [-1,1]:
            ball(hair,s*.37,-.335,.881,.47,.204,.23,-.34*s)
            point(hair,(s*.61,-.43,.84),(s*1.03,-.206,.735),.168)
        ball('914125',0,-.144,1.02,.282,.197,.27)
        ball('d08745',-.065,-.066,1.247,.085,.043,.049)
    elif smile in ('bill','beak','trumpet'):
        if smile=='beak':
            point(orange,(.06,-.22,.96),(.821,-.38,1.71),.253)
            point(yellow,(.034,-.1,1.05),(.888,-.34,1.78),.263)
        elif smile=='trumpet':
            point(orange,(0,-.229,.767),(0,-.23,1.45),.17,.365)
            ball(wine,0,-.23,1.46,.258,.258,.05)
        else:
            ball(orange,0,-.33,.98,.452,.178,.4)
            ball(yellow,0,-.21,1.07,.52,.151,.422)
    elif smile in ['laugh','chomp','fang','buck','maw','tooth','tongue']:
        w={'chomp':.8,'maw':.79,'laugh':.48,'buck':.266,'fang':.44,'tooth':.36,'tongue':.5}[smile]
        z=-.39 if smile!='maw' else .02
        height=.215 if smile!='maw' else .77
        ball(ink,0,z,.868,w,height,.127)
        if smile in ('laugh','tongue','tooth'):ball(berry,0,z-.139,.974,w*.676,.139,.053)
        if smile=='tongue':
            stroke(berry,[(0,z-.15,1),(.15,z-.32,1.14),(.345,z-.29,1.226),(.623,z-.067,1.18)],.118,.078)
            ball(berry,.633,z-.067,1.18,.081)
        if smile=='maw':
            for i in range(10):
                a=tau*i/10
                point(cream,(.74*cos(a),.74*sin(a),.93),(.41*cos(a),.41*sin(a),1.12),.123)
        if smile=='tooth':ball(white,.11,-.133,.995,.102,.116,.046)
        for s in [-1,1]:
            if smile=='buck':ball(white,s*.112,-.177,.99,.104,.157,.048)
            if smile=='fang':point(cream,(s*.263,-.104,.985),(s*.22,-.372,1.04),.098)
            if smile=='chomp':
                for i in range(3):point(cream,(s*(i+.5)*.22,-.079,.953),(s*(i+.5)*.22,-.31,1.068),.106)
    elif smile=='sing':ball(ink,0,-.34,.87,.165,.239,.09)
    elif smile=='cat':
        for s in [-1,1]:
            ball(white,.197*s,-.274,.839,.277,.19,.157)
            for j in range(2):
                point(bronze,(s*.4,-.24-j*.094,.85),(s*.963,-.177-j*.28,.7),.032,.015)
        ball(mulberry,0,-.187,1,.124,.091,.094)
    elif smile=='pout':ball(rose,0,-.299,.916,.159,.084,.093)
    elif smile=='snake':
        for s in [-1,1]:stroke(red,[(0,-.23,.96),(0,-.46,1.095),(.144*s,-.72,1.13)],.049,.023)
    elif smile in ('smirk','serene'):
        stroke(ink,[(-.222,-.316,.899),(0,-.39,.867),(.208,-.341,.901),(.344,-.19 if smile=='smirk' else -.259,.853)],.05,.036)
grades_by_family={u['family'] for u in units.values() if u['family']}

