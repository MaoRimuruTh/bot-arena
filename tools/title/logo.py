import numpy as np,cv2,math
from PIL import Image,ImageDraw,ImageFont
W,H=2400,1000; rng=np.random.default_rng(4)
def font(sz,w=900):
  f=ImageFont.truetype('Cinzel[wght].ttf',sz)
  try:f.set_variation_by_axes([w])
  except Exception:pass
  return f
def textmask(t,sz,cx,y,track,w=900):
  f=font(sz,w); im=Image.new('L',(W,H)); d=ImageDraw.Draw(im); ws=[f.getlength(c) for c in t]; tot=sum(ws)+track*(len(t)-1); x=cx-tot/2
  for c,a in zip(t,ws): d.text((x,y),c,fill=255,font=f,anchor='ls'); x+=a+track
  return np.asarray(im).astype(np.float32)/255,tot
def fbm(sc,o=5):
  a=np.zeros((H,W),np.float32);amp=.5
  for i in range(o): n=rng.random((max(2,int(H/sc*2**i)),max(2,int(W/sc*2**i)))).astype(np.float32); a+=amp*cv2.resize(n,(W,H),interpolation=cv2.INTER_CUBIC); amp*=.55
  return a/a.max()
def metal(m,bev,top,bot,grit,spec):
  b=(m>.5).astype(np.uint8); D=cv2.distanceTransform(b,cv2.DIST_L2,5); h=np.minimum(D,bev); h=bev*np.sin(h/bev*math.pi/2)**.9 
  n1=fbm(60); n2=fbm(9,3); h=h+grit*(n1*5+n2*2.2); h=cv2.GaussianBlur(h,(0,0),1.1)
  gx=cv2.Sobel(h,cv2.CV_32F,1,0,ksize=3)/8; gy=cv2.Sobel(h,cv2.CV_32F,0,1,ksize=3)/8; nz=1/np.sqrt(gx*gx+gy*gy+1); nx,ny=-gx*nz,-gy*nz
  L=np.array([-.52,-.66,.54]); L/=np.linalg.norm(L); dif=np.clip(nx*L[0]+ny*L[1]+nz*L[2],0,1)
  hx,hy,hz=L[0],L[1],L[2]+1; k=math.sqrt(hx*hx+hy*hy+hz*hz); sp=np.clip((nx*hx+ny*hy+nz*hz)/k,0,1)**28
  ys=np.where(b.any(1))[0]; t=np.clip((np.arange(H)-ys[0])/(ys[-1]-ys[0]),0,1)[:,None,None]; base=np.array(top)*(1-t)+np.array(bot)*t
  # a horizon reflected in the metal
  ref=np.clip(.5-ny*1.3,0,1)[...,None]; env=np.array([1.15,1.08,.98])*ref+np.array([.16,.13,.12])*(1-ref)
  c=base*(.20+.95*dif[...,None])*(.55+.75*env)+sp[...,None]*np.array([1,.93,.80])*spec; c*= (.72+.5*n1)[...,None]
  edge=np.clip(1-D/2.2,0,1)[...,None]*b[...,None]; c=c*(1-.35*edge); return np.clip(c,0,1)
out=np.zeros((H,W,4),np.float32)
def over(rgb,a):
  global out
  A=a[...,None]; oa=out[...,3:4]; na=A+oa*(1-A); out[...,:3]=np.where(na>1e-5,(rgb*A+out[...,:3]*oa*(1-A))/np.maximum(na,1e-5),0); out[...,3:4]=na
def shadow(m,s,dy,k): over(np.zeros((H,W,3),np.float32)+np.array([.01,.015,.03]),np.clip(np.roll(cv2.GaussianBlur(m,(0,0),s),dy,0)*k,0,1))
# ---- ornament: coiled serpent ring and lotus dial, drawn from scratch
S=2; im=Image.new('L',(W*S,H*S)); d=ImageDraw.Draw(im); cx,cy=1200*S,500*S
def ring(r,w,a0=0,a1=360): d.arc([cx-r*S,cy-r*S,cx+r*S,cy+r*S],a0,a1,fill=255,width=int(w*S))
ring(410,5,-205,95); ring(396,2,-190,80); ring(330,3); ring(318,9,20,320); ring(250,2); ring(150,4); ring(138,2)
for i in range(72):
  a=i*math.pi/36; r0,r1=(334,352) if i%6 else (334,376)
  d.line([cx+r0*S*math.cos(a),cy+r0*S*math.sin(a),cx+r1*S*math.cos(a),cy+r1*S*math.sin(a)],fill=255,width=int((2 if i%6 else 5)*S))
def petal(a,r0,r1,wd,w):
  P=[]
  for k in range(41):
    t=k/40; rr=r0+(r1-r0)*t; o=wd*math.sin(math.pi*t**.8)*(1-.15*t); P.append((rr,o))
  for s in(1,-1): d.line([(cx+S*(r*math.cos(a)-s*o*math.sin(a)),cy+S*(r*math.sin(a)+s*o*math.cos(a))) for r,o in P],fill=255,width=int(w*S),joint='curve')
for i in range(12): petal(i*math.pi/6,154,246,20,4); petal(i*math.pi/6+math.pi/12,154,232,9,2)
for i in range(8): petal(i*math.pi/4,30,132,24,4)
ring(28,5); ring(12,6)
# the serpent: a tapering body winding out of the dial, with back fins
pts=[]
for k in range(261):
  t=k/260; a=math.radians(95+t*520); r=285+t*205+22*math.sin(t*15); pts.append((cx+S*r*math.cos(a),cy+S*r*math.sin(a)*(1),(1-t)*15+3))
for k in range(0,260,1):
  x,y,w=pts[k]; x2,y2,_=pts[k+1]; d.line([x,y,x2,y2],fill=255,width=int(w*S*.9))
for k in range(8,250,7):
  x,y,w=pts[k]; x2,y2,_=pts[k+1]; dx,dy=x2-x,y2-y; q=math.hypot(dx,dy)+1e-6; nx,ny=dy/q,-dx/q; h=(w*1.5+7)*S; d.polygon([(x-dx/q*9*S,y-dy/q*9*S),(x+dx/q*4*S,y+dy/q*4*S),(x+nx*h-dx/q*12*S,y+ny*h-dy/q*12*S)],fill=255)
orn=np.asarray(im.resize((W,H),Image.LANCZOS)).astype(np.float32)/255
fade=np.clip((985-np.arange(H))/150,0,1)[:,None]*np.clip((np.arange(H)-5)/60,0,1)[:,None]; oa=orn*fade
shadow(oa,7,4,.7); om=metal(orn,5,(1.0,.80,.42),(.92,.48,.12),.25,.8); over(om,oa*.80)
# ---- title
m1,w1=textmask('BoT ARENA',330,1200,590,18); shadow(m1,34,10,.85); shadow(m1,8,6,.95); over(metal(m1,17,(.98,.97,.95),(.60,.62,.68),.55,.75),m1)
m2,_=textmask('BATTLE OF TALINGCHAN',98,1200,765,26,800); shadow(m2,20,5,.9); shadow(m2,5,3,.9); over(metal(m2,6,(1.0,.86,.50),(.98,.50,.10),.22,.7),m2)
# hairlines either side
ln=np.zeros((H,W),np.float32); cv2.line(ln,(330,646),(2070,646),1,3); g=np.exp(-((np.arange(W)-1200)/620.)**4)[None,:]; ln*=g; cv2.fillPoly(ln,[np.array([[1200,630],[1228,646],[1200,662],[1172,646]])],1); shadow(ln,5,3,.8); over(metal(np.maximum(ln,0),3,(1,.80,.42),(1,.6,.2),.1,.5),ln)
a=(np.clip(out,0,1)*255).astype(np.uint8); I=Image.fromarray(a,'RGBA'); I=I.crop(I.getbbox()); print(I.size); I.save('logo.png')
