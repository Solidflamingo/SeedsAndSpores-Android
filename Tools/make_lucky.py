"""Garden reward typography, matching the menu wordmark."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
dest=Path(__file__).resolve().parents[1]/'Content'/'Data'
labels=[('Common','Common','#fff4ca'),('Uncommon','Uncommon!','#adff93'),('Lucky','Lucky!!!','#ffcf65'),('Rare','Rare!','#ffe999'),('Epic','Epic!','#f5c6ff'),('Mythic','Mythic!','#ffc17a'),('Ancient','Ancient!','#fff3ad'),('Upgrade','Upgraded!','#bcffac'),('Bloom','Perfect draw!','#f3d5ff'),('Clear','Wave clear!','#fff2bb'),('Streak','Flawless!','#bcffac'),('Grown','Combined!','#ffde86')]
# Pest names are shared by the standard and extreme variants.
import csv
pests={}
with (dest.parents[2]/'Source/GrovePests/ClassicPests.csv').open(encoding='utf-8-sig') as source:
    for row in csv.DictReader(source):
        test=row['Encounter']=='Damage test'
        key=('Test' if test else 'Wave')+row['Wave']
        title=row['Proposed pest'].title()
        if not test:
            title={'Sawfly':'Sawflies','Aurora Butterfly':'Aurora Butterflies','Rose Mantis':'Rose Mantises'}.get(title,title+'s')
        pests[key]=title+'!'
for key,title in pests.items():
    labels.append((key,title,'#ffd47b' if key.startswith('Wave') else '#f6ceff'))
labels.extend([('WaveBugs','Garden Bugs!','#ffd47b'),('TestBug','Damage Test!','#f6ceff')])
labels.extend([("SporeQuestion","What's this??","#ffcf65"),("SporeDiscovery","We found a spore!!!","#c6ff7c")])
for name,label,ink in labels:
    font=ImageFont.truetype('C:/Windows/Fonts/COOPBL.TTF',152)
    x,y,r,b=font.getbbox(label)
    im=Image.new('RGBA',(r-x+48,b-y+58))
    d=ImageDraw.Draw(im)
    for dy,sw,fill in [(16,16,'#0a281f'),(11,10,'#83431e'),(0,10,'#153c2b'),(5,3,'#c07434'),(0,1,ink)]:
        d.text((24-x,16-y+dy),label,font=font,fill=fill,stroke_width=sw,stroke_fill=fill)
    if name.startswith(('Wave','Test')) and im.width>1100:
        im=im.resize((1100,round(im.height*1100/im.width)),Image.Resampling.LANCZOS)
    im.save(dest/(name+'.png'))
