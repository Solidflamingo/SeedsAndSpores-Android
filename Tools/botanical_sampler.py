"""Self-contained browser audition sheet for two performances of each cue."""
import base64, html, wave, io
from pathlib import Path
import numpy as np
from attack_cast import forms
root=Path(__file__).resolve().parents[2]
exports=root/'Exports'
rows=[
('Seeds',[
('h00U','Oak','Acorn knock'),('h00T','Poppy','Pod rattle'),('h03V','Watermoss','Bouncing droplets'),('h00W','Bluebell','Ceramic chimes'),
('e004','Sunflower','Sun disk'),('h00Y','Edelweiss','Drifting down'),('h00V','Amethyst Deceiver','Mushroom spring'),('h00X','Oyster','Pearl scatter')]),
('Combinations',[
('h01A','Silver Ragwort','Leaf pinwheel'),('h018','Jade Vine','Lashing stem'),('h01O','Bloodroot','Roots and sap'),('h05E','Solar Blood Lily','Crackling embers'),
('h04Y','Royal Black Bat Flower','Wing flutter'),('h017','Panicle Hydrangea','Petal burst')]),
('Spores',[('n008','Monkshood','Puffball cloud'),('n002','Purple Passionflower','Ripple')]),
('Enemy defeats',[('0','Beetle','Shell tick'),('2','Grub','Soft plop'),('1','Flier','Wing flutter')])]
import json
towers=json.loads((root/'Project/Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
def enc(blob):return base64.b64encode(blob).decode('ascii')
def audio(style,i,enemy):
    mix=np.zeros(15000)
    for offset,part,gain in [(0,'Cast',.58 if enemy else 1), (3308,'Hit',.574)]:
        with wave.open(str(exports/'BotanicalFX'/f'SFX_{style}{part}{i}.wav'),'rb') as src:
            samples=np.frombuffer(src.readframes(src.getnframes()),dtype='<i2')
        mix[offset:offset+len(samples)]+=samples*gain
        if enemy:break
    buf=io.BytesIO()
    with wave.open(buf,'wb') as out:
        out.setparams((1,2,22050,0,'NONE',''))
        out.writeframes(np.clip(mix,-32767,32767).astype('<i2').tobytes())
    return enc(buf.getvalue())
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Seeds and Spores • Sound garden</title><style>
*{box-sizing:border-box}body{max-width:1260px;margin:auto;background:#102423;color:#ffefc9;padding:3.2vw 4vw 7vw;font:16px system-ui}
h1,h2{font-family:Georgia,serif;font-weight:normal;margin:8px 0 14px}h1{font-size:clamp(36px,6vw,74px);letter-spacing:-.035em}
h2{margin-top:30px;font-size:28px}p{color:#c2dabe}small{letter-spacing:.16em;color:#eabb73;text-transform:uppercase}
section{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(230px,100%),1fr));gap:12px}
button{display:flex;align-items:center;gap:10px;background:linear-gradient(135deg,#274f3e,#172f2d);color:inherit;cursor:pointer;text-align:left;border:1px solid #476249;border-radius:18px;font:inherit;padding:12px 10px;min-height:110px}
button:hover,button.on{border-color:#eab462;background:#315541}
img{width:70px;height:70px;object-fit:contain}span{display:block;color:#a8c7b2;font-size:14px;margin-top:4px}
i{display:block;font:12px system-ui;color:#ffcb77;margin-top:7px}
</style><small>Seeds and Spores</small><h1>Sound garden</h1>
<p>Choose a plant to hear its cast and impact. Click again for a second take. Enemy sounds play on their own.</p>"""
for title,entries in rows:
    page+=f'<h2>{title}</h2><section>'
    for code,name,desc in entries:
        enemy=len(code)==1
        style=['FadeBug','FadeWing','FadeGrub'][int(code)] if enemy else forms[towers[code]['family'] or code]
        icon=exports/(f'Sprouts/T_IconPest{code}.png' if enemy else f'Nursery/T_IconCrown{code}.png')
        page+=f'<button><img alt="" src="data:image/png;base64,{enc(icon.read_bytes())}"><div>{html.escape(name)}<span>{desc}</span><i>▶ Play</i></div>'
        for i in (0,1):page+=f'<audio preload="none" src="data:audio/wav;base64,{audio(style,i,enemy)}"></audio>'
        page+='</button>'
    page+='</section>'
page+="""<script>
let current;
for(const b of document.querySelectorAll("button")){
 let idx=0;
 b.onclick=()=>{
  if(current){current.pause(); current.parentElement.classList.remove("on")}
  current=b.querySelectorAll('audio')[idx]; current.currentTime=0;
  b.classList.add('on');b.querySelector('i').textContent='▶ Take '+(idx+1);
  current.onended=()=>b.classList.remove('on');current.play();idx=1-idx;
 }
}
</script></html>"""
(root/'Previews'/'Sound Garden.html').write_text(page,encoding='utf-8')

