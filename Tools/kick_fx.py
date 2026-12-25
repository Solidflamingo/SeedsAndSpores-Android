"""Cartoon impact and flight expressions. Blender, 100 cm per tile."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'fusion_meshes.py').read_text().split('# A braided')[0])
# Eye whites intersect the crosses. Round tips keep the strokes legible at small sizes.
for x in (-11,11):
    oval('25182b',(x,0,0),(11.9,13.8,2),n=16)
    oval('fffbdf',(x,0,1.5),(10.9,12.6,2.2),n=16)
    for sign in (-1,1):
        a=(x-5*sign,-6,4)
        b=(x+5*sign,6,4)
        rod('25182b',a,b,2.45,n=10)
        for q in (a,b):oval('25182b',q,(2.45,)*3,n=8)
save('SM_KickEyes')
for j in range(8):
    a=tau*j/8
    r=12+(j*7)%6
    oval('fff6cd' if j%3 else 'fffbdf',(19*cos(a),19*sin(a),(-1)**j*5),(r,r,r),n=12)
oval('fffbdf',(0,0,5),(23,23,21),n=14)
save('SM_KickCloud')
for j in range(9):
    a=tau*j/9
    r=50 if j%2 else 68
    rod('ffd632' if j%2 else 'fffbdf',(23*cos(a),23*sin(a),0),(r*cos(a),r*sin(a),0),4,.25,7)
save('SM_KickFlash')
assert size==len(palette)
