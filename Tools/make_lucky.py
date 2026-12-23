"""Garden reward typography, matching the menu wordmark."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
dest=Path(__file__).resolve().parents[1]/'Content'/'Data'
for name,label,ink in [('Lucky','Lucky!!!','#ffcf65'),('Rare','Rare!','#ffe999'),('Epic','Epic!','#f5c6ff'),('Mythic','Mythic!','#ffc17a'),('Ancient','Ancient!','#fff3ad'),('Upgrade','Upgraded!','#bcffac'),('Bloom','Perfect draw!','#f3d5ff'),('Clear','Wave clear!','#fff2bb')]:
    font=ImageFont.truetype('C:/Windows/Fonts/COOPBL.TTF',152)
    x,y,r,b=font.getbbox(label)
    im=Image.new('RGBA',(r-x+48,b-y+58))
    d=ImageDraw.Draw(im)
    for dy,sw,fill in [(16,16,'#0a281f'),(11,10,'#83431e'),(0,10,'#153c2b'),(5,3,'#c07434'),(0,1,ink)]:
        d.text((24-x,16-y+dy),label,font=font,fill=fill,stroke_width=sw,stroke_fill=fill)
    im.save(dest/(name+'.png'))
