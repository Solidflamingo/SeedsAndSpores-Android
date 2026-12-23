from pathlib import Path
import struct,subprocess,io
from PIL import Image,ImageDraw,ImageFont
p=Path(__file__).resolve().parent.parent
dest=p/'Content'/'Data'
ff=next((p/'Saved'/'VideoTools').rglob('ffmpeg*.exe'))
from pack_landing import pack
pack("grove","Dewdrop",960)
# Render the wordmark as typography, with the foliage added in Unreal.
im=Image.new('RGBA',(1200,540))
d=ImageDraw.Draw(im)
for x,y,size,word,colour in [(579,119,245,'Seeds','#fff2bb'),(601,353,221,'Spores','#ffcf65'),(98,294,144,'&','#a6e674')]:
 font=ImageFont.truetype('C:/Windows/Fonts/COOPBL.TTF',size)
 for dy,sw,fill in [(24,23,'#0a281f'),(18,14,'#83431e'),(0,15,'#153c2b'),(7,4,'#c07434'),(0,1,colour)]:
  d.text((x,y+dy),word,font=font,anchor='mm',fill=fill,stroke_width=sw,stroke_fill=fill)
im.save(dest/'Wordmark.png')
