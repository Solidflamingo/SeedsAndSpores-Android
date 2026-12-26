# Inherit the rig, palette and hand pivots from the main model.
from pathlib import Path
src=(Path(__file__).parent/'orchard_keeper.py').read_text().split('# The top handle')[0]
src=src.replace('oldpart(name,pivot)',"oldpart('Rest'+name,pivot)").replace("objects['SM_Ranger'+name]","objects['SM_RangerRest'+name]")
src=src.replace('(-6,106.8),(-4,105.65),(-1,105.1),(1,105.2),(4,105.5),(5.6,106)','(-5.8,104.3),(-4,105.3),(-1,106.2),(1,106.2),(4,105.3),(5.6,104.5)')
src=src.replace('(2.5,118.5),(5,118.6),(9,120.1),(11.4,120.45),(15.4,119.4)','(2.5,122.5),(5,122),(9,120.1),(11.4,119.45),(15.4,118.4)')
src=src.replace('(26,y,53),(30,y,51),(31,y,48),(29,y,48-3*reach),(26,y,45)','(27,y,52),(30,y,51),(31+reach*3,y,49),(32+reach*5,y,47),(33+reach*6,y,44+j*.55)')
src=src.replace('max(12,round(n*1.5))','max(16,round(n*2))')
exec(src)

for label,brows,mouth in [
 ('Focus',[(2.5,117.8),(5,118),(9,120.6),(11.4,121.3),(15.4,120.5)],[(-5,105),(-3,105.3),(-1,105.4),(1,105.4),(4,105.3),(5,105.2)]),
 ('Wonder',[(2.5,121),(5,122),(9,123),(11.4,122),(15.4,120.2)],[(-3,105),(-2,107),(0,108),(2,107),(3,105),(0,103)]),
 ('Joy',[(2.5,120),(5,121),(9,122),(11.4,121),(15.4,120)],[(-7,108),(-4,106),(-1,104.6),(1,104.6),(4,106),(7,108)])]:
    code=(tools/'orchard_keeper.py').read_text().split("part('Face'")[0]
    code=code.replace("oldpart(name,pivot)","oldpart('"+label+"'+name,pivot)").replace("objects['SM_Ranger'+name]","objects['SM_Ranger"+label+"'+name]")
    code=code.replace('[(2.5,118.5),(5,118.6),(9,120.1),(11.4,120.45),(15.4,119.4)]',str(brows))
    code=code.replace('[(-6,106.8),(-4,105.65),(-1,105.1),(1,105.2),(4,105.5),(5.6,106)]',str(mouth))
    if label=='Wonder':code+="oval(wine,front(0,105.6,.52),(.75,2.9,2.7),n=16)"+chr(10)
    if label=='Joy':code+="oval(wine,front(0,106,.63),(.73,4.7,1.74),n=16);oval(cream,front(0,106.7,1.15),(.47,3.8,.67),n=14)"+chr(10)
    exec(code+"part('Face',(1,0,96))")
