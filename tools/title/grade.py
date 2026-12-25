import sys,numpy as np,cv2
W,H,src,out=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],sys.argv[4]
a=np.fromfile(src,np.float32).reshape(H,W,3); a=np.nan_to_num(a)
k=W/1920
b=np.maximum(a-1.1,0); g=sum(cv2.GaussianBlur(b,(0,0),s*k)*w for s,w in((6,.35),(24,.25),(80,.18))); a=a+g
a=a*0.72; a=np.clip((a*(2.51*a+.03))/(a*(2.43*a+.59)+.14),0,1)**(1/2.2)
l=a.mean(2,keepdims=True); a=np.clip(a,0,1); a=a*a*(3-2*a)*.62+a*.38; l=a.mean(2,keepdims=True); a=l+(a-l)*1.20; a+= (1-l)*np.array([-.012,.002,.018])*.8+l*np.array([.014,.004,-.014])
y,x=np.mgrid[0:H,0:W]; v=1-.30*(((x/W-.5)*1.25)**2+((y/H-.5)*1.15)**2)*2; a*=v[...,None]
s=cv2.GaussianBlur(a.astype(np.float32),(0,0),1.1*max(k,.6)); a=a+(a-s)*.45
cv2.imwrite(out,(np.clip(a[...,::-1],0,1)*255+.5).astype(np.uint8))
