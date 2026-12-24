"""Signature combination crowns. Local +X faces the player. Use Nursery palette."""
signature_ids={'h04W','h02N','h04Y','h057','h04V','h05C'}
def signature(k):
    def at(a,r,z):return V((cos(a)*r,sin(a)*r,z))
    def eye(p,w,color):
        # Two pearl highlights on the near side. The lower edge meets the lid.
        p=V(p)
        oval(color,p,(w,w*1.08,w*1.2),(0,-.7,0))
        oval(ink,p+sunward*w*.64,(w*.68,w*.68,w*.85),(0,-.7,0))
        dot(ivory,p+sunward*w*1.21+V((0,-.19*w,.23*w)),w*.24)
    if k=='h04W': # Bristlecone pine. Bent amber grain, jade fans and honey-coloured cones.
        steps=[(0,0,0),(-5,-17,24),(-11,12,53),(-20,18,86),(-22,0,117)]
        stalk('743919',steps,24,9)
        for side in (-1,1):
            stalk('d08745',[V(p)+V((17-2*i,side*(9-i),0)) for i,p in enumerate(steps)],4,1.8)
        for i in range(6):
            a=tau*i/6
            stalk('944621',[(0,-8,30),at(a,25,10),at(a,57,0)],13,3)
        for i,(p,r) in enumerate([((13,-48,56),38),((18,44,75),39),((-24,-35,96),43),((-15,6,120),51)]):
            p=V(p)
            stalk('743919',[steps[i+1],p-V((20,0,16)),p],9,6)
            for j in range(7):
                a=j*tau/7+i*.7
                b=p+at(a,r*.52,0)
                oval(pine,b,(r*.54,r*.45,14),n=9,rough=.14)
                oval(jade if i<3 else '39c47d',b+V((0,0,9)),(r*.50,r*.38,11),n=8,rough=.13)
                for m in (-1,1):blade('9fd56d' if i==3 else '57af8e',b,b+at(a+.34*m,r*.62,21),6,3)
            oval('39c47d',p+V((0,0,13)),(r*.55,r*.55,20))
            for j in (-1,1):
                b=p+V((r*.79,j*13,-8))
                oval('945329',b,(9,9,14))
                for t in range(3):oval('edb54e',b+V((5,0,t*6-5)),(6,8,4))
    if k=='h02N': # Chinese lantern. Arched stems, ribbed paper husks and dangling anthers.
        leafbase(1,61)
        for i in (-1,1,0):
            p=V((12 if i else -20,i*45,66 if i else 115))
            stalk('146048',[(0,0,0),(-26,i*17,64),(-18,i*42,p.z+32),p+V((0,0,22))],8,3)
            blade(jade,(-11,0,42),(-27,i*79,124 if i else 147),23,14,4,.13)
            piece('b23c21',p,[(-36,1),(-21,22),(3,29),(18,19),(23,8)],10)
            for j in range(9):
                a=tau*j/9
                blade('fa7923' if j%2 else 'ed4618',p+at(a,8,21),p+at(a,1,-34),11,25,5,normal=(cos(a),sin(a),0))
                blade('97bb40',p+V((0,0,23)),p+at(a,22,13),6,5)
            dot('fff0be',p+V((0,0,-34)),7)
            for j in range(3):rod(gold,p+V((0,0,-34)),p+at(j*tau/3,7,-48),2,1)
    if k=='h04Y': # Black bat flower with ten watchful eyes and whiskers.
        leafbase(1,60)
        stalk(pine,[(0,0,0),(-16,7,41),(-7,0,77)],13,10)
        p=V((0,0,78))
        for side in (-1,1):
            for i in range(3):
                end=(-27+i*24,side*(82-i*4),142-i*43)
                blade('331d47',p,end,23,13,6,.16)
                blade('7136a9',p+sunward*5,V(end)+sunward*2,8,13,3)
            for j in range(3):
                stalk('b777fe',[(2,side*13,70),(19,side*52,78),(35+j*8,side*(62+j*9),42+j*8),(48+j*7,side*68,32+j*5)],2.1,.6)
            for i in range(4):
                b=V((4+i*13,side*(45+6*sin(i)),123-i*21))
                oval('432764',b,(13,13,15))
                eye(b+sunward*9,8,'ffbc32')
        oval('262039',p+sunward*16,(29,32,27))
        for side in (-1,1):
            eye(p+sunward*37+V((0,side*14,4)),12,'ffca74')
            blade('25182b',p+V((-4,side*15,19)),(-22,side*22,148),12,5)
        dot(blush,p+sunward*44+V((5,0,-7)),4)
    if k=='h057': # Queen Victoria waterlily. Floating rose crown, tiny frog passenger.
        piece('146048',(0,0,0),[(0,30),(11,73),(26,83),(35,84)],22)
        ring('6c223c',32,86,7,n=22)
        ring('258456',37,82,3,n=22)
        for i in range(14):
            a=i*tau/14
            rod('93c576',(0,0,41),at(a,75,41),2,.8)
            oval('97bb40',at(a,80,39),(6,6,5))
        p=V((-12,-9,68))
        oval('992636',p-V((0,0,19)),(38,40,21))
        for j,(r,w,h) in enumerate([(70,18,20),(60,15,42),(45,12,57)]):
            for i in range(13-2*j):
                a=tau*(i+.5*j)/(13-2*j)
                blade(['ef5363','ffc2cc','fffbe2'][j],p-V((0,0,16)),p+at(a,r,h),w,-12,4,normal=(0,0,1))
        for i in range(14):rod(gold,p,p+at(i*tau/14,21,38),3,5)
        dot('ffd632',p+V((0,0,29)),16)
        b=V((50,34,53))
        oval('97bb40',b,(18,20,15))
        for j in (-1,1):
            eye(b+V((7,j*9,11)),7,cream)
            oval(jade,b+V((-7,j*16,-6)),(14,8,7))
    if k=='h04V': # Three toothy pitchers with glossy lips, no eyes.
        leafbase(0,75)
        for side in (-1,1,0):
            base=V((14 if side else -32,side*42,11))
            b=base+V((0,0,68 if side else 111))
            stalk('146048',[(0,0,4),base,b-V((0,0,32))],9,14)
            oval('258456',b-V((0,0,35)),(27,28,38))
            for j in range(5):
                a=tau*j/5
                blade('97bb40',b-V((0,0,64)),b+at(a,24,-6),7,12,normal=(cos(a),sin(a),0))
            q=V((.6,side*.23,.8)).normalized().to_track_quat('Z','Y')
            piece('941b49',b,[(-26,19),(-5,31),(1,29)],13,rot=q)
            piece(ink,b,[(1,24),(3,23)],16,rot=q)
            for i in range(16):
                a=tau*i/16
                oval('ff6930' if i%2 else 'ef5363',b+q@at(a,26,3),(6,6,6))
                if i%2==0:rod(cream,b+q@at(a,22,4),b+q@at(a,14,6),3,.4)
            oval('b93328',b+V((-29,0,28)),(15,28,20),(0,-.2,0))
            for i in range(3):dot('ffbd38',b+V((-15,i*10-10,33)),3)
    if k=='h05C': # Ghost pipe sprites with drooping, translucent-looking ivory hoods.
        leafbase(1,65)
        for j in (1,-1,0):
            p=V((-23 if j==0 else 18,j*44,134 if j==0 else 85))
            stalk('a8cfc0',[(0,0,0),(-18,j*29,27),p+V((-21,0,-14)),p],11,7)
            for t in (-1,1):
                blade('75d6ff',p+V((-21,0,-37)),p+V((-48,29*t,-8)),12,9)
            oval('b3dfe4',p,(26,28,28))
            piece('fffbe2',p,[(-19,36),(-15,35),(-6,27),(6,23),(21,14),(26,1)],12,rough=.07)
            for n in range(8):oval('abebff',p+at(n*tau/8,27,-16),(9,10,8))
            oval('33506c',p+V((22,0,3)),(10,18,13),(0,-.22,0))
            for t in (-1,1):
                oval('96fff4',p+V((31,t*7,6)),(3,3.3,6),n=9)
                dot('96fff4',p+V((3,t*17,-35)),5)
