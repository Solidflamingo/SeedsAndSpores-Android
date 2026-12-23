from pathlib import Path
import struct,subprocess,io
from PIL import Image,ImageDraw,ImageFont
p=Path(__file__).resolve().parent.parent
dest=p/'Content'/'Data'
ff=next((p/'Saved'/'VideoTools').rglob('ffmpeg*.exe'))
# Store independently decodable frames at 16.4 fps with no audio or platform codec dependency.
with (dest/'Dewdrop.frames').open('wb') as f:
 with subprocess.Popen([str(ff),'-loglevel','error','-i',str(p.parent/'Previews'/'Dewdrop'/'Dewdrop.mp4'),'-vf',r'select=not(mod(n\,2)),scale=1024:576','-fps_mode','passthrough','-pix_fmt','rgb24','-f','rawvideo','-'],stdout=subprocess.PIPE) as proc:
  for i in range(256):
   frame=Image.frombytes('RGB',(1024,576),proc.stdout.read(1024*576*3))
   b=io.BytesIO()
   frame.save(b,'JPEG',quality=89,subsampling=0)
   f.write(struct.pack('<I',b.tell()))
   f.write(b.getvalue())
  assert proc.wait()==0
# Render the wordmark as typography, with the foliage added in Unreal.
im=Image.new('RGBA',(1200,540))
d=ImageDraw.Draw(im)
for x,y,size,word,colour in [(579,119,245,'Seeds','#fff2bb'),(601,353,221,'Spores','#ffcf65'),(98,294,144,'&','#a6e674')]:
 font=ImageFont.truetype('C:/Windows/Fonts/COOPBL.TTF',size)
 for dy,sw,fill in [(24,23,'#0a281f'),(18,14,'#83431e'),(0,15,'#153c2b'),(7,4,'#c07434'),(0,1,colour)]:
  d.text((x,y+dy),word,font=font,anchor='mm',fill=fill,stroke_width=sw,stroke_fill=fill)
im.save(dest/'Wordmark.png')
