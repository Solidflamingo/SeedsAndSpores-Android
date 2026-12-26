// Garden sign and matching cabinet. Run beside the Fabric034 swatch used by counters.js.
const fs=require('fs'),{Resvg}=require('@resvg/resvg-js'),{PNG}=require('pngjs')
const wool=fs.readFileSync('swatch.gray')
const avg=wool.reduce((a,b)=>a+b,0)/wool.length
function make(sign){
 const w=sign?1012:1560,h=sign?100:565,b=sign?9:32
 const rect=(x,y,width,height,r,c)=>'<rect x="'+x+'" y="'+y+'" width="'+width+'" height="'+height+'" rx="'+r+'" fill="'+c+'"/>'
 const inset=(i,y,r,c)=>rect(i,y,w-2*i,h-2*i-7,r,c)
 const grad=(n,c)=>'<linearGradient id="'+n+'" x2="0" y2="1">'+c.map((v,i)=>'<stop offset="'+i/(c.length-1)+'" stop-color="'+v+'"/>').join('')+'</linearGradient>'
 let s='<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'"><defs>'+grad('elm',['#db985b','#ac6033','#844122'])+grad('velvet',['#112123','#183831','#102824'])+grad('gold',['#ffdf8b','#c8792e'])+'</defs>'
 const r=sign?23:40
 s+=inset(0,7,r,'#291912')+inset(1,4,r,'#633021')+inset(1,0,r,'#ffe199')+inset(2,3,r,'url(#elm)')
 s+=inset(b-2,b,r-6,'#e5a657')+inset(b,b-2,r-6,'#4e2418')+inset(b+3,b+2,r-8,'url(#velvet)')
 for(const x of [sign?18:17,w-(sign?18:17)])for(const y of (sign?[19]:[21,h-26])){
  for(const [offset,radius,c] of [[2,10,'#351c0f'],[0,9,'url(#gold)'],[-1,5,sign?'#42251c':'#ffd694']])
   s+='<circle cx="'+x+'" cy="'+(y+offset)+'" r="'+radius+'" fill="'+c+'"/>'
 }
 const img=PNG.sync.read(new Resvg(s+'</svg>').render().asPng())
 let seed=54
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const j=(y*w+x)*4
  seed=(Math.imul(seed,1664525)+1013904223)>>>0
  const felt=img.data[j]<img.data[j+1]
  const u=y+2.4*Math.sin(x*.022+y*.08)+.52*Math.sin(x*.036)
  const fibre=wool[(x%1024)+1024*(y%1024)]-avg
  const grain=6*Math.sin(u*1.38)+5*Math.sin(u*.69+x*.014)+4*Math.sin(x*.029)
  const n=6*(seed/4294967296-.5)+(felt?.23*fibre:grain+.11*fibre)
  for(let k=j;k<j+3;k++)img.data[k]=Math.max(0,Math.min(255,img.data[k]+n))
 }
 fs.writeFileSync(process.argv[2]+'/'+(sign?'ElmSign':'ElmBoard')+'.png',PNG.sync.write(img))
}
make(true);make(false)
