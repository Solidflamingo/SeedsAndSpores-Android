from pathlib import Path
exec((Path(__file__).parent/'garden_mesh.py').read_text())
# Low rounded stone sets. Two runs so the joints stagger between rows.
for variant in range(3):
    for row in range(3):
        cols=random.choice([2,3])
        for col in range(cols):
            r=49/cols
            x=(col-(cols-1)/2)*(2*r+2)
            y=40*(row-1)
            piece(random.choice(['b4a78b','988363','c3b48e','918269','7d8273']),(x,y,0),[(-1,.89),(2,1),(5,.93),(6,.76)],8,(r,19,1),(0,0,random.uniform(-.12,.12)+.36),.065)
    save('SM_Path'+str(variant))
for j in range(3):
    for i in range(20):
        x=random.uniform(-29,29);y=random.uniform(-17,17)
        h=random.uniform(8,24)
        rod(random.choice([leaf,pine,lime,'6b9732']),(x,y,0),(x+random.uniform(-11,11),y+5,h),3,.2,5)
        if i<3 and j!=0:
            oval([cream,gold,'ebabff'][j],(x,y+6,h),(4,4,4),n=6)
    save('SM_Grass'+str(j))
for i in range(8):
    x=(i-3.5)*128
    for j in range(3):
        piece(['716c53','918269','988363'][j],(x,0,j*39),[(0,.94),(5,1),(33,1),(39,.93)],8,(68,59,1),(0,0,pi/8))
    ring('434a3e',116,69,10,(x,0),8)
    for j in range(7):
        oval(random.choice([pine,leaf,'314d20','46622c']),(x+random.uniform(-43,43),random.uniform(-28,28),125+random.uniform(0,30)),(41,39,41),n=8,rough=.15)
    if i%4==0:
        ring('5c5342',88,75,93,(x,0),8)
        ring(gold,169,75,8,(x,0),8)
        ring('7d8273',180,79,25,(x,0),8)
        piece(teal,(x,0,202),[(0,76),(10,70),(63,10)],8)
        oval(gold,(x,0,268),(10,10,14))
save('SM_Hedge')
# Studio portraits for the command panel
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.use_denoising=True
scene.render.film_transparent=True
scene.render.resolution_x=scene.render.resolution_y=192
scene.render.resolution_percentage=100
scene.view_settings.view_transform='Standard'
scene.world=bpy.data.worlds.new('Sky')
scene.world.color=(.52,.58,.64)
for ob in list(scene.objects):
    ob.hide_render=True
    for c in palette:
        mat=bpy.data.materials.get('Swatch'+c) or bpy.data.materials.new('Swatch'+c)
        mat.diffuse_color=tuple((int(c[k:k+2],16)/255)**2.2 for k in (0,2,4))+(1,)
        mat.use_nodes=True
        mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=mat.diffuse_color
        ob.data.materials.append(mat)
    for poly in ob.data.polygons:
        u,v=ob.data.uv_layers[0].data[poly.loop_start].uv
        poly.material_index=int(u*16)+int((1-v)*16)*16
        poly.use_smooth=True
bpy.ops.object.camera_add()
cam=bpy.context.object
scene.camera=cam;cam.data.type='ORTHO'
for pos,power,color in [((4,-3,5),490,(1,.87,.64)),((-2,2,3),360,(.68,.87,1))]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    l=bpy.context.object;l.data.energy=power;l.data.color=color;l.data.size=4
    l.rotation_euler=(Vector((0,0,1))-l.location).to_track_quat('-Z','Y').to_euler()
for ob in list(scene.objects):
    if not ob.name.startswith(('SM_Keeper','SM_Flora','SM_Briar')):continue
    keeper=ob.name=='SM_Keeper'
    center=Vector((0,0,1.08 if keeper else .64))
    cam.location=center+Vector((4,-2.7,1.34 if keeper else 3.5))
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=1.58 if keeper else 1.52
    ob.hide_render=False
    scene.render.filepath=str(out/('T_Icon'+ob.name[3:]+'.png'))
    bpy.ops.render.render(write_still=True)
    ob.hide_render=True

