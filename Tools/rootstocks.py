"""Add a real stem below each rigid crown. Maintain facial landmarks and firing sockets."""
exec((tools/'crown_profiles.py').read_text())
def rootstock(k,seed=False):
    if k not in profiles:return
    span,height=profiles[k]
    zmin=min(v.z for v in verts)
    width=max(max(v[i] for v in verts)-min(v[i] for v in verts) for i in range(2))
    extent=max(v.z for v in verts)-zmin
    rise=max(.04,height*width/span-extent)
    for v in verts:v.z+=rise-zmin
    if seed:mouths[k].z+=100*(rise-zmin)
    h=rise*100
    r=width*100
    family=units[k]['family']
    # A curved petiole, a split woody trunk, or a pale mushroom stipe.
    woody=family=='Emerald' or k in ('h04Z','h04W','h053','h04T','h055','n00H')
    fungi=family=='Amethyst' or k in ('h057','h04V')
    c=leather if woody else cream if fungi else jade
    w=r*(.13 if woody or fungi else .086)
    sign=-1 if ord(k[-1])%2 else 1
    hip=V((-r*.036,sign*min(h*.35,r*.09),h*.41))
    stalk(c,[(0,0,0),hip,(0,0,h+r*.095)],w*1.31,w*.81)
    # Curled sepals under the head. Forks cradle wide flowers without deforming them.
    if woody:
        for j in range(3):
            a=tau*j/3+.25
            rod(bronze,(0,0,h*.53),(r*.30*cos(a),r*.30*sin(a),1),w*.73,w*.125,6)
    elif fungi:
        piece(ivory,(0,0,h*.56),[(0,w*1.62),(w*.4,w*1.35),(w*.69,w*.95)],10)
    if h>.14*r or not seed:
        for side in (-1,1):
            a=V((r*.08,sign*side*r*(.32 if side==1 else .235),h*(.8 if side==1 else .59)))
            blade(lime if side<0 else leaf,hip*.66,a,r*.091,r*.065,r*.033,.12,curl=side*r*.024)
    if not seed:
        for side in (-1,1):
            rod(c,hip,(0,r*.21*side,h+.057*r),w*.79,w*.34,6)
