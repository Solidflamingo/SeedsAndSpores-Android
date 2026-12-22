from pathlib import Path
source=(Path(__file__).parent/'garden_mesh.py').read_text()
exec(source.split('# Oversized')[0].replace('    mesh.update()','    mesh.update()\n    for f in mesh.polygons: f.use_smooth=True'))
out=Path(__file__).resolve().parents[2]/'Exports'/'Edging'
out.mkdir(exist_ok=True)
# Rounded, staggered cobbles over a narrow strip of grit and moss
for j in range(3):
    piece('80694c',(0,0,0),[(-1,1),(1.1,1)],4,(75,89,1),(0,0,pi/4))
    for row in range(3):
        n=random.choice([2,3,3]);w=100/n
        for i in range(n):
            x=(i-(n-1)/2)*w+random.uniform(-2,2);y=(row-1)*41+random.uniform(-1.4,1.4)
            c=random.choice(['978575','9d917e','aca088','baaa8f','908774','b2a090'])
            piece(c,(x,y,1),[(0,.83),(1.7,1),(5,.97),(7,.74)],8,(w*.49,20,1),(0,0,.36+random.uniform(-.08,.08)),.046)
    for side in [-1,1]:
        for i in range(8):
            oval(random.choice(['807054','9c9568','766249','837c50']),(side*random.uniform(49,55),random.uniform(-61,61),2),(random.uniform(2,6),6,2),n=6)
    save('SM_Paving'+str(j))
# Silhouettes beyond the playable hedge
for j in range(4):
    rod('53311b',(0,0,0),(0,0,149),44,21)
    for i in range(7):
        a=i*2.4
        rod('70462d',(0,0,36),(82*cos(a),82*sin(a),5),19,6)
    shades=[['213f28','365825','557327','7d9c34'],['1d392f','245443','36704c','609744'],['2e4820','496524','759331','a7b444'],['3e2937','6f353a','ae4d42','ce6a3b']][j]
    for i in range(23):
        a=i*2.4;r=(i/22)**.5*136
        p=(r*cos(a),r*sin(a),292-r*.84+random.uniform(-18,18))
        oval(shades[min(3,3-i//7)],p,(85,78,76),n=9,rough=.15)
        for k in range(3):
            oval(shades[min(3,3-i//7+1)],(p[0]+random.uniform(-50,50),p[1]+random.uniform(-50,50),p[2]+59),(31,24,21),n=6,rough=.12)
    save('SM_GroveTree'+str(j))
for j in range(4):
    for i in range(7):
        x=random.uniform(-52,52);y=random.uniform(-44,44)
        a=i*2.4
        oval(pine,(x,y,8),(30,13,9),(.12,-.37,a),7)
        for k in range(3):
            z=random.uniform(12,37)
            rod(random.choice([leaf,lime,'789838']),(x,y,0),(x+random.uniform(-17,17),y+9,z),5,.4,6)
        if i<4:
            for k in range(5):
                oval([cream,'e4abf5','f59f50','e5545b'][j],(x+6*cos(tau*k/5),y+6*sin(tau*k/5),34),(6,6,4),n=6)
            oval('f5c33f',(x,y,37),(5,5,4),n=6)
    save('SM_Wild'+str(j))
# A seed with two swept leaf fins
oval('ffc83d',(0,0,0),(18,11,11))
for s in [-1,1]: oval(lime,(-14,7*s,0),(16,5,4),(0,0,-s*.42))
save('SM_SeedBolt')
(out/'palette.txt').write_text(' '.join(palette))

