// Illustrate both states directly on the HUD's existing nine-slice grid.
const fs=require('fs'),{Resvg}=require('@resvg/resvg-js'),{PNG}=require('pngjs')
const faces=[
 // key well, foot, top of face, midpoint, lower edge, reflection, flat backing
 ['#572310','#b44914','#ffcd56','#ffad2b','#f78620','#fff4a9','#995525'],
 ['#061f20','#083a33','#2c8757','#175b40','#114936','#a9da8b','#124835'],
 ['#262632','#3b3946','#8e8b84','#706d6d','#525159','#ece2b2','#504f51']
]
const path=(d,color,a=1)=>'<path d="'+d+'" fill="'+color+'" opacity="'+a+'"/>'
const gradient=(id,stops,horiz=false)=>'<linearGradient id="'+id+'" x1="0" y1="0" x2="'+(horiz?1:0)+'" y2="'+(horiz?0:1)+'">'+stops.map(([at,c,opacity=1])=>'<stop offset="'+at+'" stop-color="'+c+'" stop-opacity="'+opacity+'"/>').join('')+'</linearGradient>'
// Use the same natural felt as the meadow. Source is ambientCG Fabric034 (CC0).
// Decode T_Fabric034.jpg with FFmpeg: -pix_fmt gray -frames:v 1 -f rawvideo swatch.gray
const wool=fs.readFileSync('swatch.gray')
if(wool.length!==1024*1024)throw Error('Expected the 1024 square Fabric034 height swatch')
const mean=wool.reduce((a,b)=>a+b,0)/wool.length
function fibre(u,v){
 const x=Math.floor(u),y=Math.floor(v),dx=u-x,dy=v-y,p=y*1024+x
 return (wool[p]*(1-dx)+wool[p+1]*dx)*(1-dy)+(wool[p+1024]*(1-dx)+wool[p+1025]*dx)*dy-mean
}
function felt(x,y){
 const px=x-20,py=(y-43+294)%294
 const edgeX=Math.max(108-px,0,px-1535)/98,edgeY=Math.max(96-py,0,py-141)/88
 const inside=Math.max(0,Math.min(1,(1-edgeX*edgeX-edgeY*edgeY)*5,(py-10)/23))
 if(!inside)return 0
 // Correct for horizontal compression on wide UI faces; preserve the highlight and dark base.
 const u=26+x*.24,v=24+y*.44
 const nap=fibre(u,v)*.65+fibre(u+.85,v+.85)*.175+fibre(u-.85,v-.85)*.175
 return Math.min(18,Math.max(-18,nap*.34))*inside
}

for(const cap of [false]){
let svg='<svg xmlns="http://www.w3.org/2000/svg" width="1672" height="941">'
for(let i=0;i<faces.length;i++){
 const [dark,foot,hi,mid,low,glint,still]=faces[i]
 svg+='<g transform="translate(20 '+(43+i*294)+')">'
 const paint='url(#paint'+i+')', shade='url(#foot'+i+')', sheen='url(#bounce'+i+')'
 svg+='<defs>'+gradient('paint'+i,[[0,glint,.98],[.06,hi],[.35,mid],[.88,mid],[1,low]])+gradient('foot'+i,[[0,dark],[.02,foot],[.064,low,.52],[.20,foot],[.77,foot],[.98,foot],[1,dark]],true)+gradient('bounce'+i,[[0,glint,.28],[.40,glint,.07],[1,glint,0]])+'</defs>'
 if(cap){
  // The face steps forward from a deep, continuous side wall.
  svg+=path('M4 102 Q4 6 108 6 H1535 Q1639 6 1639 102 V173 Q1639 266 1535 266 H108 Q4 266 4 173Z',dark)
  svg+=path('M11 110 Q11 20 108 20 H1535 Q1632 20 1632 110 V166 Q1632 257 1535 257 H108 Q11 257 11 166Z',shade)
  svg+=path('M10 96 Q10 5 108 5 H1535 Q1633 5 1633 96 V141 Q1633 229 1535 229 H108 Q10 229 10 141Z',paint)
  svg+=path('M11 90 Q11 5 108 5 H1535 Q1632 5 1632 90 V112 H11Z',sheen)
  svg+=path('M32 68 Q41 21 102 20 Q119 21 115 29 Q113 36 91 36 Q60 38 46 68 Q36 85 32 68',glint,.85)
  svg+=path('M29 94 Q32 80 41 84 Q49 87 43 101 Q40 112 31 108 Q25 105 29 94',glint,.53)
 }else{
  const woolTone=[['#9b522a','#87421e'],['#18553f','#103f32'],['#67534e','#513e3d']][i]
  svg+='<defs>'+gradient('warp'+i,[[0,woolTone[0]],[1,woolTone[1]]])+'</defs>'
  svg+=path('M8 86 Q8 10 98 10 H1545 Q1635 10 1635 86 V180 Q1635 259 1545 259 H98 Q8 259 8 180Z','url(#warp'+i+')')
  if(i) {
    const sprig=(i===1?'#c2dc89':'#ffe6b1'),stem=(i===1?'#86b36a':'#e7bc8c')
    svg+='<g transform="translate(1620 22) scale(-1 1)">'
    svg+=path('M23 41 Q55 16 93 27 Q65 56 23 41Z',sprig,.89)
    svg+=path('M21 43 Q45 66 17 104 Q5 73 21 43Z',stem,.94)
    svg+=path('M28 34 Q31 6 56 11 Q51 28 28 34Z',stem,.82)
    svg+='</g>'
  }
 }
 svg+='</g>'
}
svg+='</svg>'
const base='Art/GardenCounters'
fs.writeFileSync(base+'.svg',svg)
const out=PNG.sync.read(new Resvg(svg,{fitTo:{mode:'width',value:1254}}).render().asPng())
let seed=553
for(let j=0;j<out.data.length;j+=4){
 if(!out.data[j+3])continue
 seed=(Math.imul(1664525,seed)+1013904223)>>>0
 const i=j/4,x=i%out.width,y=Math.floor(i/out.width)
 const noise=6*(seed/4294967296-.5)+felt((x+.5)*1672/out.width,(y+.5)*941/out.height)
 for(let k=j;k<j+3;k++)out.data[k]=Math.max(0,Math.min(255,Math.round(out.data[k]+noise)))
}
fs.writeFileSync(base+'.png',PNG.sync.write(out))
}
