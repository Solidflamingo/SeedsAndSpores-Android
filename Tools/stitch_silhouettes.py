"""Stitch moving pests in bind pose and build new outer trees. Run with Blender."""
import csv,struct
from pathlib import Path
base=Path(__file__).resolve().parents[1]
exec((base/'Tools/garden_mesh.py').read_text().split('# Oversized')[0].replace("name.startswith('SM_Ranger')","True"))
out=base.parent/'Exports/Needle'
out.mkdir(exist_ok=True)
palette.extend((base.parent/'Exports/Edging/palette.txt').read_text().split())
# Large stuffed lobes gathered into leaf appliques. Keep the original trunk and extent.
for j,shades in enumerate([['213f28','365825','557327','7d9c34'],['1d392f','245443','36704c','609744'],['2e4820','496524','759331','a7b444'],['3e2937','6f353a','ae4d42','ce6a3b']]):
    rod('53311b',(0,0,0),(0,0,149),44,21)
    for i in range(7):
        a=i*2.4
        rod('70462d',(0,0,36),(82*cos(a),82*sin(a),5),19,6)
    for i in range(16):
        a=2.4*i+.4*j
        r=132*(i/15)**.6
        p=Vector((r*cos(a),r*sin(a),285-(.77+.05*j)*r+random.uniform(-14,14)))
        hue=shades[3-i//5]
        oval(hue,p,(94,91,84),n=11,rough=.045)
        # Different fabric leaf and a row of flax knots down the midrib.
        if i<11:
            theta=a+.33
            R=Euler((0,.43,theta)).to_matrix()
            center=p+R@Vector((0,0,78))
            oval(shades[min(3,4-i//5)],center,(60,35,14),(0,.43,theta),9)
            for x in (-36,-12,12,36):
                z=13*math.sqrt(1-(x/60)**2)
                rod('fff0be',center+R@Vector((x-7,-2,z)),center+R@Vector((x+7,2,z)),3.6,3.6,5)
        if i%4==j:
            for v in range(3):
                oval(['f59f50','e4abf5','e5545b','f5c33f'][j],p+Vector((25+23*cos(tau*v/3),23*sin(tau*v/3),80)),(16,16,14),n=6)
    save('SM_GroveTree'+str(j))
assert palette==(base.parent/'Exports/Edging/palette.txt').read_text().split(),palette
root=base.parent/'Source/GrovePests'
bpy.ops.wm.open_mainfile(filepath=str(root/'GrovePests.blend'))
bpy.ops.object.select_all(action='DESELECT')
rows=list(csv.DictReader((root/'AssetMap.csv').open()))
models={(int(r['Wave']) if r['Variant']!='test' else 42+int(r['Wave'])//14):r for r in rows}
palette=(base.parent/'Exports/GrovePests/palette.txt').read_text().split()
done=set()
def arc(pos,ry,rz,phase=0):
    # Saddle stitch over the top half of a fabric piece, alternating slant.
    for n in range(7):
        t=pi*(n+.5)/7
        def at(t,dx,off):
            return Vector(pos)+Vector((dx,(ry+off)*cos(t),(rz+off)*sin(t)))
        x=.009*(-1)**(n+phase)
        a=at(t-.155,-x,-.014)
        b=at(t+.155,x,-.014)
        mid=at(t,0,.007)
        rod('fff0c5',a*100,mid*100,1.42,1.68,5)
        rod('fff0c5',mid*100,b*100,1.68,1.42,5)
with (base/'Content/Data/Pests.bin').open('rb') as f:
    for i,r in sorted(models.items()):
        col=bpy.context.scene.collection.children[r['Collection']]
        parts=[o for o in col.objects if o.type=='MESH']
        assert struct.unpack('<ii',f.read(8))==(i,len(parts))
        for o in parts:
            key=struct.unpack('<i',f.read(4))[0]
            part=o.parent.name.split('_')[-1]
            if key in done or part not in ('Head','Thorax','Abdomen','Segment1','Segment3'):continue
            done.add(key)
            verts.extend(v.co.copy() for v in o.data.vertices)
            for face in o.data.polygons:
                rgb=''.join('%02x'%round(v**(1/2.2)*255) for v in o.data.materials[face.material_index].diffuse_color[:3])
                inks.append(palette.index(rgb))
                faces.append(tuple(face.vertices))
            if part=='Head':arc((.018,0,0),.39,.331)
            if part=='Thorax':
                arc((.083,0,.065),.346,.313)
                if r['Family'] in ('Beetle','Weevil','Queen','King','Titan'):
                    for side in (-1,1):
                        for k in range(5):
                            x=-.76+.18*k
                            z=.105+.413*math.sqrt(1-((x+.29)/.61)**2)
                            rod('fff0c5',((x-.05)*100,side*13,z*100+12*(x+.29)),((x+.05)*100,side*15,z*100-12*(x+.29)),1.75,1.75,5)
            if part.startswith('Segment'):
                radius=.31-int(part[-1])*.026
                arc((0,0,0),radius,radius)
            if part=='Abdomen':
                radius=.4 if r['Family'] in ['Aphid','Spider'] else .255
                if i in [19,36]:radius=.118
                arc((-.075,0,0),radius*.99,radius*.99)
            save('SM_Critter%03d'%key)
        f.seek(len(parts)*40*24,1)
    assert not f.read()
print('Sewn parts',len(done),'waves',len(models))
