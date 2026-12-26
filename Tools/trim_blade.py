from pathlib import Path
root=Path(__file__).resolve().parents[1]
exec((root/'Tools/worktable.py').read_text().split('# Woven gingham')[0])
# Hinge at origin. Each arm runs from a wrapped grip to a tapered cutting edge.
rod('6c3920',(-53,0,0),(0,0,0),3.1,2.8,16)
rod('156653',(-55,0,0),(-28,0,0),4.8,n=20)
for x in range(-54,-27,5):
    rod('e4a83b',(x,0,0),(x+1,0,0),5,n=20)
oval('accad7',(32,0,0),(39,5.8,1.3),n=24)
oval('effffe',(34,-2.8,.6),(32,2.4,1.),n=20)
rod('f6c055',(0,0,-3),(0,0,3),5,n=24)
rod('288277',(0,0,3),(0,0,4),3,n=16)
finish('TrimBlade')
