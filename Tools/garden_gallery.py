"""Assemble the local screenshot gallery after running both GardenCheck scenarios."""
from pathlib import Path
from html import escape
from shutil import copy2
from zipfile import ZipFile, ZIP_STORED
import struct

project = Path(__file__).resolve().parents[1]
folder = project.parent / 'Previews' / 'Garden Tour'
folder.mkdir(exist_ok=True)
shots = project / 'Saved' / 'Screenshots' / 'FieldGuide'
sections = [
    ('The maze', 'Staged layout with live combat in wave 49', [
        ('MazeVolley','The first switchback'),('MazeFire','Inside the maze'),
        ('MazeSelected','Royal Black Bat Flower selected'),('MazeTurn','Following the turn'),
        ('MazeWide','From the entrance'),('MazeClose','The central towers'),
        ('MazeOverview','The outer wall')]),
    ('The opening wave','The opening test uses a fixed seed draw to show a combination.',[
        ('Opening','The keeper and the first checkpoint'),('Draft','Five seeds and a recipe'),
        ('Defense','Silver Ragwort and four rocks'),('Combat','Defending the cobblestones'),
        ('Intermission','Preparing for wave two')]),
    ('Seed growth','Staged comparisons with the same game camera and models.',[
        ('GrowthA','Oak, Amethyst Deceiver, Poppy and Bluebell'),
        ('GrowthB','Watermoss, Edelweiss, Oyster and Sunflower'),
        ('Sprouting','Dormant seeds and buds'),('Lineup','The same garden awake')]),
    ('Combinations','Staged comparisons of all 71 combination and upgrade forms.',[
        ('Bloodroot','Bloodroot ingredients and upgrades'),
        ('Evolution','Bloodroot, American Lotus and Black Hellebore'),
        ('EvolutionB','King Protea, Italian Clematis and Ghost Pipe'),
        ('Hybrids','The first 13 hybrid plants'),('SporeCast','The 12 walkable spore colonies'),
        ('Orchard','Early upgrades'),('Elders','Rare blooms and the crowned Garden Keeper')]),
    ('Field guide','Portraits and recipes in the game interface.',[
        ('Seeds','Dormant forms'),('SeedTowers','Awake forms'),
        ('FieldGuide','Hybrid recipes'),('Spores','Spore ingredients'),('Upgrades','Upgraded forms')])]
files=[]
body=[]
sampler=folder.parent/'Sound Garden.html'
if sampler.exists():
    copy2(sampler,folder/sampler.name)
    files.append(sampler.name)
    body.append('<nav><a href="Sound Garden.html">Listen to the sound garden</a></nav>')
for clip,title,note in [
    ('Wave 5.mp4','Wave 5','Ground wave with a fixed seed draw and live combat'),
    ('Wave 8.mp4','Wave 8','Flying wave from the same run'),
    ('Wave Three Botanical.mp4','Wave three at the bend','Fixed seed draw with live combat'),
    ('Garden Combat.mp4','Race wave 49','Staged maze with live combat')]:
    if (folder.parent/clip).exists():
        copy2(folder.parent/clip,folder/clip)
        files.append(clip)
        body.append(f'<section><h2>{title}</h2><p>{note} • Stereo game sound</p><video controls preload="metadata" style="width:100%;max-height:76vh" src="{clip}"></video></section>')
for index,(name,description,rows) in enumerate(sections):
    body.append(f'<section id="s{index}"><h2>{escape(name)}</h2><p>{escape(description)}</p><div class="grid">')
    for stem,title in rows:
        source=shots/(stem+'.png')
        with source.open('rb') as f:
            assert struct.unpack('>II',f.read(24)[16:24])==(1920,1080)
        copy2(source,folder/source.name)
        files.append(source.name)
        body.append(f'<a class="shot" href="{source.name}"><img src="{source.name}" width="1920" height="1080" loading="lazy" alt="{escape(title)}"><span>{escape(title)}</span></a>')
    body.append('</div></section>')
nav=''.join(f'<a href="#s{i}">{name}</a>' for i,(name,_,_) in enumerate(sections))
page="""<!doctype html><html lang="en"><meta charset="utf-8"><title>Seeds and Spores • Garden tour</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
*{box-sizing:border-box}body{background:#0e201f;color:#fff2ce;margin:auto;width:min(94%,1520px);padding:4vw 0;font:17px system-ui}
h1,h2{font-family:Georgia,serif;font-weight:500;margin:0}h1{font-size:clamp(2.7rem,6vw,6rem);letter-spacing:-.04em}
small{color:#fbd283;letter-spacing:.17em;text-transform:uppercase;font-weight:bold}h2{font-size:2.3rem}p{color:#b6d7c6;margin:8px 0 22px}
nav{display:flex;gap:10px;flex-wrap:wrap;padding:20px 0}a{color:#ffdfa4;text-decoration:none}nav a,button{border:1px solid #7d946a;color:#ffdfa4;background:#193934;border-radius:24px;padding:9px 16px;font:inherit;cursor:pointer}
section{padding:2rem 0;border-top:1px solid #33504b}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(480px,100%),1fr));gap:22px}
.shot{display:block;border-radius:14px;overflow:hidden;background:#1c3733;border:1px solid #36554d}span{display:block;padding:13px 18px}
a:hover,button:hover{border-color:#eaca84;color:white}img{display:block;width:100%;height:auto}
dialog{border:0;padding:0;background:#0b1816;color:inherit;width:min(98vw,1920px);max-width:98vw;max-height:99vh}dialog::backdrop{background:#041111ed}
dialog img{object-fit:contain;max-height:84vh}footer{display:flex;align-items:center;justify-content:center;gap:10px;flex-wrap:wrap;padding:10px}
@media(max-width:640px){footer{font-size:13px}footer span{width:100%;text-align:center}}
</style>
<small>Unreal Engine 5.8 &nbsp; • &nbsp; COUNT captures at 1920 × 1080</small>
<h1>Seeds and Spores</h1><nav>NAV</nav>SECTIONS
<dialog><img id="photo" alt=""><footer><button id="prev">Previous</button><span id="caption"></span>
<button id="next">Next</button><a id="full" target="_blank">Full size</a><button id="close">Close</button></footer></dialog>
<script>
const cards=[...document.querySelectorAll('.shot')], box=document.querySelector('dialog'), el=id=>document.getElementById(id);
let now=0;
function show(i){
 now=(i+cards.length)%cards.length;
 const card=cards[now];
 el('photo').src=el('full').href=card.href;
 el('photo').alt=card.textContent;
 el('caption').textContent=(now+1)+' of '+cards.length+'   •   '+card.textContent;
 if(!box.open)box.showModal();
}
cards.forEach((card,i)=>card.onclick=e=>{if(!e.ctrlKey&&!e.metaKey){e.preventDefault();show(i)}});
el('prev').onclick=()=>show(now-1);el('next').onclick=()=>show(now+1);el('close').onclick=()=>box.close();
box.onkeydown=e=>{if(e.key==='ArrowLeft')show(now-1);if(e.key==='ArrowRight')show(now+1)};
</script></html>"""
(folder/'index.html').write_text(page.replace('COUNT',str(sum(n.endswith('.png') for n in files))).replace('NAV',nav).replace('SECTIONS',''.join(body)),encoding='utf-8')
with ZipFile(folder.parent/'Garden Tour.zip','w',ZIP_STORED) as z:
    for name in ['index.html']+files:z.write(folder/name,name)
for stem in ['GrowthA','GrowthB','Hybrids','SporeCast','Evolution','EvolutionB','Bloodroot','Elders','Orchard','Lineup']:
    copy2(shots/(stem+'.png'),folder.parent/(('PlantLineup' if stem=='Lineup' else stem)+'.png'))
print(len(files),'screenshots and movies in',folder)
