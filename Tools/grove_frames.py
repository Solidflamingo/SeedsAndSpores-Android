"""Carved fruitwood and painted garden borders. Run from grove_ui.py."""
def flower(x,y,r):
    for j in range(5):
        a=j*2*pi/5
        circle(x+cos(a)*r*.66,y+sin(a)*r*.66,r*.49,'fff0cd')
    circle(x,y,r*.46,'ed9950')
def bough(x,y,sg,size):
    def xy(u,v):return (x+sg*u*size,y+v*size)
    for p,c in [(4,'301e23'),(2,'be8844')]:
        line([xy(0,0),xy(18,-10),xy(33,-12),xy(44,-9)],c,p*size)
    for a,b,c,e,w,color in [(3,-1,4,-27,7,'477744'),(6,-4,21,-27,7,'76aa4d'),(12,-7,35,-21,6,'b7cf5f'),(20,-10,43,-5,5,'567f40'),(18,-10,33,-1,5,'81a744')]:
        leaf(*xy(a,b),*xy(c,e),size*(w+1.4),'223530')
        leaf(*xy(a,b),*xy(c,e),size*w,color)
    flower(*xy(12,-9),6*size)
    circle(*xy(6,-17),2.5*size,'e66442')
    circle(*xy(5,-18),.95*size,'ffe496')
def carve(name,w,h,top,bot,kind):
    init(w,h,2 if w<400 else 1)
    def shape(i):
        r=min(h*.29,18) if kind!='key' else 9
        a,b=i,i+.8;e,f=w-i-1,h-i-1
        return pts([(a+r,b+1),(a+w*.35,b),(a+w*.64,b+1),(e-r,b),(e-4,b+4),(e,b+r),(e-1,f-r),(e-5,f-4),(e-r,f),(w*.57,f-1),(w*.27,f),(a+r,f),(a+4,f-4),(a,f-r),(a,b+r),(a+4,b+4)])
    colors=['1c1820','553326','d89a54','8f4b2a','6e3a29','b77237','f2c071','382421'] if kind=='big' else ['231d21','81543a','d39c58','493028']
    for i,c0 in enumerate(colors):d.polygon(shape(i),'#'+c0)
    inset=len(colors)
    x=np.arange(w*S)[None,:]/S;y=np.arange(h*S)[:,None]/S
    start=np.array(ImageColor.getrgb('#'+top));end=np.array(ImageColor.getrgb('#'+bot))
    grain=np.sin(y*1.5+np.sin(x*.046+y*.05)*2+np.sin(x*.012)*3)
    amt=y/h+.08*np.sin(3*x/w)+.05*grain+rng.normal(0,.029,(h*S,w*S))
    rgb=start+(end-start)*amt[:,:,None]
    rgb+=np.exp(-((y-inset-1)**2)/4)[:,:,None]*21
    mask=Image.new('L',im.size);ImageDraw.Draw(mask).polygon(shape(inset),fill=255)
    im.paste(Image.fromarray(rgb.clip(0,255).astype('uint8')),(0,0),mask)
    if kind=='big':
        for s in [1,-1]:
            sx=3 if s==1 else w-3
            for yy in (6,h-8):
                circle(sx+5*s,yy,3.1,'422620');circle(sx+5*s,yy,2.25,'dea153')
                circle(sx+4.5*s,yy-.5,.94,'fff4bd')
            if name not in ['Map','Summary']:bough(sx,h-2,s,.76)
        if name=='Summary':
            for x0 in [17,w-40]:leaf(x0,20,x0+22,16,4,'477250')
    if kind=='key':
        line([(12,5),(w*.55,4),(w-12,5)],'a2bf71' if name=='Bud' else '806749',.7)
    save(name)
for name,w,h in [('Dock',369,97),('Summary',328,97),('Map',116,116),('Journal',988,592),('Inset',319,490)]:
    carve(name,w,h,'355847' if name!='Map' else '61845c','102b2d','big')
for name,w,h in [('Strip',250,44),('Toast',314,34)]:carve(name,w,h,'344d39','17292b','bar')
for name,hi,lo in [('Bud','6ca746','2d612c'),('Honey','d98329','994629'),('Pine','46615a','1e3837'),('Entry','37594d','132b2c'),('Pick','8a9e52','365439')]:
    carve(name,114 if name not in ('Pick','Entry') else 126,35 if name not in ('Pick','Entry') else 118,hi,lo,'key')
init(108,108,3)
for radius,col in [(53,'201921'),(51,'885435'),(49,'de9d50'),(48,'734226'),(44,'f9dc91'),(42,'2b3b2c'),(40,'507047')]:
    circle(54,54,radius,col)
for s in [1,-1]:
    for j in range(7):
        a=.3+j*.37
        x=54+s*47*sin(a);y=54+47*cos(a)
        leaf(x,y,x+s*13*cos(a),y-13*sin(a),4,'97ba52' if j%2 else '518149')
    flower(54+s*37,84,7)
    circle(54+s*24,94,3,'ffbd43')
save('Medal')
init(85,44,4)
bough(4,41,1,1.28)
bough(81,41,-1,.9)
save('Bough')
init(50,50,4)
for s in [1,-1]:
    leaf(24,34,24+s*22,21,6,'91be54')
for x,y,r in [(16,28,13),(32,33,11)]:
    circle(x,y+4,r*.5,'fff1b4')
    circle(x,y-3,r,'8e3231')
    circle(x,y-5,r-1,'f5623d')
    for delta in [-5,3]:circle(x+delta,y-9,2.4,'ffebb2')
save('Spore')

