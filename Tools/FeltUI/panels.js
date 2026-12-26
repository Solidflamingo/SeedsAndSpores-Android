// Flat panel, nine-slice reference 1672 x 941. The HUD places the flower sprigs separately.
// Use the same ambientCG Fabric034 CC0 height field as the button faces.
const fs=require('fs'),{Resvg}=require('@resvg/resvg-js'),{PNG}=require('pngjs')
const wool=fs.readFileSync('swatch.gray')
if(wool.length!==1024*1024) throw Error('Decode the project Fabric034 swatch to 1024x1024 gray')
const mean=wool.reduce((a,b)=>a+b,0)/wool.length
function fibre(u,v){
 const x=Math.floor(u),y=Math.floor(v),dx=u-x,dy=v-y,p=y*1024+x
 return (wool[p]*(1-dx)+wool[p+1]*dx)*(1-dy)+(wool[p+1024]*(1-dx)+wool[p+1025]*dx)*dy-mean
}
let s='<svg xmlns="http://www.w3.org/2000/svg" width="1672" height="941" viewBox="0 0 1672 941" stroke-linecap="round">'
s+='<rect x="2" y="3" width="1668" height="933" rx="59" fill="#0e352f"/>'
s+='<rect x="14" y="15" width="1644" height="909" rx="50" fill="#0e352f"/>'
for(const [x,dx] of [[30,1],[1642,-1]])for(const [y,dy] of [[31,1],[908,-1]]){
 s+='<g transform="translate('+x+' '+y+') scale('+dx+' '+dy+')">'
 s+='<path d="M18 53 Q16 28 48 20 Q47 45 18 53Z" fill="#9fab76"/><path d="M55 26 Q76 38 67 54 Q51 44 55 26Z" fill="#789368"/>'
 s+='<path d="M17 55 Q27 39 40 30 M58 32 L65 52" stroke="#37583f" stroke-width="3.5" fill="none"/></g>'
}
s+='</svg>'
fs.writeFileSync('Art/FeltPanel.svg',s)
const out=PNG.sync.read(new Resvg(s).render().asPng())
for(let y=0;y<out.height;y++)for(let x=0;x<out.width;x++){
 const k=4*(y*out.width+x)
 if(!out.data[k+3])continue
 const u=14+x*.59,v=22+y*.83
 const nap=fibre(u,v)*.65+fibre(u+.85,v+.85)*.175+fibre(u-.85,v-.85)*.175
 const grain=Math.max(-8,Math.min(8,.143*nap))
 for(let i=k;i<k+3;i++)out.data[i]=Math.min(255,Math.max(0,Math.round(out.data[i]+grain)))
}
fs.writeFileSync('Art/FeltPanel.png',PNG.sync.write(out))
