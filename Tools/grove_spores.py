"""Spore colonies viewed from above, all within a single walkable cell."""
colonies={
# gill count, cap colour, vein colour, style
'n000':(3,orange,sky,'flight'), 'n003':(7,white,rose,'ancient'),
'n00C':(10,red,honey,'thorn'), 'n00A':(5,cream,lime,'cloud'),
'n002':(8,purple,lilac,'coil'), 'n004':(4,blue,gold,'iris'),
'n008':(3,lime,purple,'poison'), 'n00E':(6,tangerine,cream,'horn'),
'n001':(8,rose,peach,'dew'), 'n009':(5,ice,blue,'star'),
'n00F':(6,sky,blue,'fang'), 'n005':(4,white,mint,'ghost')}
assert set(colonies)=={k for k,v in units.items() if 'A02J' in v['abilities']}
def spore_mat(k,sleep):
    count,cap,trim,style=colonies[k]
    def pos(a,r,z):return V((r*cos(a),r*sin(a),z))
    # An uneven moss mat with a dark scalloped edge. No plinth or stem.
    piece('163f37',(0,0,0),[(0,44),(6,55),(10,48),(12,17)],18,rough=.09)
    for j in range(14):
        a=j*tau/14
        oval(sea if j%2 else jade,pos(a,46,7),(12,14,5),rot=(0,0,a),rough=.05)
        dot(trim if j%3==0 else lime,pos(a,52,12),2.6)
    if sleep:
        for j in range(count):
            a=j*tau/count
            rod(mint,pos(a,8,13),pos(a,36,12),2,1)
            oval(cap,pos(a,22,14),(10,7,4),(0,0,a))
        oval(trim,(0,0,14),(14,14,6))
        return
    for j in range(count):
        a=tau*j/count+.12
        q=pos(a,43,14)
        if style in ('coil','dew','fang','cloud'):
            for i in range(4):
                v=pos(a+.08*i,14+9*i,13+i*.5)
                dot(cap,v,6.5-i*.65)
                if i==3:dot(trim,v+V((0,0,3)),3)
            if style=='coil':stalk(lilac,[q,pos(a+.30,47,13),pos(a+.57,41,14)],3,1)
            elif style=='fang':blade(ice,pos(a,15,14),pos(a+.45,49,17),7,2,2,normal=(0,0,1),curl=-9)
            elif style=='cloud':
                for b in (-.24,0,.24):oval(cream,pos(a+b,39,15),(8,7,5))
            else:dot(red,pos(a+.26,41,16),6)
        elif style in ('thorn','star','flight','ghost'):
            blade(cap,pos(a,6,12),pos(a,52,17),10 if count>5 else 15,4,3,normal=(0,0,1),curl=6 if style=='ghost' else 0)
            rod(trim,pos(a,11,19),pos(a,39,19),2.5,1)
            if style in ('flight','ghost'):
                for side in [-1,1]:
                    blade(trim,pos(a,12,13),pos(a+side*.59,47,14),7,3,2,normal=(0,0,1),curl=4*side)
            else:dot(trim,pos(a+pi/count,40,14),4)
        elif style=='poison':
            v=pos(a,29,14)
            oval(purple,v,(20,20,6))
            oval(lime,v+V((0,0,4)),(15,15,6))
            for b in [a,a+1.7,a-1.7]:dot(cream,v+pos(b,8,9),3)
        else:
            oval(cap,pos(a,28,14),(21,11 if count>5 else 16,5),(0,0,a))
            oval(trim,pos(a,26,18),(14,5,3),(0,0,a))
            if style=='iris':oval(lilac,pos(a+.77,33,13),(16,9,5),(0,0,a+.77))
            elif style=='horn':oval(wine,q+V((0,0,4)),(6,9,3),(0,0,a))
            else:dot(honey,pos(a,40,18),4)
    oval(trim,(0,0,16),(17,17,6))
    oval(cap,(0,0,20),(12,12,5))
    for j in range(3):dot(white,pos(tau*j/3,6,24),2.8)

