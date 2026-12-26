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
# A broken crown of curling, foil-edged rays. Front faces read over earth and leaves.
for j in range(12):
    a=tau*j/12
    r=[57,39,51,33][j%4]
    def pos(radius,b,z):return (radius*cos(a+b),radius*sin(a+b),z)
    c='ffd632' if j%2 else 'fffbdf'
    branch(c,[pos(11,0,-3),pos(19,.02,0),pos(28,.07,4),pos(r,.16,10+j%4)],4.8,.1)
    if j%2==0:
        rod('fffbdf',pos(19,.18,3),pos(r*.86,.21,8),2.2,.16,9)
        oval('ffd632',pos(r+5,.17,13),(2.2,2.2,3.2),n=10)
save('SM_KickFlash')
assert size==len(palette)
