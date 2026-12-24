"""Bake the beetles' eroded loam and galleries in the Blender scene.
One mesh, one albedo. The lane remains a separate surface."""
import numpy as np
def burrow_bed():
    N=1024
    rng=np.random.default_rng(786)
    yy,xx=np.mgrid[0:N,0:N].astype('f')/N
    x=xx*1024-896
    y=yy*1024-512
    def field(n):
        grid=rng.standard_normal((n+1,n+1),dtype='f')
        fx=xx*n;fy=yy*n
        i=fx.astype(int);j=fy.astype(int);u=fx-i;v=fy-j
        u=u*u*(3-2*u);v=v*v*(3-2*v)
        return (grid[j,i]*(1-u)+grid[j,i+1]*u)*(1-v)+(grid[j+1,i]*(1-u)+grid[j+1,i+1]*u)*v
    def mask(d,w):return np.clip(.5-d/w,0,1)
    grain=field(77)*3+field(196)*4+rng.normal(0,3,x.shape)
    p=field(8);q=field(22)
    # Ochre spoil around a compacted umber track, cooler beneath the rock face.
    rim=np.sqrt(((x+345)/405)**2+(y/416)**2)
    light=grain+13*p+6*q+5*field(51)+30*rim
    rgb=np.array([105,65,49])+light[:,:,None]*[1,.91,.65]
    def paint(c,m):
        nonlocal rgb
        rgb+=((np.array(c)+grain[:,:,None])-rgb)*m[:,:,None]
    paint([175,114,74],mask(abs(y-.25*x)-46+7*q,47)*mask(-x-188,50)*.75)
    paint([62,38,39],mask(y+56-.15*x,56)*mask(x+136,100)*mask(-y-194,110)*.65)
    # Sinuous tunnels, loose ridges of displaced earth and oval burrow mouths.
    for x0,y0,length,phase in [(-636,-246,463,.4),(-364,-312,282,2.1),(-259,-188,261,-.9),(-131,107,145,1),(-463,231,313,2.8),(-516,-382,188,.9)]:
        t=(x-x0)/length
        cy=y0+27*np.sin(7*t+phase)+12*np.cos(t*12+phase*3)+8*p
        dx=np.maximum(0,np.maximum(-t,t-1))*length
        d=np.hypot(dx,cy-y)+q*1.6
        paint([188,136,83],mask(d-11,6)*.8)
        paint([83,48,37],mask(d-7,4))
        paint([116,70,48],mask(d-3,3))
        end=y0+27*sin(7+phase)+12*cos(12+phase*3)
        d=np.hypot(x-x0-length,(y-end)*1.25)+2*q
        paint([203,151,91],mask(d-21,5))
        paint([100,55,43],mask(d-17,3))
        paint([44,25,34],mask(d-13,2))
    img=bpy.data.images.new('T_BurrowLoam',width=N,height=N)
    img.pixels.foreach_set(np.dstack((np.clip(rgb/255,0,1),np.ones_like(x))).astype('f').ravel())
    img.filepath_raw=str(out/'T_BurrowLoam.png');img.file_format='PNG';img.save()
    coords=[(-342,0,5)]
    for j in range(128):
        a=tau*j/128
        r=1+.04*sin(7*a+2)+.022*sin(13*a)+.012*sin(29*a)
        coords.append((min(47,-356+406*r*cos(a)),424*r*sin(a),4))
    mesh=bpy.data.meshes.new('SM_BurrowLoam')
    mesh.from_pydata([Vector(x)*.01 for x in coords],[],[(0,j+1,(j+1)%128+1) for j in range(128)])
    mesh.update()
    uv=mesh.uv_layers.new()
    for loop in mesh.loops:
        a,b,z=coords[loop.vertex_index]
        uv.data[loop.index].uv=((a+896)/1024,(b+512)/1024)
    ob=bpy.data.objects.new('SM_BurrowLoam',mesh)
    bpy.context.collection.objects.link(ob);ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(out/'SM_BurrowLoam.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',bake_anim=False)
    ob.select_set(False);ob.location.y=-10
burrow_bed()
