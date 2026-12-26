const fs=require("fs"),{Resvg}=require("@resvg/resvg-js"),{PNG}=require("pngjs")
let seed=37,doc="",ink="#352c27",cream="#ffe9b3",pi=Math.PI,cos=Math.cos,sin=Math.sin
function r(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
function add(x){doc+=x+'\n'}
function shape(tag,attr,c,s='none',w=0,opt=''){add('<'+tag+' '+attr+' fill="'+c+'" stroke="'+s+'" stroke-width="'+w+'" '+opt+'/>')}
function p(d,c,s,w,opt){shape('path','d="'+d+'"',c,s,w,opt)}
function e(x,y,a,b,c,s,w,opt){shape('ellipse','cx="'+x+'" cy="'+y+'" rx="'+a+'" ry="'+b+'"',c,s,w,opt)}
function rect(x,y,a,b,c,opt){shape('rect','x="'+x+'" y="'+y+'" width="'+a+'" height="'+b+'"',c,'none',0,opt)}
function l(d,c,w,opt){p(d,'none',c,w,opt)}
function g(x,y,ang=0,sc=1,s2=sc){add('<g transform="translate('+x+' '+y+') rotate('+ang+') scale('+sc+' '+s2+')">')}
function end(){add('</g>')}
function star(x,y,s,c,ang=0){g(x,y,ang,s);p("M0 -1 Q.11 -.1 .72 0 Q.12 .11 0 1 Q-.08 .12 -.72 0 Q-.09 -.11 0 -1",c);end()}
function dots(x,y,a,b,n,c,sz){for(let j=0;j<n;j++){let t=r()*pi*2,d=Math.sqrt(r()),w=(.24+r())*sz;e(x+a*d*cos(t),y+b*d*sin(t),w,w*.72,c)}}
function lady(x,y,sc,ang){
g(x,y,ang,sc)
for(let a of [-26,1,22])l('M'+a+' -13 l-4 22',ink,6)
p("M-42 0 C-44 -46 22 -59 33 -5 Q24 5 -42 0",ink,ink,6)
p("M-40 -9 Q-31 -51 7 -34 L-2 -5 Q-20 -2 -40 -9","#f84a29")
e(15,-12,6,8,cream);e(17,-12,2.6,5,ink)
l("M19 -24 Q27 -41 39 -37 M11 -27 Q12 -44 18 -49",ink,4)
e(39,-37,4,4,ink); e(18,-50,4,4,ink)
e(-13,-26,6,5,ink);e(-29,-15,5,5,ink);e(-14,-9,3,3,ink)
end()
}
function finish(name,noise=1,distort=1,W=2400){
let svg='<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="960" viewBox="0 0 1920 960" stroke-linecap="round" stroke-linejoin="round">'+doc+'</svg>'
fs.writeFileSync('Art/'+'MendedBase.svg',svg)
const leaves=[]
svg=svg.replace(/<g id="(small|large)">([\s\S]*?)<\/g>/g,(_,id,paths)=>{leaves.push(paths);return ''})
// Separate cut-paper leaves with the same handmade edge and felt grain.
const art=new Resvg(svg,{fitTo:{mode:"width",value:W}}).render()
let src=art.pixels,w=art.width,h=art.height,out=new PNG({width:w,height:h})
function field(n){let mx=Math.ceil(w/n)+1,my=Math.ceil(h/n)+1,buf=new Float32Array(mx*my);for(let i=0;i<buf.length;i++)buf[i]=r()-.5;
return (x,y)=>{let a=x/n,b=y/n,m=a|0,k=b|0,ii=k*mx+m,t=a-m,f=b-k;return (buf[ii]*(1-t)+buf[ii+1]*t)*(1-f)+(buf[ii+mx]*(1-t)+buf[ii+mx+1]*t)*f}}
let c=field(4),f=field(15),m=field(80),micro=field(2.1),rag=field(3),cut=field(12),grain=field(1.6)
for(let y=0;y<h;y++)for(let x=0;x<w;x++){
let i=4*(y*w+x),u=distort*(1.8*rag(x,y)+2.4*cut(x,y)+.8*(r()-.5)),v=distort*(1.7*c(x,y)+2.7*f(x,y)+.8*(r()-.5))
let xx=Math.min(w-1.001,Math.max(0,x+u)), yy=Math.min(h-1.001,Math.max(0,y+v)),row=(yy|0)*w,col=xx|0,k=4*(row+col),a=xx-col,b=yy-(yy|0)
let val=noise*(22*(r()-.5)+16*micro(x,y)+10*c(x,y)+8*f(x,y)+6*m(x,y)+6*grain(x,y))
for(let t=0;t<3;t++,k++){let line1=src[k]*(1-a)+src[k+4]*a,line2=src[k+4*w]*(1-a)+src[k+4*w+4]*a
out.data[i+t]=Math.min(255,Math.max(0,Math.round(line1*(1-b)+line2*b+val)))}
out.data[i+3]=255}
for(const [n,x0,y0] of [[0,928,144],[1,1312,72]]){
 const svgLeaf='<svg xmlns="http://www.w3.org/2000/svg" width="480" height="300" viewBox="'+(x0-1320)+' '+y0+' 384 240" stroke-linecap="round" stroke-linejoin="round">'+leaves[n]+'</svg>'
 const s=PNG.sync.read(new Resvg(svgLeaf).render().asPng())
 const leaf=new PNG({width:480,height:300})
 for(let y=0;y<300;y++)for(let x=0;x<480;x++){
   const X=x+x0*1.25,Y=y+y0*1.25,i=(y*480+x)*4
   const k=4*(Math.min(299,Math.max(0,Math.round(y+1.9*c(X,Y)+2*f(X,Y))))*480+Math.min(479,Math.max(0,Math.round(x+2*rag(X,Y)+2*cut(X,Y)))))
   const fuzz=21*(r()-.5)+19*micro(X,Y)+14*c(X,Y)+11*f(X,Y)+8*m(X,Y)
   for(let j=0;j<3;j++)leaf.data[i+j]=Math.min(255,Math.max(0,s.data[k+j]+fuzz))
   leaf.data[i+3]=s.data[k+3]
 }
 fs.writeFileSync('Art/Sprout'+n+'.png',PNG.sync.write(leaf))
}
const glow=new PNG({width:256,height:256})
for(let i=0;i<65536;i++){
 const d=((i%256-127.5)**2+(Math.floor(i/256)-127.5)**2)/16256
 glow.data.fill(255,i*4,i*4+3)
 glow.data[4*i+3]=Math.round(255*Math.max(0,1-d)**3)
}
fs.writeFileSync('Art/Sunpool.png',PNG.sync.write(glow))
fs.writeFileSync('Art/'+'MendedBase.png',PNG.sync.write(out));console.log(name,w,h)
}
module.exports={p,e,l,g,end,star,lady,dots,rect,finish,add,r,cos,sin,pi}
