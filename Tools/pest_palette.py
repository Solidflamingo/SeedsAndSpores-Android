from PIL import Image,ImageDraw
from pathlib import Path
folder=Path('../Exports/GrovePests')
im=Image.new('RGB',(512,512))
d=ImageDraw.Draw(im)
for j,color in enumerate((folder/'palette.txt').read_text().split()):
 x=j%16*32;y=j//16*32;d.rectangle((x,y,x+31,y+31),'#'+color)
im.save(folder/'T_Critters.png')
