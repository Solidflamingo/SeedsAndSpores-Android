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
    colony(k)
