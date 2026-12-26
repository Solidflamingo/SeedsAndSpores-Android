# Runs inside potting_bench.py. Local +Y faces the back of the planter.
def frond(a,b,w,shade):
    d=Vector(b)-Vector(a)
    mid=(Vector(b)+Vector(a))/2
    oval(shade,mid,(w,.28*w,d.length*.53),d.to_track_quat('Z','X'),9)
    rod('afc953',a,mid+Vector((0,-.24*w,.12*w)),w*.057,n=6)
# A bent stem with two rolled leaves, double whorl of petals and a knotted centre.
stem=[(0,0,-8),(0,0,110),(38,0,260),(130,-12,377),(275,-52,475),(480,-78,492),(596,-135,455)]
for a,b in zip(stem,stem[1:]):rod('54702e',a,b,23,25,12)
frond(stem[2],(-174,-58,342),86,'779a36')
frond(stem[3],(315,-190,267),83,'729e38')
frond(stem[4],(176,70,610),72,'87ae39')
center=Vector(stem[-1])
tilt=Euler((.71,.12,0)).to_matrix()
for row in range(2):
    for j in range(13):
        a=tau*(j+row*.5)/13
        rot=tilt@Euler((0,.15-.29*row,a)).to_matrix()
        pos=center+tilt@Vector((245*cos(a),245*sin(a),row*37))
        oval(['dc6e13','ffb619','ffc627'][row+(row and j%2)],pos,(148-row*22,72,47),rot.to_quaternion(),11,.035)
        if row:
            rod('ffe68b',pos+rot@Vector((-46,0,45)),pos+rot@Vector((68,0,39)),6,n=6)
oval('733315',center+tilt@Vector((0,0,68)),(191,191,88),tilt.to_quaternion(),22)
for j in range(70):
    a=j*2.4
    r=19.7*math.sqrt(j)
    oval(['984429','b65333','603a2a'][j%3],center+tilt@Vector((r*cos(a),r*sin(a),70+86*math.sqrt(1-(r/191)**2))),(19,17,16),tilt.to_quaternion(),6)
save('SM_RimSun')
# Loam and branching windfall, with pale split wood at the tips.
piece('603a2a',(0,0,0),[(-2,70),(5,71),(9,57)],4,rot=(0,0,pi/4))
for j in range(13):
    a=j*2.4
    oval(['603a2a','503125','81402d'][j%3],(38*cos(a),42*sin(a),6),(17,14,9),(0,.13,a),6,.12)
save('SM_Crumbs')
for chain in [[(-123,-7,8),(-48,7,15),(24,2,19),(87,23,18),(141,15,10)],[(24,2,19),(45,-38,28),(72,-58,29)],[(-48,7,15),(-4,39,18),(6,72,22)]]:
    for j,(a,b) in enumerate(zip(chain,chain[1:])):
        rad=14-j*2 if len(chain)>3 else 8-j*2
        rod('81402d',a,b,rad,rad-2,8)
    rod('e28250',b,Vector(b)+(Vector(b)-Vector(a)).normalized()*3,rad-2,n=7)
frond((-4,39,18),(-54,64,39),17,'87ae39')
save('SM_Windfall')
# Robin faces +X. Each wing pivots at the shoulder.
for j in [-1,0,1]:oval('183e30',(-122,18*j,5),(81,15,11),(0,.15,-.17*j),9)
oval('317576',(-16,0,0),(118,66,60),n=14)
oval('ed8350',(56,0,-14),(71,60,57),n=12)
oval('298d87',(73,0,32),(63,59,57),n=14)
for j in [-1,1]:
    oval('fff0be',(98,48*j,50),(19,12,20))
    oval('2c2022',(102,54*j,51),(13,9,14))
    oval('fff0be',(106,58*j,58),(4,4,4))
rod('eaaa48',(123,0,31),(177,0,22),22,1,9)
save('SM_Robin')
for j in range(6):
    oval('183e30',(-99+j*25,127-j*8,0),(19,110-j*6,9),(0,0,.44-j*.078),9)
oval('31726a',(-12,61,5),(67,91,22),(0,0,.39),12)
for j in range(4):oval('85d4b5',(-59+j*26,93-j*4,20),(10,35,6),(0,0,.32),8)
save('SM_RobinWing')
wing=bpy.data.objects['SM_RobinWing'].data
for v in wing.vertices:verts.append(Vector((v.co.x,-v.co.y,v.co.z)))
for f in wing.polygons:
    u,v=wing.uv_layers.active.data[f.loop_start].uv
    faces.append(list(reversed(f.vertices)))
    inks.append(int(u*16)+16*int((1-v)*16))
save('SM_RobinLeft')
# A silver glint along a full metre of blade travel. Positive X is the cutting direction.
rod('9bb9da',(-50,0,0),(50,0,0),4,5,8)
rod('f5ffff',(-50,0,3),(50,0,3),2.7,3.2,7)
save('SM_SilverEdge')

# The top handle pivots at the keeper's hand. The rose points along local X.
piece('298d87',(0,0,-47),[(0,17),(3,22),(30,21),(34,17)],20)
for z in (-47,-18):
    piece('85d4b5',(0,0,z),[(0,21),(2,22),(3,21)],20)
ellipse(0,0,-13,16,16,'15444c')
rope([(0,18*cos(pi*t/12),-14+14*sin(pi*t/12)) for t in range(13)],2.4,'eaaa48')
rope([(-17-16*sin(pi*t/12),0,-29+12*cos(pi*t/12)) for t in range(13)],2.8,'317576')
rod('317576',(16,0,-39),(53,0,-11),7,4,12)
rod('e6a443',(50,0,-13),(60,0,-6),4,10,14)
rod('ffe398',(60,0,-6),(61,0,-5),10,9,14)
for j in range(7):
    a=tau*j/7
    oval('71422b',(61.5+3*sin(a),5*cos(a),-5-4*sin(a)),(.85,.85,.85),n=5)
for side in [-1,1]:
    for j in range(6):
        a=tau*j/6
        oval('fff0be',(6*cos(a),side*21,-31+6*sin(a)),(4.8,1.7,2.7),(0,-a,0),7)
    oval('ffb431',(0,21.8*side,-31),(4,2,4),n=8)
save('SM_KeeperCan')

# One cell, pivoted on the grass edge. Boards and rails sit entirely outside.
def plank(points,y,depth,wood):
    i=len(verts)
    n=len(points)
    for v in [y,y+depth]:
        for x,z in points:verts.append(Vector((x,v,z))*.01)
    face(tuple(i+k for k in range(n)),wood)
    face(tuple(i+n+k for k in reversed(range(n))),wood)
    for k in range(n):
        q=(k+1)%n
        face((i+k,i+n+k,i+n+q,i+q),'ffe398' if points[q][0]<points[k][0] else 'ae773d')
for z in (6,22):
    plank([(-50,z),(50,z),(50,z+6),(-50,z+6)],-10,5,'d39135')
for j in range(3):
    x=(j-1)*100/3
    h=32+(j%2)*3
    plank([(x-11,-3),(x+11,-3),(x+11,h),(x,h+10),(x-11,h)],-5,5,['ffdda1','ffe398','ffdda1'][j])
    for z in [9,25]:
        oval('81402d',(x,.1,z),(1.55,.9,1.55),n=5)
save('SM_Picket')
