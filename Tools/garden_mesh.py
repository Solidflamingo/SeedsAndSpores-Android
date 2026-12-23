"""Botanical guard towers, builder, gate and living stone. One palette material."""
import bpy,random,math,os
from math import cos,sin,pi,tau
from mathutils import Vector, Euler
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Exports'/'Garden'
random.seed(41)
bpy.ops.wm.read_factory_settings(use_empty=True)
palette=[]
verts=[];faces=[];inks=[]
def piece(c,p,rings,n=12,s=(1,1,1),rot=(0,0,0),rough=0):
    offset=len(verts)
    R=rot.to_matrix() if hasattr(rot,'to_matrix') else Euler(rot).to_matrix()
    for j,(z,r) in enumerate(rings):
        for i in range(n):
            a=tau*i/n
            q=r*random.uniform(1-rough,1+rough)
            v=R@Vector((q*cos(a)*s[0],q*sin(a)*s[1],z*s[2]))+Vector(p)
            verts.append(v*.01)
    def poly(idx):
        faces.append(idx)
        if c not in palette:palette.append(c)
        inks.append(palette.index(c))
    poly([offset+i for i in reversed(range(n))])
    for j in range(len(rings)-1):
        for i in range(n):
            l=offset+j*n+i; k=offset+j*n+(i+1)%n
            poly((l,k,k+n,l+n))
    poly([offset+(len(rings)-1)*n+i for i in range(n)])
def oval(c,p,s,rot=(0,0,0),n=10,rough=0):
    piece(c,p,[(sin(a),cos(a)) for a in (-1.47,-.93,-.43,0,.43,.93,1.47)],n,s,rot,rough)
def rod(c,a,b,r,r2=None,n=9):
    v=Vector(b)-Vector(a)
    piece(c,a,[(0,r),(v.length,r if r2==None else r2)],n,rot=v.to_track_quat('Z','Y'))
def ring(c,z,r,h,p=(0,0),n=14):
    piece(c,(*p,z),[(0,r*.91),(h*.23,r),(h*.82,r),(h,r*.92)],n)
def save(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    if name.startswith('SM_Ranger'):
        for poly in mesh.polygons:poly.use_smooth=len(poly.vertices)==4
    uv=mesh.uv_layers.new()
    for face,c in zip(mesh.polygons,inks):
        u=(c%16+.5)/16;v=1-(c//16+.5)/16
        for j,i in enumerate(face.loop_indices):
            a=j*tau/len(face.loop_indices)
            reach=.025 if name=='SM_RangerCoat' and c>=40 else .007
            uv.data[i].uv=(u+reach*cos(a),v+reach*sin(a))
    ob=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(ob)
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
    ob.select_set(False)
    verts.clear();inks.clear();faces.clear()
dark='2c2022';leather='743919';gold='edb54e';straw='d39135';cream='fff0be';leaf='407437';lime='97bb40';pine='183e30';teal='187c77';red='b23c21';gray='7d8273'
# Oversized field hat, leaf plume, gold buckles, pack, sleeves, beard and a digging spade.
for y in [-16,16]:
    oval(dark,(6,y,12),(27,14,12))
    rod(leather,(0,y,10),(0,y,42),13,11)
    ring(gold,21,14,4,(0,y))
piece(teal,(0,0,0),[(24,37),(31,39),(57,28),(77,37),(88,23)],12,(.87,1,1))
ring(dark,49,32,10);ring(gold,48,33,3)
for side in (-1,1):
    rod(leather,(18,side*27,81),(27,side*14,57),4)
    oval(gold,(26,side*19,68),(3,4,4))
oval(gold,(32,0,54),(5,10,8))
oval(pine,(36,0,54),(2,7,6))
oval(lime,(38,0,54),(1,3,5),(-.64,0,0))
for j in range(9):
    a=(j-4)*.34
    oval(cream,(33.5*cos(a),38*sin(a),34),(1.2,1.1,2.4),(.52,0,a))
oval(leather,(-30,0,70),(14,29,28))
rod(straw,(-37,-29,87),(-37,29,87),10)
for y in [-18,18]:rod(dark,(-37,y-3,87),(-37,y+3,87),11)
for k in [-1,1]:
    oval(pine,(0,32*k,74),(19,17,19))
    oval(teal,(1,32*k,79),(20,17,16))
    rod(cream,(2,k*37,68),(22,k*45,54),12,9)
    oval(leather,(25,k*46,54),(11,11,10))
    oval(gold,(16,37*k,77),(5,5,5))
rod(leather,(30,-50,9),(20,-49,100),4)
piece('bed5cf',(30,-50,0),[(2,2),(18,14),(30,15),(32,5)],8,(1,.24,1))
ring(gold,94,7,7,(20,-49))
rod(leather,(20,-58,100),(20,-40,100),4)
ring(gold,31,6,5,(28,-50))
rod(cream,(30,-54,9),(30,-54,27),1,2)
oval('e29855',(0,0,104),(30,31,29))
oval('ece1b5',(19,0,91),(20,27,23))
for k in [-1,1]:
    oval(cream,(33,k*12,94),(12,16,8),(k*.25,0,0))
    oval(dark,(28,k*12,110),(4,4,6))
    oval(cream,(31,k*12,112),(1.6,1.6,2))
    oval(cream,(29,k*13,117),(4,10,3))
for side in (-1,1):
    oval('d97847',(25,side*20,102),(5,7,4))
    oval('ece1b5',(23,side*14,84),(13,9,13),(-side*.28,0,0))
    oval(cream,(34,side*19,94),(8,11,6),(side*.56,0,0))
oval('d97847',(35,0,102),(10,9,8))
# Keeper hat. A low, warm canvas crown with a folded brim and a bottle-green band.
hatRust='b74717'
hatCopper='d45b1e'
hatUmber='813318'
hatLight='ec8038'
piece(hatRust,(-6,0,118),[(-4,54),(0,58),(6,56),(11,36),(22,33),(29,28),(36,15)],28,rot=(0,-.23,0))
piece(hatUmber,(-6,0,118),[(-2,58),(1,59),(4,57)],28,rot=(0,-.23,0))
piece(hatCopper,(-6,0,118),[(3,58),(5,57),(6.6,55),(11.6,36)],28,rot=(0,-.23,0))
piece(pine,(-6,0,118),[(10,38),(20,35)],28,rot=(0,-.23,0))
piece(teal,(-6,0,118),[(12,38),(19,35.8)],28,rot=(0,-.23,0))
piece(hatCopper,(-6,0,118),[(21,33.9),(28,30),(34,21),(36.6,15)],28,rot=(0,-.23,0))
def hatpt(a,r,h):
    return Vector((-6,0,118))+Euler((0,-.23,0)).to_matrix()@Vector((r*cos(a),r*sin(a),h))
# Waxed linen stitches sit just above the fabric. Short dashes are legible from overhead.
def seam(a,b,r,c):
    rod(c,a,b,r,r*.98,5)
for j in range(26):
    a=tau*j/26
    seam(hatpt(a-.068,52.8,7.5),hatpt(a+.068,52.8,7.5),1.27,cream)
for j in range(8):
    a=tau*j/8+.16
    for r,h,rr,hh in [(34,22,32.1,25.15),(31.1,26.8,27.4,30.2),(25.2,31.6,21.3,34.4),(18.8,35.4,14,37.2),(11,37.2,6.4,37.2)]:
        seam(hatpt(a,r,h),hatpt(a,rr,hh),1.45,hatUmber)
        seam(hatpt(a+.034,r,h+.57),hatpt(a+.034,rr,hh+.57),.94,hatLight if j%2 else 'ffcf69')
for i in range(3):oval([pine,leaf,lime][i],(-27+i*5,28,154-i*4),(8,6,27),(-.48,-.6+i*.32,0))
for j in range(17):
    a=j*tau/17
    seam(hatpt(a-.084,36.35,18.4),hatpt(a+.084,36.35,18.4),.91,'ffcf69')
# A patch held in place by two pale crossed threads.
oval(hatUmber,hatpt(-1.68,43,10.6),(8,6,1.4),(.19,-.23,.23))
for flip in (-1,1):
    seam(hatpt(-1.68-.10,43-flip*3.3,12.4),hatpt(-1.68+.10,43+flip*3.3,12.4),1.15,cream)
oval(pine,(17,-14,147),(3,11,7),(.28,-.47,0))
oval(lime,(19,-14,149),(2,9,5),(.28,-.47,0))
rod(cream,(19,-21,146),(22,-8,152),.95)
for j in range(7):
    a=j*tau/7
    oval(cream,(22,24+9*cos(a),139+9*sin(a)),(4,8,4),(a,0,0),8)
oval(gold,(27,24,139),(6,7,7))
oval(lime,(-10,-14,154),(7,16,5),(.65,0,0))
oval(leaf,(-13,3,157),(6,13,5),(-.46,0,0))
save('SM_Keeper')
def leaves(z,r):
    for i in range(11):
        a=i*tau/11
        oval([pine,leaf,lime,leaf][i%4],(r*cos(a),r*sin(a),z+(i%3)*4),(r*.95,r*.32,r*.22),(0,-.4,a),7)
for j,name in enumerate(['Poppy','Bell','Sun','Oak','Moss','Star','Oyster','Cap']):
    ring('474632',0,56,12,n=8);ring('918269',10,52,10,n=8);ring(gold,18,45,4,n=8)
    ring(pine,21,39,6);leaves(30,26)
    rod(leaf if j!=3 else leather,(0,0,25),(0,0,89),12,7)
    leaves(54,19)
    if j in [0,2,5]:
        count=[6,0,15,0,0,9][j]
        for i in range(count):
            a=tau*i/count
            oval({0:'ed3024',2:'ffd020',5:'fff5cf'}[j],(24*cos(a),24*sin(a),97),(24,19 if j==0 else 9,8),(0,-.47,a),9)
        oval(dark if j!=5 else gold,(0,0,98),(19,19,12))
        for i in range(10):oval(gold,(14*cos(i*.628),14*sin(i*.628),106),(3,3,4))
    elif j==3:
        for i in range(7):
            a=i*tau/7
            oval([leaf,'6b9732',pine][i%3],(27*cos(a),27*sin(a),87+7*(i%3)),(24,25,27),n=8,rough=.14)
        oval(lime,(0,0,116),(32,35,28),n=8,rough=.14)
    elif j in [6,7]:
        for x,y,h,r in [(23,15,56,23),(-19,19,67,24),(0,0,98,42)]:
            rod(cream,(x,y,23),(x,y,h),11,7)
            piece('994ed4' if j==7 else 'd1ab83',(x,y,h),[(-9,r*.55),(-6,r),(0,r),(r*.5,r*.64),(r*.63,r*.22)],12)
            for i in range(5):oval('ebabff' if j==7 else cream,(x+r*.55*cos(i*1.26),y+r*.55*sin(i*1.26),h+r*.52),(4,4,2))
    else:
        for i in range(6):
            a=tau*i/6;x,y=30*cos(a),30*sin(a);z=72+i*7
            rod(leaf,(0,0,57),(x,y,z),4)
            if j==1:
                piece('5172ed',(x,y,z),[(-16,19),(-10,14),(12,11),(18,4)],10)
                ring('91ccff',z-17,19,4,(x,y))
            else:oval('19c1b3',(x,y,z),(16,16,21))
    save('SM_Flora'+name)
# Moss capped cobble surrounded by a broken stone collar
ring('716c53',0,60,8,n=9)
for i in range(12):
    a=tau*i/12
    oval(['b4a78b','988363','c3b48e'][i%3],(49*cos(a),49*sin(a),8),(12,14,10),(0,0,a),6,.15)
oval('434a3e',(0,0,27),(49,46,35),n=9,rough=.12)
oval('243f26',(0,0,43),(45,44,32),n=9,rough=.12)
for i in range(38):
    a=random.random()*tau;r=random.uniform(3,37)
    oval(random.choice(['314d20','385824','46622c','27472a']),(r*cos(a),r*sin(a),68-r*.49),(11,11,11),n=6,rough=.22)
save('SM_Briar')
for name,color in [('Gate',teal),('End',red),('Post','4061a8')]:
    ring('5c5342',0,51,10,n=8);ring('989477',9,46,7,n=8)
    ring(gold,15,35,4);ring(pine,18,29,4)
    rod(leather,(0,0,20),(0,0,127),5,4)
    oval(gold,(0,0,126),(7,7,9))
    for i in range(10):
        x=5+i*5;y=5*sin(i*.6)
        rod(color,(x,y,71+i*2.2),(x,y,118-i*1.3),3.9,3.9)
    oval(gold,(21,3,96),(6,5,6))
    save('SM_'+name)
img=bpy.data.images.new('Swatches',width=256,height=256,alpha=False)
pixels=[]
for y in range(256):
    for x in range(256):
        i=(15-y//16)*16+x//16
        c=palette[i%len(palette)]
        pixels.extend([(int(c[j:j+2],16)/255)**2.2 for j in (0,2,4)]+[1])
img.colorspace_settings.name='Non-Color'
img.pixels[:]=pixels
img.filepath_raw=str(out/'T_Foliage.png')
img.file_format='PNG'
img.save()
(out/'palette.txt').write_text(' '.join(palette))
