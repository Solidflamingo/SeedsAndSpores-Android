# Compile the soil and vine texture into the existing bed mesh to share its draw.
# Only the exposed corners need detail. Local units are centimetres.
def creeping_soil(variant):
    rng=random.Random(114+variant)
    def ink(c):
        inks.append(palette.index(c))
    def patch(c,points):
        start=len(verts)
        for x,y,z in points:
            # Forward compensation: the bed surface projects higher than the ground.
            verts.append(.01*Vector((x-1.2,y,z)))
        for j in range(1,len(points)-1):
            faces.append((start,start+j,start+j+1))
            ink(c)
    def at(a,d,z):
        return d*cos(a),d*sin(a),z
    def reach(a):
        return 63.6/(abs(cos(a))**9+abs(sin(a))**9)**(1/9)
    # Feather the edge instead of stamping a hard square under the curved collar.
    for j in range(48):
        a=tau*j/48
        b=tau*(j+1)/48
        patch('5c5342',[(0,0,6.6),at(a,reach(a),6.6),at(b,reach(b),6.6)])
    for corner in range(4):
        axis=(corner+.5)*pi/2
        for j in range(11):
            a=axis+rng.uniform(-.47,.47)
            x,y,z=at(a,reach(a)-rng.uniform(2,10),6.9+.04*j)
            r=rng.uniform(1.5,4.1)
            patch(rng.choice(['716c53','743919','474632','988363']),
                  [(x-r,y,z),(x,y-r,z),(x+r,y,z),(x+r*.32,y+r,z)])
        # Tapering tendril, pointed two-tone leaves.
        def arc(j):
            a=axis+(j-4)*.105
            return a,reach(a)-4.8+1.3*sin(j*.92+variant)
        for j in range(8):
            a,r=arc(j)
            b,s=arc(j+1)
            patch('385824',[at(a,r-1.5,7.6),at(a,r+1.5,7.6),at(b,s+1.5,7.6),at(b,s-1.5,7.6)])
            if j in (2,4,6):
                x,y,_=at(a,r,8)
                turn=a+(1.16 if j==4 else -1.32)
                def point(u,v,z):
                    return x+u*cos(turn)-v*sin(turn),y+u*sin(turn)+v*cos(turn),z
                start=point(-6,0,8)
                tip=point(8,0,9.6)
                patch('407437',[start,point(1,-4,8.6),tip])
                patch('97bb40' if j==4 else '6b9732',[start,tip,point(0,4,9)])
