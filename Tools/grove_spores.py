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
    # Cyan mycelium between scalloped lobes distinguishes a walkable colony
    # from a seed ring. Keep cap geometry broad enough to read at full zoom.
    piece('163f37',(0,0,0),[(0,44),(6,55),(11,48)],18,rough=.036)
    for j in range(10):
        a=j*tau/10
        piece('118887',pos(a,44,8),[(-5,.86),(1,1),(6,.79)],8,(15,17,1),(0,0,a))
        piece('83fadd',pos(a,50,14),[(-1,1),(2,.77)],6,(6,4,1),(0,0,a))
    piece('21403e',(0,0,10),[(0,45),(3,42)],20)
    if sleep:
        for j in range(count):
            a=j*tau/count
            rod(mint,pos(a,8,13),pos(a,36,12),2,1)
            oval(cap,pos(a,22,14),(10,7,4),(0,0,a))
        oval(trim,(0,0,14),(14,14,6))
        return
    start=len(verts)
    colony(k)
    for v in verts[start:]:
        v.x*=1.07
        v.y*=1.07
        v.z+=.046
