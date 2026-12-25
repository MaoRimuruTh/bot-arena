// offline ray marcher: flooded ruins, a colossal serpent, one small boat. usage: t W H AA out.ppm [portrait]
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
typedef struct{float x,y,z;}V;
#define I static inline
I V v(float x,float y,float z){V a={x,y,z};return a;}
I V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);} I V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);} I V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);} I V mulv(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
I float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} I float len(V a){return sqrtf(dot(a,a));} I V nrm(V a){return mul(a,1/(len(a)+1e-9f));} I V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
I V mix3(V a,V b,float t){return add(mul(a,1-t),mul(b,t));} I float cl(float x,float a,float b){return x<a?a:x>b?b:x;} I float mixf(float a,float b,float t){return a+(b-a)*t;} I float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
I float mx(float a,float b){return a>b?a:b;} I float mn(float a,float b){return a<b?a:b;} I float fr(float x){return x-floorf(x);}
I float smin(float a,float b,float k){float h=mx(k-fabsf(a-b),0)/k;return mn(a,b)-h*h*k*.25f;}
I float hs(int x,int y,int z){unsigned h=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*2147483647u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777215.f;}
static float ns(V p){int x=(int)floorf(p.x),y=(int)floorf(p.y),z=(int)floorf(p.z);float a=p.x-x,b=p.y-y,c=p.z-z;a=a*a*a*(a*(a*6-15)+10);b=b*b*b*(b*(b*6-15)+10);c=c*c*c*(c*(c*6-15)+10);
 return mixf(mixf(mixf(hs(x,y,z),hs(x+1,y,z),a),mixf(hs(x,y+1,z),hs(x+1,y+1,z),a),b),mixf(mixf(hs(x,y,z+1),hs(x+1,y,z+1),a),mixf(hs(x,y+1,z+1),hs(x+1,y+1,z+1),a),b),c);}
static float fbm(V p,int o){float s=0,a=.5f;for(int i=0;i<o;i++){s+=a*ns(p);p=v(p.y*1.6f+p.z*1.2f+3.1f,p.z*1.6f-p.x*1.2f+7.7f,p.x*1.6f-p.y*1.2f+1.3f);a*=.5f;}return s;}
static V SUN; static int PORT=0,MODE=1;static V AX;static int CYL=0;
// ---------------- serpent spine
#define NS 2
#define NP 96
typedef struct{V p[NP+1],t[NP+1],up[NP+1];float r[NP+1],l[NP+1];V c[6];float cr[6];}Sp; static Sp S[NS];
static V cr3(V a,V b,V c,V d,float t){float t2=t*t,t3=t2*t;return mul(add(add(mul(b,2),mul(sub(c,a),t)),add(mul(add(sub(mul(a,2),mul(b,5)),sub(mul(c,4),d)),t2),mul(add(sub(mul(b,3),a),sub(d,mul(c,3))),t3))),.5f);}
static void spline(Sp*s,V*k,float*r,int n,V ref){for(int i=0;i<=NP;i++){float u=(float)i/NP*(n-3);int j=(int)u;if(j>n-4)j=n-4;float t=u-j;s->p[i]=cr3(k[j],k[j+1],k[j+2],k[j+3],t);float tt=t*t*(3-2*t);s->r[i]=mixf(r[j+1],r[j+2],tt);}
 s->l[0]=0;for(int i=0;i<=NP;i++){V a=s->p[i?i-1:0],b=s->p[i<NP?i+1:NP];s->t[i]=nrm(sub(b,a));if(i)s->l[i]=s->l[i-1]+len(sub(s->p[i],s->p[i-1]));}
 for(int i=0;i<=NP;i++){if(CYL){V o=v(s->p[i].x-AX.x,0,s->p[i].z-AX.z);ref=add(mul(nrm(o),.62f),v(0,.78f,0));}s->up[i]=nrm(sub(ref,mul(s->t[i],dot(ref,s->t[i]))));}
 for(int g=0;g<6;g++){int a=g*16,b=a+16;V m=mul(add(s->p[a],s->p[b]),.5f);float q=0;for(int i=a;i<=b;i++)q=mx(q,len(sub(s->p[i],m))+s->r[i]);s->c[g]=m;s->cr[g]=q;}}
typedef struct{float d;int m;float a,b;}H; // material: 1 scale 2 gold 3 belly 4 stone 5 wood 6 cloth 7 lamp 8 eye 9 tooth 10 mouth
static H body(Sp*s,V p,int det){H h={1e9f,1,0,0};float best=1e9f;int bi=-1;float bt=0;
 for(int g=0;g<6;g++){float q=len(sub(p,s->c[g]))-s->cr[g]*1.25f;if(q>best)continue;if(q>14){if(q<best){best=q;bi=-1;}continue;}
  for(int i=g*16;i<g*16+16;i++){V a=s->p[i],ab=sub(s->p[i+1],a),ap=sub(p,a);float t=cl(dot(ap,ab)/dot(ab,ab),0,1);float d=len(sub(ap,mul(ab,t)))-mixf(s->r[i],s->r[i+1],t);if(d<best){best=d;bi=i;bt=t;}}}
 h.d=best;if(bi<0||best>9)return h;
 V c=mix3(s->p[bi],s->p[bi+1],bt),T=nrm(mix3(s->t[bi],s->t[bi+1],bt)),U=nrm(mix3(s->up[bi],s->up[bi+1],bt)),B=cross(T,U);float r=mixf(s->r[bi],s->r[bi+1],bt),L=mixf(s->l[bi],s->l[bi+1],bt);
 V o=sub(p,c);float pu=dot(o,U),pb=dot(o,B),rr=len(o),ph=atan2f(pb,pu);h.a=L;h.b=ph;
 float d=best;int belly=fabsf(ph)>2.72f;
 if(d<1.6f&&det){ if(belly){float w=fr(L/1.7f);d-=.32f*powf(w,.6f)*ss(1.02f,.9f,w);h.m=3;}
  else{float zz=MODE==2?1.75f:1.f;float n=floorf(6.2831f*r/(1.35f*zz)+.5f);float A=ph/6.2831f*n,Q=L/(1.05f*zz*.92f);float dm=0;for(int k=0;k<2;k++){float qq=Q+k*.5f*2;float row=floorf(qq);float ax=fr(A+.5f*fmodf(fabsf(row),2))-.5f;float ay=fr(qq);/* overlapping rounded scale */float e=1-sqrtf(ax*ax*3.4f+(ay-.05f)*(ay-.05f)*.95f);if(e>dm)dm=e;}d-=.36f*(MODE==2?1.5f:1.f)*cl(dm,0,1)+.05f*fbm(mul(p,2.3f),2);h.a=dm;h.m=1;}}
 // fins along the back
 float per=r*.80f,k=floorf(L/per+.5f);for(int e=-1;e<=1;e++){float kk=k+e,x=L-kk*per,hh=r*(.95f+.45f*hs((int)kk,3,1)),y=pu-r*.80f,tt=cl(y/hh,0,1);float wd=per*(MODE==2?.62f:.36f)*powf(1-tt,.8f)+.02f,dx=x-(-.95f*r*tt*tt)-0.f;float dz=pb*2.1f;float f=(sqrtf(dx*dx+dz*dz)-wd);f=mx(f,mx(-y,y-hh))*.55f;if(f<d){d=f;h.m=MODE==2?14:11;h.a=tt;}}
 h.d=d*.72f;return h;}
// ---------------- head
static V HP,HF,HU,HS;static float HZ;
I float ell(V p,V c,V r){V q=sub(p,c);V a=v(q.x/r.x,q.y/r.y,q.z/r.z);float k=len(a);V b=v(a.x/r.x,a.y/r.y,a.z/r.z);return k*(k-1)/(len(b)+1e-6f);}
I float cone(V p,V a,V b,float ra,float rb){V ab=sub(b,a),ap=sub(p,a);float t=cl(dot(ap,ab)/dot(ab,ab),0,1);return len(sub(ap,mul(ab,t)))-mixf(ra,rb,t);}
I float blade(V p,V a,V b,V c,float w,float th){/* a flat, curved, tapering flame */float bd=1e9f;V pr=a;for(int i=1;i<=7;i++){float t=i/7.f;V q=add(add(mul(a,(1-t)*(1-t)),mul(b,2*t*(1-t))),mul(c,t*t));float t0=(i-1)/7.f;V ab=sub(q,pr),ap=sub(p,pr);float h=cl(dot(ap,ab)/dot(ab,ab),0,1);float T=t0+h/7;V o=sub(ap,mul(ab,h));float W=w*powf(1-T,.85f)*(.45f+2.2f*T*(1-T)*1.35f)+.0015f;o.z*=W/th;float d=(len(o)-W)*th/W*.0f+ (len(v(o.x,o.y,o.z))-W);bd=mn(bd,d);pr=q;}return bd*.45f;}

static float vor(V q){V c=v(floorf(q.x),floorf(q.y),floorf(q.z));float b=9,b2=9;for(int a=-1;a<=1;a++)for(int g=-1;g<=1;g++)for(int k=-1;k<=1;k++){V cc=v(c.x+a,c.y+g,c.z+k);V z=v(cc.x+.15f+.7f*hs(cc.x,cc.y,cc.z),cc.y+.15f+.7f*hs(cc.y+7,cc.z,cc.x),cc.z+.15f+.7f*hs(cc.z+3,cc.x,cc.y));float l=len(sub(q,z));if(l<b){b2=b;b=l;}else if(l<b2)b2=l;}return b2-b;}
static float horn(V p,V*q,int n,float r0,float*tt){float d=1e9f;for(int i=0;i<n;i++){float a=(float)i/n,b=(i+1.f)/n;float ra=r0*powf(1-a,.8f)+.0015f,rb=r0*powf(1-b,.8f)+.0015f;V ab=sub(q[i+1],q[i]),ap=sub(p,q[i]);float t=cl(dot(ap,ab)/dot(ab,ab),0,1);float e=len(sub(ap,mul(ab,t)))-mixf(ra,rb,t);if(e<d){d=e;*tt=mixf(a,b,t);}}return d;}
static float JA=.50f;
static H head(V w,int det){H h={1e9f,1,0,0};V o=sub(w,HP);float far=len(o)-HZ*(MODE==2?1.9f:1.45f);if(far>6){h.d=far;return h;}
 V p=mul(v(dot(o,HF),dot(o,HU),dot(o,HS)),1/HZ);p.z=fabsf(p.z);
 // skull: narrow brain case, heavy jaw hinge, long wedge of a muzzle
 float d=ell(p,v(-.10f,.03f,0),v(.27f,.165f,.17f));d=smin(d,ell(p,v(-.20f,-.075f,.115f),v(.20f,.155f,.095f)),.08f);
 {V q=p;float t=cl((q.x-.02f)/.74f,0,1);float hw=mixf(.150f,.070f,powf(t,.8f)),hh=mixf(.125f,.066f,t);float cy=mixf(.035f,-.012f,t)+.018f*ss(.75f,1,t);V b=v(q.x-.37f,q.y-cy,q.z);V e=v(fabsf(b.x)-.33f,fabsf(b.y)-hh+.045f,b.z-hw+.045f+mx(b.y,0)*.62f);float bx=len(v(mx(e.x,0),mx(e.y,0),mx(e.z,0)))+mn(mx(e.x,mx(e.y,e.z)),0)-.045f;d=smin(d,bx*.9f,.075f);}
 // nose, nostril rim, ridge line
 d=smin(d,ell(p,v(.665f,.040f,.048f),v(.075f,.040f,.036f)),.04f);d=smin(d,cone(p,v(.60f,.055f,0),v(-.05f,.165f,0),.020f,.040f),.05f);
 // angry brow, cheek bone
 d=smin(d,cone(p,v(.335f,.080f,.080f),v(.03f,.185f,.150f),.022f,.050f),.030f);d=smin(d,cone(p,v(.03f,.185f,.150f),v(-.16f,.19f,.17f),.05f,.05f),.03f);
 d=smin(d,cone(p,v(.26f,-.005f,.128f),v(-.14f,-.015f,.195f),.020f,.036f),.035f);d=smin(d,cone(p,v(.62f,-.035f,.070f),v(.20f,-.045f,.128f),.018f,.024f),.025f);
 d=mx(d,-ell(p,v(.708f,.052f,.056f),v(.034f,.014f,.018f)));d=smin(d,1e3f,.01f);
 {float so=ell(p,v(.165f,.066f,.170f),v(.090f,.036f,.045f));d=-smin(-d,so,.025f);}
 float ca=cosf(JA),sa=sinf(JA);V j=sub(p,v(-.12f,-.10f,0));j=v(ca*j.x-sa*j.y,sa*j.x+ca*j.y,j.z);
 float jw=1e9f;{float t=cl((j.x-.02f)/.72f,0,1);float hw=mixf(.140f,.052f,powf(t,.85f));V e=v(fabsf(j.x-.36f)-.34f,fabsf(j.y+.03f)-.012f,j.z-hw+.03f);jw=len(v(mx(e.x,0),mx(e.y,0),mx(e.z,0)))+mn(mx(e.x,mx(e.y,e.z)),0)-.030f;}
 jw=smin(jw,ell(j,v(.03f,-.01f,.105f),v(.17f,.095f,.07f)),.07f);jw=smin(jw,cone(j,v(.10f,-.005f,.128f),v(.70f,.004f,.046f),.024f,.022f),.02f);jw=smin(jw,ell(j,v(.68f,-.03f,0),v(.065f,.05f,.055f)),.03f);
 float hollow=ell(j,v(.38f,.045f,0),v(.35f,.052f,.082f));jw=mx(jw,-hollow);float pal=ell(p,v(.34f,-.085f,0),v(.36f,.050f,.088f));d=mx(d,-pal);
 // skin of the cheek joining both jaws
 float ck=cone(p,v(-.02f,-.06f,.125f),v(.09f,-.155f,.118f),.055f,.030f);d=smin(d,jw,.045f);d=smin(d,ck,.05f);h.m=1;
 if(mn(fabsf(pal),fabsf(hollow))<.012f&&d<.03f){h.m=10;h.a=ss(.42f,-.02f,p.x);}
 if(det&&d<.08f&&h.m!=10){float f=mixf(15,26,ss(-.2f,.5f,p.x));float e=cl(vor(v(p.x*f*.8f,p.y*f,p.z*f))*1.6f,0,1);h.a=e;d-=.0085f*powf(e,.6f)+.004f*fbm(mul(p,60),2);{float w=fr(p.x*8.f+.3f);d-=.013f*powf(w,.8f)*ss(.075f,.01f,p.z)*ss(.03f,.07f,p.y)*ss(.05f,.15f,p.x);}}
 float tn=cone(j,v(.10f,.03f,0),v(.38f,.058f,0),.045f,.036f);tn=smin(tn,cone(j,v(.38f,.058f,0),v(.62f,.115f,0),.034f,.010f),.02f);if(tn<d){d=tn;h.m=10;h.a=.12f;}
 for(int i=0;i<10;i++){static const float big[10]={.55f,.8f,.6f,1.0f,.7f,1.25f,.8f,1.1f,2.15f,1.5f};float B=big[i],x=.13f+i*.060f,t0=(x-.02f)/.74f,zz=mixf(.150f,.070f,powf(t0,.8f))-.022f;float t=cone(p,v(x,-.060f,zz),v(x-.016f*B,-.066f-.058f*B,zz*.96f),.0125f*sqrtf(B),.0008f);if(t<d){d=t;h.m=9;}zz=mixf(.140f,.052f,powf(cl((x-.02f)/.72f,0,1),.85f))-.012f;t=cone(j,v(x+.02f,.004f,zz),v(x+.008f,.012f+.055f*big[(i+1)%10],zz*.97f),.0115f*sqrtf(big[(i+1)%10]),.0008f);if(t<d){d=t;h.m=9;}}
 float ey=ell(p,v(.165f,.056f,.140f),v(.056f,.019f,.026f));if(ey<d){d=ey;h.m=8;h.a=fabsf(p.x-.172f);}
 float hn=1e9f,ht=0,t1;
 if(MODE==2){ /* antlers, flowing mane, brows, beard, whiskers */
  {V q[6]={{-.10f,.150f,.095f},{-.20f,.300f,.150f},{-.36f,.430f,.215f},{-.56f,.520f,.250f},{-.74f,.640f,.240f},{-.84f,.780f,.215f}};float e=horn(p,q,5,.052f,&t1);if(e<hn){hn=e;ht=t1;}}
  {V q[4]={{-.22f,.320f,.160f},{-.20f,.430f,.200f},{-.23f,.530f,.225f},{-.29f,.620f,.235f}};float e=horn(p,q,3,.034f,&t1);if(e<hn){hn=e;ht=.3f+.7f*t1;}}
  {V q[4]={{-.52f,.505f,.246f},{-.53f,.610f,.300f},{-.58f,.710f,.330f},{-.65f,.790f,.335f}};float e=horn(p,q,3,.029f,&t1);if(e<hn){hn=e;ht=.3f+.7f*t1;}}
  {V q[4]={{-.40f,.450f,.225f},{-.52f,.440f,.310f},{-.64f,.455f,.370f},{-.76f,.500f,.395f}};float e=horn(p,q,3,.026f,&t1);if(e<hn){hn=e;ht=.3f+.7f*t1;}}
  float mn_=1e9f,mt=0;if(p.x>.30f)mn_=p.x+.02f;else for(int i=0;i<15;i++){float k=i/14.f,an=mixf(1.45f,-1.75f,k),L=(1.05f-.42f*k)*(i%2?.62f:1.f)*(.72f+.55f*hs(i,2,2));float zb=.055f+.140f*sinf(3.14f*cl(k*.9f+.05f,0,1)),yb=.03f+.165f*sinf(an);V q[8];for(int j=0;j<8;j++){float u=j/7.f;q[j]=v(-.16f-.05f*cosf(an)-L*u*(.97f-.1f*u),yb+sinf(an)*.42f*L*powf(u,.8f)*(1-.45f*u)+(.10f+.05f*hs(i,4,4))*sinf(u*(5.f+3.f*hs(i,6,1))+i*1.7f)*u,zb+(.36f*cosf(an*.7f)*u*(1-.35f*u)+.09f*sinf(u*6+i*2.1f)*u)*L);}float e=horn(p,q,7,.036f+.022f*hs(i,9,9),&t1);if(e<mn_){mn_=e;mt=t1;}}
  for(int i=0;i<3;i++){V q[5];float L=.34f-.05f*i;for(int j=0;j<5;j++){float u=j/4.f;q[j]=v(.27f-.085f*i-.55f*L*u,.115f+.022f*i+L*(.95f*u-.45f*u*u),.105f+.022f*i+.30f*L*u);}float e=horn(p,q,4,.027f,&t1);if(e<mn_){mn_=e;mt=t1;}}
  for(int i=0;i<6;i++){V q[6];float L=.40f+.20f*hs(i,5,5)-.05f*i;for(int j=0;j<6;j++){float u=j/5.f;q[j]=v(.66f-.11f*i-.55f*L*u*u,-.045f-L*u*(1-.25f*u),.020f+.018f*i+.028f*sinf(u*5+i)*u);}float e=horn(j,q,5,.024f,&t1);if(e<mn_){mn_=e;mt=t1;}}
  if(det&&mn_<.05f)mn_+=.0055f*(1-ss(.25f,.75f,mt))*sinf(p.y*150+p.z*110+3*fbm(mul(p,7),2));mn_-=.0006f*ss(.6f,1.f,mt);if(mn_<d){d=mn_;h.m=14;h.a=mt;}
  {V q[21];for(int j=0;j<21;j++){float u=j/20.f;q[j]=v(.66f+.30f*sinf(u*2.2f)-.95f*u*u*1.15f,.02f-.10f*u-.62f*u*u*(1-.35f*u)+.07f*sinf(u*8.5f),.085f+.46f*u-.10f*u*u);}float e=horn(p,q,20,.0165f,&t1);if(e<d){d=e;h.m=14;h.a=.35f+.5f*t1;}}
  float nb=smin(ell(p,v(.655f,.052f,0),v(.085f,.058f,.075f)),ell(p,v(.635f,.030f,.075f),v(.055f,.040f,.034f)),.03f);nb=mx(nb,-ell(p,v(.700f,.034f,.056f),v(.030f,.016f,.018f)));if(nb<d){d=nb;h.m=1;h.a=.6f;}
 }else{
 // crown: two great swept horns, two lesser, jaw blades
 {V q[7]={{-.10f,.150f,.120f},{-.27f,.250f,.185f},{-.47f,.335f,.265f},{-.69f,.390f,.335f},{-.91f,.440f,.370f},{-1.10f,.530f,.360f},{-1.23f,.665f,.320f}};float e=horn(p,q,6,.078f,&t1);if(e<hn){hn=e;ht=t1;}}
 {V q[5]={{-.17f,.065f,.175f},{-.33f,.085f,.265f},{-.50f,.090f,.340f},{-.67f,.125f,.385f},{-.80f,.205f,.390f}};float e=horn(p,q,4,.050f,&t1);if(e<hn){hn=e;ht=t1;}}
 {V q[4]={{-.24f,-.080f,.180f},{-.36f,-.110f,.250f},{-.48f,-.125f,.300f},{-.60f,-.110f,.325f}};float e=horn(p,q,3,.040f,&t1);if(e<hn){hn=e;ht=t1;}}
 {V q[4]={{-.20f,-.180f,.140f},{-.30f,-.250f,.180f},{-.41f,-.300f,.205f},{-.53f,-.320f,.215f}};float e=horn(p,q,3,.034f,&t1);if(e<hn){hn=e;ht=t1;}}
 {V q[3]={{.00f,.205f,.125f},{-.075f,.285f,.150f},{-.170f,.345f,.165f}};float e=horn(p,q,2,.030f,&t1);if(e<hn){hn=e;ht=t1;}}
 {V q[3]={{.60f,.060f,0},{.585f,.120f,0},{.545f,.175f,0}};float e=horn(p,q,2,.026f,&t1);if(e<hn){hn=e;ht=t1;}}
 for(int i=0;i<4;i++){float x=.02f-i*.085f;V q[3]={{x,.175f-.01f*i,0},{x-.05f,.245f-.012f*i,0},{x-.13f,.300f-.02f*i,0}};float e=horn(p,q,2,.026f,&t1);if(e<hn){hn=e;ht=t1;}}
 }
 if(MODE==1)for(int i=0;i<3;i++){float x=.62f-i*.13f;V q[3]={{x,-.050f,.045f+.022f*i},{x-.03f,-.095f,.052f+.026f*i},{x-.08f,-.125f,.060f+.030f*i}};float e=horn(j,q,2,.019f,&t1);if(e<hn){hn=e;ht=t1;}}
 if(det&&hn<.05f)hn+=.0045f*sinf(ht*70+2*fbm(mul(p,9),2))*(1-ht)+.003f*fbm(mul(p,40),2);if(hn<d){d=hn;h.m=11;h.a=ht;}
 h.d=d*HZ*.60f;return h;}
// ---------------- trunk, limbs and wing arms, in the dragon's own frame (x forward, y up, z side)
static V DP,DX,DY,DS;I V LW(V l){return add(DP,add(mul(DX,l.x),add(mul(DY,l.y),mul(DS,l.z))));}
typedef struct{V sh,el,wr,tip[4],hip;}Wg;static Wg WG[2];
static float claws(V p,V a,V dir,V side,float s){/* foot with four hooked toes */float d=1e9f;for(int i=0;i<4;i++){float k=(i-1.5f)*.42f;V f=nrm(add(mul(dir,cosf(k)),mul(side,sinf(k))));V m=add(a,add(mul(f,2.5f*s),v(0,.55f*s,0))),e=add(a,add(mul(f,4.3f*s),v(0,-.55f*s,0)));d=smin(d,cone(p,a,m,1.05f*s,.92f*s),.5f*s);d=smin(d,cone(p,m,e,.92f*s,.72f*s),.35f*s);}return d;}
static float nails(V p,V a,V dir,V side,float s){float d=1e9f;for(int i=0;i<4;i++){float k=(i-1.5f)*.42f;V f=nrm(add(mul(dir,cosf(k)),mul(side,sinf(k))));V e=add(a,add(mul(f,4.3f*s),v(0,-.35f*s,0))),g=add(e,add(mul(f,1.5f*s),v(0,.05f*s,0))),t=add(e,add(mul(f,2.6f*s),v(0,-1.7f*s,0)));d=mn(d,cone(p,e,g,.62f*s,.42f*s));d=mn(d,cone(p,g,t,.42f*s,.03f));}return d;}
static H torso(V w,int det){H h={1e9f,1,0,0};V o=sub(w,DP);float far=len(sub(o,mul(DY,6)))-46;if(far>8){h.d=far;return h;}
 V p=v(dot(o,DX),dot(o,DY),dot(o,DS));float zs=p.z;p.z=fabsf(p.z);
 float d=ell(p,v(0,0,0),v(9.2f,10.2f,7.6f));d=smin(d,ell(p,v(3.6f,-2.4f,3.0f),v(5.6f,7.4f,4.4f)),2.0f);d=smin(d,cone(p,v(-3,-1.5f,0),v(-17,-9,0),7.0f,5.6f),5);d=smin(d,ell(p,v(-16.5f,-9,3.8f),v(7.5f,6.6f,4.8f)),3);
 d=smin(d,ell(p,v(.5f,1.5f,6.6f),v(5.0f,6.4f,3.6f)),1.6f);
 d=smin(d,ell(p,v(4.f,7.f,0),v(6.5f,6.5f,5.f)),3);
 // fore limb
 float l=cone(p,v(1.5f,-1,8.4f),v(-3.4f,-11.5f,12.6f),4.1f,2.5f);l=smin(l,ell(p,v(-2.6f,-5.5f,11.2f),v(2.6f,4.6f,2.6f)),1.4f);l=smin(l,cone(p,v(-3.4f,-11.5f,12.6f),v(5.0f,-18.6f,12.4f),2.7f,1.6f),1.2f);l=smin(l,ell(p,v(-.6f,-13.4f,13.0f),v(3.6f,2.5f,2.4f)),1.f);d=smin(d,l,1.8f);
 // hind limb
 l=cone(p,v(-15,-7,6.5f),v(-5.0f,-11.5f,13.5f),6.0f,3.4f);l=smin(l,cone(p,v(-5.0f,-11.5f,13.5f),v(-14.5f,-17.5f,14),3.2f,1.8f),1.5f);l=smin(l,cone(p,v(-14.5f,-17.5f,14),v(-10,-21,14),1.9f,1.7f),1);d=smin(d,l,2.2f);
 V fa=v(5.0f,-18.8f,12.4f),fb=v(-9.5f,-21,14);if(p.y<-12){d=smin(d,claws(p,fa,nrm(v(1,-.18f,.12f)),v(0,0,1),1.15f),.7f);d=smin(d,claws(p,fb,nrm(v(1,-.05f,.25f)),v(0,0,1),1.1f),.7f);}
 // wing arms are posed one by one
 {Wg*g=&WG[zs<0];V q=p;float a=ell(q,v(-3.2f,6.4f,6.0f),v(5.4f,4.6f,4.2f));a=smin(a,cone(q,g->sh,g->el,3.7f,2.1f),2);V mb=add(mix3(g->sh,g->el,.42f),v(1.2f,.3f,0));a=smin(a,cone(q,mix3(g->sh,mb,.6f),mix3(mb,g->el,.35f),2.9f,2.2f),1.6f);a=smin(a,cone(q,g->el,g->wr,2.3f,1.35f),1.1f);V fm=mix3(g->el,g->wr,.28f);a=smin(a,cone(q,g->el,add(fm,v(.7f,0,.2f)),2.2f,1.9f),1.2f);a=smin(a,len(sub(q,g->wr))-1.9f,.9f);d=smin(d,a,2.2f);}
 float raw=d;
 if(det&&d<1.4f){ // plates down the chest, scales everywhere else
  float vx=p.x*.80f-p.y*.45f;int belly=p.z<4.1f-.10f*mx(-p.x,0)&&vx>3.2f&&p.y>-16;
  if(belly){float c=(p.y*.86f+p.x*.35f)+.05f*p.z*p.z;float q=fr(-c/2.15f);d-=.55f*powf(q,.7f)*ss(1.0f,.88f,q)*ss(4.1f,3.2f,p.z);d-=.06f*fbm(mul(p,1.5f),3);h.m=3;h.a=q;}
  else{float f=.62f;float e=cl(vor(v(p.x*f,p.y*f*.85f,zs*f))*1.7f,0,1);float f2=1.5f;float e2=cl(vor(v(p.x*f2,p.y*f2,zs*f2))*1.7f,0,1);float big=ss(-2,5,p.y+.3f*p.x);d-=mixf(.17f*powf(e2,.6f),.42f*powf(e,.55f)+.07f*e2,big);h.a=mixf(e2,e*.8f+.2f*e2,big);d-=.10f*fbm(mul(p,2.2f),3);}}
 if(p.y<-12){float n=mn(nails(p,fa,nrm(v(1,-.18f,.12f)),v(0,0,1),1.15f),nails(p,fb,nrm(v(1,-.05f,.25f)),v(0,0,1),1.1f));if(n<d){d=n;h.m=11;h.a=.25f;}}
 // back spines, elbow and shoulder spikes
 if(raw<9){float s=1e9f,st=0,t1;for(int i=0;i<7;i++){float x=-1.5f-i*3.1f,y=mixf(8.6f,-3.2f,i/6.f)+(i<2?-.4f:1.0f);V q[3]={{x,y-2.2f,0},{x-1.7f,y+1.6f,0},{x-4.6f,y+4.4f-.25f*i,0}};float e=horn(p,q,2,1.25f,&t1);if(e<s){s=e;st=t1;}}
  {V q[3]={{-4.5f,-11.0f,13.2f},{-7.6f,-10.6f,14.4f},{-10.2f,-9.2f,15.2f}};float e=horn(p,q,2,1.05f,&t1);if(e<s){s=e;st=t1;}}
  {V q[3]={{-3.2f,-11.0f,14.6f},{-1.0f,-9.4f,16.4f},{.4f,-7.0f,17.4f}};float e=horn(p,q,2,1.1f,&t1);if(e<s){s=e;st=t1;}}
  for(int i=0;i<3;i++){V a=v(2.6f-2.2f*i,4.4f+.9f*i,8.6f);V q[3]={a,add(a,v(-.8f,1.9f,1.9f)),add(a,v(-2.6f,3.9f,2.7f))};float e=horn(p,q,2,.95f,&t1);if(e<s){s=e;st=t1;}}
  Wg*g=&WG[zs<0];{V k=nrm(sub(g->wr,g->el));V a=g->wr;V q[3]={a,add(a,add(mul(k,2.2f),v(2.6f,1.2f,0))),add(a,add(mul(k,2.6f),v(5.6f,-.6f,0)))};float e=horn(p,q,2,1.0f,&t1);if(e<s){s=e;st=t1;}V b=g->el;V q2[3]={b,add(b,v(-2.4f,.2f,.6f)),add(b,v(-5.0f,1.4f,1.0f))};e=horn(p,q2,2,1.15f,&t1);if(e<s){s=e;st=t1;}}
  if(det)s+=.07f*sinf(st*40);if(s<d){d=s;h.m=11;h.a=st;}}
 h.d=d*.66f;return h;}
typedef struct{V a,b,c,dir,side;float s;}Lg;static Lg LG[4];static V PRL;static int NL=0;
static H limbs(V p,int det){H h={1e9f,1,0,0};for(int i=0;i<NL;i++){Lg*g=&LG[i];V m=g->b;float far=len(sub(p,m))-19;if(far>4){if(far<h.d)h.d=far;continue;}float s=g->s;
  float d=cone(p,g->a,g->b,4.0f*s,2.3f*s);d=smin(d,cone(p,g->b,g->c,2.5f*s,1.45f*s),1.2f);V up=cross(g->side,g->dir);float cl_=1e9f,na=1e9f;
  for(int k=0;k<5;k++){V f;if(k==4)f=nrm(add(mul(g->dir,-.75f),mul(g->side,.35f)));else{float an=(k-1.5f)*.50f;f=nrm(add(mul(g->dir,cosf(an)),mul(g->side,sinf(an))));}
   V m1=add(g->c,add(mul(f,2.5f*s),mul(up,.9f*s))),e=add(g->c,add(mul(f,4.5f*s),mul(up,-.7f*s)));cl_=smin(cl_,cone(p,g->c,m1,1.15f*s,.95f*s),.5f*s);cl_=smin(cl_,cone(p,m1,e,.95f*s,.7f*s),.3f*s);V n1=add(e,add(mul(f,1.3f*s),mul(up,-.5f*s))),n2=add(e,add(mul(f,1.5f*s),mul(up,-2.9f*s)));na=mn(na,cone(p,e,n1,.62f*s,.45f*s));na=mn(na,cone(p,n1,n2,.45f*s,.03f));}
  d=smin(d,cl_,.7f);int m_=1;float a_=0;if(det&&d<1){float e=cl(vor(mul(p,1.05f))*1.7f,0,1);d-=.22f*powf(e,.6f);a_=e;}if(na<d){d=na;m_=11;a_=.4f;}
  {/* tuft at the elbow */V bk=nrm(sub(g->b,mix3(g->a,g->c,.5f)));float t1,b2=1e9f,bt=0;for(int k=0;k<3;k++){V sd=mul(g->side,(k-1.f)*1.0f);V q[4]={add(g->b,mul(sd,.5f)),add(g->b,add(mul(bk,2.0f),sd)),add(g->b,add(mul(bk,3.4f),add(mul(sd,1.4f),v(0,.3f,0)))),add(g->b,add(mul(bk,4.6f-k*.5f),add(mul(sd,1.7f),v(0,1.1f,0))))};float e=horn(p,q,3,.95f*s,&t1);if(e<b2){b2=e;bt=t1;}}if(b2<d){d=b2;m_=14;a_=bt;}}
  d*=.68f;if(d<h.d){h.d=d;h.m=m_;h.a=a_;}}
 float pr=len(sub(p,PRL))-2.9f;if(pr<h.d){h.d=pr;h.m=15;}return h;}
// ---------------- wings: triangle mesh with its own tree
typedef struct{V a,e1,e2,n[3];float u[3],w[3];int m;}Tr;static Tr*TR;static int NT=0;typedef struct{V lo,hi;int l,r,s,n;}Nd;static Nd*ND;static int NN=0;
static void quadgrid(V*g,int nu,int nw,int m,float pid){V*nn=calloc(nu*nw,sizeof(V));for(int i=0;i<nu-1;i++)for(int j=0;j<nw-1;j++){V a=g[i*nw+j],b=g[(i+1)*nw+j],c=g[(i+1)*nw+j+1],e=g[i*nw+j+1];V n=cross(sub(c,a),sub(e,b));nn[i*nw+j]=add(nn[i*nw+j],n);nn[(i+1)*nw+j]=add(nn[(i+1)*nw+j],n);nn[(i+1)*nw+j+1]=add(nn[(i+1)*nw+j+1],n);nn[i*nw+j+1]=add(nn[i*nw+j+1],n);}
 for(int i=0;i<nu-1;i++)for(int j=0;j<nw-1;j++)for(int k=0;k<2;k++){int id[2][3][2]={{{0,0},{1,0},{1,1}},{{0,0},{1,1},{0,1}}};Tr*t=&TR[NT++];V q[3];for(int c=0;c<3;c++){int I_=i+id[k][c][0],J=j+id[k][c][1];q[c]=g[I_*nw+J];t->n[c]=nrm(nn[I_*nw+J]);t->u[c]=I_/(float)(nu-1);t->w[c]=pid+J/(float)(nw-1)*.98f+.01f;}t->a=q[0];t->e1=sub(q[1],q[0]);t->e2=sub(q[2],q[0]);t->m=m;}free(nn);}
static V fing(Wg*g,int i,float u){/* finger i, bowed */V a=g->wr,c=g->tip[i];V m=mix3(a,c,.45f);float L=len(sub(c,a));V up=i==0?v(.05f,.13f,.10f):i==1?v(.02f,.13f,.06f):i==2?v(-.02f,.11f,.10f):v(-.03f,.05f,.13f);m=add(m,mul(up,L));return add(add(mul(a,(1-u)*(1-u)),mul(m,2*u*(1-u))),mul(c,u*u));}
static void wing(int side,float pid){Wg*g=&WG[side];float sg=side?-1:1;
 #define WP(q) LW(v((q).x,(q).y,(q).z*sg))
 enum{NU=30,NW=16};static V G[NU*NW];
 for(int i=0;i<3;i++){for(int a=0;a<NU;a++)for(int b=0;b<NW;b++){float w=b/(NW-1.f),u=a/(NU-1.f)*(1-.20f*sinf(3.1416f*w)*(1.f+.15f*sinf(w*9+i)));V q=mix3(fing(g,i,u),fing(g,i+1,u),w);float sp=len(sub(fing(g,i,u),fing(g,i+1,u)));q=add(q,mul(v(-.75f,.12f,-.25f),sp*.13f*sinf(3.1416f*w)*(.5f+.5f*u)));G[a*NW+b]=WP(q);}quadgrid(G,NU,NW,12,pid+i);}
 // the great sheet from the last finger down to the flank
 enum{MU=30,MW=30};static V K[MU*MW];for(int a=0;a<MU;a++)for(int b=0;b<MW;b++){float w=b/(MW-1.f),u=a/(MU-1.f);V top;float lw=len(sub(g->wr,g->el)),ls=len(sub(g->el,g->sh)),x=w*(lw+ls);top=x<lw?mix3(g->wr,g->el,x/lw):mix3(g->el,g->sh,(x-lw)/ls);V bot=mix3(g->tip[3],g->hip,w);bot=add(bot,mul(sub(mix3(g->wr,g->sh,w),bot),.20f*sinf(3.1416f*w)));V q;if(w<.5f){V f=fing(g,3,u);V st=mix3(top,bot,u);q=mix3(f,st,ss(0,.35f,w));}else q=mix3(top,bot,u);q=add(q,mul(v(-1,.05f,-.15f),4.6f*sinf(3.1416f*w)*sinf(3.1416f*cl(u*.62f,0,1))));K[a*MW+b]=WP(q);}quadgrid(K,MU,MW,12,pid+3);
 // skin in front of the elbow
 {enum{A=14,B=8};static V P[A*B];for(int a=0;a<A;a++)for(int b=0;b<B;b++){float u=a/(A-1.f),w=b/(B-1.f);V arm=u<.5f?mix3(g->sh,g->el,u*2):mix3(g->el,g->wr,u*2-1);V fr_=mix3(add(g->sh,v(3,1,0)),g->wr,u);fr_=add(fr_,mul(sub(arm,fr_),.38f*sinf(3.1416f*u)));P[a*B+b]=WP(mix3(arm,fr_,w));}quadgrid(P,A,B,12,pid+4);}
 // finger bones
 for(int i=0;i<4;i++){enum{A=34,B=9};static V P[A*B];for(int a=0;a<A;a++){float u=a/(A-1.f);V c=fing(g,i,u),t=nrm(sub(fing(g,i,mn(u+.02f,1.02f)),fing(g,i,u-.02f)));V s1=nrm(cross(t,v(1,.1f,.2f))),s2=cross(t,s1);float r=mixf(1.10f,.10f,powf(u,.75f))*(i==0?1.12f:1);r*=1+.42f*(expf(-powf((u-.36f)/.022f,2))+expf(-powf((u-.70f)/.020f,2)));if(u<.05f)r*=1.25f;for(int b=0;b<B;b++){float an=6.28319f*b/(B-1);P[a*B+b]=WP(add(c,add(mul(s1,cosf(an)*r),mul(s2,sinf(an)*r))));}}quadgrid(P,A,B,13,20+i);}
}
static int bcmp_ax;static int bcmp_(const void*x,const void*y){const Tr*a=x,*b=y;float p=((float*)&a->a)[bcmp_ax]+(((float*)&a->e1)[bcmp_ax]+((float*)&a->e2)[bcmp_ax])/3,q=((float*)&b->a)[bcmp_ax]+(((float*)&b->e1)[bcmp_ax]+((float*)&b->e2)[bcmp_ax])/3;return p<q?-1:p>q;}
static int build(int s,int n){int id=NN++;V lo=v(1e9f,1e9f,1e9f),hi=v(-1e9f,-1e9f,-1e9f);for(int i=s;i<s+n;i++){V q[3]={TR[i].a,add(TR[i].a,TR[i].e1),add(TR[i].a,TR[i].e2)};for(int k=0;k<3;k++){lo=v(mn(lo.x,q[k].x),mn(lo.y,q[k].y),mn(lo.z,q[k].z));hi=v(mx(hi.x,q[k].x),mx(hi.y,q[k].y),mx(hi.z,q[k].z));}}
 Nd k={lo,hi,-1,-1,s,n};if(n>4){V e=sub(hi,lo);bcmp_ax=e.x>e.y&&e.x>e.z?0:e.y>e.z?1:2;qsort(TR+s,n,sizeof(Tr),bcmp_);k.n=0;k.l=build(s,n/2);k.r=build(s+n/2,n-n/2);}ND[id]=k;return id;}
static int torn(float u,float w){/* old wounds: nicks along the trailing edge, a few holes */float f=w-floorf(w);float e=fbm(v(w*7.f,3,1),3);if(u>1.03f-.16f*ss(.50f,.72f,e))return 1;float q=ns(v(w*9.f,u*7.f,5));return q>.93f&&u>.42f&&f>.1f&&f<.9f;}
static V MN;static float MU_,MW_;
#pragma omp threadprivate(MN,MU_,MW_)
static int mesh(V o,V d,float tmax,float*tt,int*mm,int any){if(!NN)return 0;V id=v(1/(fabsf(d.x)<1e-7f?1e-7f:d.x),1/(fabsf(d.y)<1e-7f?1e-7f:d.y),1/(fabsf(d.z)<1e-7f?1e-7f:d.z));int st[64],sp=0,hit=0;st[sp++]=0;while(sp){Nd*k=&ND[st[--sp]];float x0=(k->lo.x-o.x)*id.x,x1=(k->hi.x-o.x)*id.x,y0=(k->lo.y-o.y)*id.y,y1=(k->hi.y-o.y)*id.y,z0=(k->lo.z-o.z)*id.z,z1=(k->hi.z-o.z)*id.z;float a=mx(mx(mn(x0,x1),mn(y0,y1)),mx(mn(z0,z1),0)),b=mn(mn(mx(x0,x1),mx(y0,y1)),mn(mx(z0,z1),tmax));if(a>b)continue;if(!k->n){st[sp++]=k->l;st[sp++]=k->r;continue;}
  for(int i=k->s;i<k->s+k->n;i++){Tr*t=&TR[i];V P=cross(d,t->e2);float det=dot(t->e1,P);if(fabsf(det)<1e-9f)continue;float iv=1/det;V T=sub(o,t->a);float u=dot(T,P)*iv;if(u<0||u>1)continue;V Q=cross(T,t->e1);float w=dot(d,Q)*iv;if(w<0||u+w>1)continue;float z=dot(t->e2,Q)*iv;if(z<.02f||z>tmax)continue;float uu=t->u[0]*(1-u-w)+t->u[1]*u+t->u[2]*w,ww=t->w[0]*(1-u-w)+t->w[1]*u+t->w[2]*w;if(t->m==12&&torn(uu,ww))continue;tmax=z;hit=1;*mm=t->m;if(any){if(t->m==13)return 1;continue;}MU_=uu;MW_=ww;MN=nrm(add(mul(t->n[0],1-u-w),add(mul(t->n[1],u),mul(t->n[2],w))));}}
 *tt=tmax;return hit;}
// ---------------- ruins and boat
I float box(V p,V b){V q=v(fabsf(p.x)-b.x,fabsf(p.y)-b.y,fabsf(p.z)-b.z);return len(v(mx(q.x,0),mx(q.y,0),mx(q.z,0)))+mn(mx(q.x,mx(q.y,q.z)),0);}
static float tower(V p,float s,int seed,float br,int det){/* stepped, tapering old tower, broken at height br */p=mul(p,1/s);if(len(v(p.x,0,p.z))>2.2f)return (len(v(p.x,0,p.z))-1.6f)*s;float y=p.y;float lv=cl(floorf(y/.62f),0,9);float d=1e9f;for(int i=-1;i<=1;i++){float l=cl(lv+i,0,9);float w=1.05f*powf(1-l/11.5f,.8f);V q=v(p.x,y-l*.62f-.31f,p.z);float e=box(q,v(w,.27f,w*.72f));e=mn(e,box(q,v(w*.72f,.27f,w)));e=mn(e,box(sub(q,v(0,.27f,0)),v(w*1.1f,.05f,w*1.1f)));d=mn(d,e);}
 float cut=y-br-.5f*fbm(v(p.x*2+seed,p.z*2,seed),2)+.35f*p.x*(seed%2?1:-1);d=mx(d,cut);if(det&&d<.2f)d+=.10f*(fbm(add(mul(p,4.5f),v(seed,0,0)),4)-.45f);return d*s*.7f;}
typedef struct{V p;float s,br,rot;int k;}Tw;static Tw TW[]={{{-31,-3,58},4.6f,3.4f,.3f,1},{{-20,-3,118},6.4f,4.8f,.1f,2},{{-62,-4,120},9.5f,5.0f,.5f,3},{{112,-4,150},10.5f,5.4f,.2f,4},{{-12,-4,200},13,5.6f,.4f,5},{{-110,-4,210},16,5.6f,.1f,6},{{-46,-3,84},4.2f,2.2f,.6f,7},{{-84,-3,96},6.0f,3.4f,.25f,8},{{150,-4,230},17,5.2f,.7f,9}};
static V PC;static float perch(V w,int det){V p=sub(w,PC);float R=len(v(p.x,0,p.z))-34;if(R>6)return R;float c=cosf(.32f),s=sinf(.32f);p=v(c*p.x+s*p.z,p.y,-s*p.x+c*p.z);float er=det?1.6f*(fbm(mul(p,.22f),4)-.45f)+.5f*(fbm(mul(p,1.1f),4)-.45f):.4f*(ns(mul(p,.22f))-.5f);
 float d=box(sub(p,v(0,-1,0)),v(25,3.4f,21));d=mn(d,box(sub(p,v(0,3.0f,0)),v(26,.55f,22)));d=mn(d,box(sub(p,v(1,6,1)),v(21,2.7f,17.5f)));d=mn(d,box(sub(p,v(1,9.2f,1)),v(22,.55f,18.5f)));d=mn(d,box(sub(p,v(1.5f,11.8f,1)),v(17.5f,2.4f,15)));d=mn(d,box(sub(p,v(1.5f,14.2f,1)),v(18.5f,.5f,16)));
 /* niches cut in the terraces */{V q=p;q.x=(fr(q.x/5.2f)-.5f)*5.2f;V n=v(q.x,p.y-5.9f,fabsf(p.z-1)-17.5f);d=mx(d,-box(n,v(1.35f,1.9f,1.0f)));n=v(q.x,p.y-.3f,fabsf(p.z)-21);d=mx(d,-box(n,v(1.35f,1.8f,1.0f)));}
 d+=er*.75f;return d*.62f;}
static V BP;static H boat(V w,int det){H h={1e9f,5,0,0};V p=sub(w,BP);float bd=len(p)-6;if(bd>3){h.d=bd;return h;}float c=cosf(.5f),s=sinf(.5f);p=v(c*p.x+s*p.z,p.y,-s*p.x+c*p.z);
 float u=p.x/4.2f,u2=u*u;float wd=.62f*mx(1-u2*u2,.02f),ky=.05f+.95f*u2*u2+.25f*u2;V q=v(p.x,p.y-ky,p.z);float hull=mx(ell(v(0,q.y-.28f,q.z),v(0,0,0),v(1,.55f,wd+.02f)),q.y-.28f);hull=mx(hull,fabsf(p.x)-4.4f);float in=ell(v(0,q.y-.33f,q.z),v(0,0,0),v(1,.45f,mx(wd-.09f,.01f)));hull=mx(hull,-in);h.d=hull*.6f;h.a=q.y;
 V f=sub(p,v(.4f,.2f,0));float cloak=cone(f,v(0,.12f,0),v(.02f,1.28f,0),.33f,.17f);cloak+=.03f*sinf(atan2f(f.z,f.x)*9)*ss(1.2f,.2f,f.y);float hd=len(sub(f,v(.04f,1.55f,0)))-.135f;cloak=smin(cloak,hd,.09f);float hat=mx(len(v(f.x-.04f,0,f.z))-(1.92f-f.y)*1.05f,mx(1.60f-f.y,f.y-1.93f))*.65f;float arm=cone(f,v(.05f,1.2f,-.1f),v(.62f,1.42f,-.2f),.075f,.05f);cloak=mn(cloak,arm);if(cloak<h.d){h.d=cloak*.9f;h.m=6;}if(hat<h.d){h.d=hat;h.m=5;h.a=9;}
 float pole=cone(f,v(.5f,.2f,-.2f),v(.78f,2.5f,-.2f),.022f,.018f);pole=mn(pole,cone(f,v(.78f,2.5f,-.2f),v(1.25f,2.42f,-.2f),.018f,.014f));if(pole<h.d){h.d=pole;h.m=5;h.a=8;}float lp=ell(f,v(1.22f,2.12f,-.2f),v(.15f,.20f,.15f));if(lp<h.d){h.d=lp;h.m=7;}return h;}
static int NB=NS;
static H map(V p,int det){H h={1e9f,0,0,0},q;for(int i=0;i<NB;i++){q=body(&S[i],p,det);if(q.d<h.d)h=q;}q=head(p,det);if(q.d<h.d)h=q;if(MODE==1){q=torso(p,det);if(q.d<h.d)h=q;{float d=perch(p,det);if(d<h.d){h.d=d;h.m=4;h.a=20;}}}else{q=limbs(p,det);if(q.d<h.d)h=q;}
 for(unsigned i=0;i<sizeof TW/sizeof*TW;i++){Tw*t=&TW[i];V o=sub(p,t->p);float far=len(v(o.x,0,o.z))-t->s*1.7f;if(far>h.d)continue;float c=cosf(t->rot),s=sinf(t->rot);o=v(c*o.x+s*o.z,o.y,-s*o.x+c*o.z);o.x+=o.y*(i==0?.13f:i==6?-.2f:.03f);float d=tower(o,t->s,t->k,t->br,det);if(d<h.d){h.d=d;h.m=4;h.a=i;}}
 q=boat(p,det);if(q.d<h.d)h=q;return h;}
static V normal(V p,float e){V n=v(0,0,0);V k[4]={{1,-1,-1},{-1,-1,1},{-1,1,-1},{1,1,1}};for(int i=0;i<4;i++)n=add(n,mul(k[i],map(add(p,mul(k[i],e)),1).d));return nrm(n);}
static int march(V o,V d,float tmax,float*tt,H*hh,int det,int n){float t=.05f;for(int i=0;i<n&&t<tmax;i++){V p=add(o,mul(d,t));if(p.y<-1&&d.y<0)break;H h=map(p,det);if(h.d<.0006f*t+.001f){*tt=t;*hh=h;return 1;}t+=h.d;}return 0;}
static int trace(V o,V d,float tmax,float*tt,H*hh,int det,int n){int m;float t2;int a=mesh(o,d,tmax,&t2,&m,0);V mn_=MN;float mu=MU_,mw=MW_;if(march(o,d,a?t2:tmax,tt,hh,det,n))return 1;if(a){*tt=t2;hh->d=0;hh->m=m;hh->a=mu;hh->b=mw;MN=mn_;return 1;}return 0;}
static float shadow(V p,V d);static float shadowo(V p,V d,float off);static float shadow(V p,V d){return shadowo(p,d,.25f);}
static float shadowo(V p,V d,float off){int mm;float t9;float q9=1;if(mesh(add(p,mul(d,off)),d,140,&t9,&mm,1))q9=mm==13?.05f:.20f;float r=1,t=.25f;for(int i=0;i<70&&t<90;i++){float h=map(add(p,mul(d,t)),0).d;if(h<.004f)return 0;r=mn(r,11*h/t);t+=cl(h,.12f,5);}return cl(r,0,1)*q9;}
// ---------------- sky
static float cloudD(V q,int o){return fbm(q,o);}
static V sky(V d,int o){float y=mx(d.y,0.f);float sd=mx(dot(d,SUN),0);V top=v(.022f,.085f,.21f),mid=v(.10f,.27f,.43f),hor=v(1.05f,.62f,.32f);V c=mix3(hor,mid,ss(0,.26f,y));c=mix3(c,top,ss(.16f,.75f,y));c=add(c,mul(v(1.3f,.75f,.33f),.55f*powf(sd,7)));c=add(c,mul(v(1.6f,1.15f,.7f),.9f*powf(sd,60)));c=add(c,mul(v(9,7,5),ss(.9992f,.9997f,sd)));
 if(o&&d.y>.004f){for(int k=1;k>=0;k--){float H=k?2.6f:1.0f;V q=v(d.x/(d.y+.30f)*H*2.6f,k*9.f+d.y*3.2f,d.z/(d.y+.30f)*H*2.6f);V w=v(fbm(add(q,v(3,1,8)),4),0,fbm(add(q,v(9,5,2)),4));q=add(q,mul(w,.55f));float a=cloudD(q,o);V sq=add(q,mul(nrm(v(SUN.x,0,SUN.z)),.22f));float b=cloudD(sq,o-1);float cv=k?.48f:.42f;float al=ss(cv,cv+.17f,a)*(k?.55f:.95f)*ss(.0f,.10f,d.y);float li=cl(.42f+(a-b)*4.2f,0,1);float th=ss(cv,cv+.33f,a);V dark=mix3(v(.040f,.052f,.090f),v(.36f,.19f,.17f),ss(.35f,.0f,y));V lit=mix3(v(.62f,.50f,.44f),v(1.75f,.86f,.36f),ss(.45f,.02f,y));V cc=mix3(lit,dark,cl(th*.85f-li*.55f+.1f,0,1));cc=add(cc,mul(v(1.6f,.95f,.5f),.55f*powf(sd,10)*(1-th)));c=mix3(c,cc,al);}}
 return c;}
static V fogc(V d){float sd=mx(dot(nrm(v(d.x,mx(d.y,0)*.4f,d.z)),SUN),0);return add(v(.26f,.36f,.44f),mul(v(1.15f,.60f,.25f),.18f+.95f*powf(sd,4)));}
static float foga(V o,V d,float t){float a=1-expf(-t*.0019f);/* mist lying on the water */float h0=mx(o.y,0),k=.16f;float y=d.y*t;float g=fabsf(y)<1e-3f?t:(1-expf(-k*cl(y,-40,400)))/(k*d.y);float m=.0046f*expf(-k*h0)*g;return 1-(1-a)*expf(-mx(m,0));}
static V LP;
static V shade(V o,V d,float t,H h,int hi){V p=add(o,mul(d,t));int ms=h.m==12||h.m==13;V n;if(ms){n=MN;if(dot(n,d)>0)n=mul(n,-1);}else n=normal(p,mx(.0011f*t,.004f));float trn=0;V al=v(.2f,.2f,.2f);float spec=.2f,gl=20,met=0;V em=v(0,0,0);
 float nz=fbm(mul(p,.9f),3);
 switch(h.m){case 1:{float e=cl(h.a,0,1);al=mix3(v(.010f,.009f,.012f),v(.034f,.036f,.052f),e*.8f+.45f*nz-.12f);al=mix3(al,v(.20f,.11f,.035f),.25f*ss(.30f,.02f,e)*ss(.45f,.65f,nz));spec=.42f;gl=30;if(MODE==2){al=mix3(v(.070f,.008f,.010f),v(.30f,.030f,.020f),e*.85f+.4f*nz-.1f);al=mix3(al,v(.62f,.34f,.08f),.60f*ss(.34f,.02f,e));spec=.8f;gl=32;}break;}
 case 14:{float e=h.a;al=mix3(v(.40f,.10f,.022f),v(.80f,.56f,.26f),ss(0,.85f,e));al=mul(al,.35f+.95f*nz);spec=.45f;gl=16;trn=.5f;break;}
 case 15:{float q=fbm(mul(p,1.1f),4),rr=powf(1-mx(-dot(n,d),0),2);em=mul(v(2.3f,1.15f,.34f),.10f+1.9f*q*q+.9f*rr);};spec=1.5f;gl=90;break;
 case 11:{float e=MODE==2?.35f+.65f*h.a:h.a;al=mix3(v(.030f,.022f,.020f),v(.62f,.40f,.17f),ss(.12f,.95f,e));al=mul(al,.55f+.8f*nz);spec=1.1f;gl=40;met=.35f;break;}
 case 13:al=mul(v(.030f,.024f,.026f),.7f+.7f*nz);spec=.9f;gl=30;break;
 case 12:{float u=h.a,w=h.b,f=w-floorf(w);/* veins branch away from the bones */float q=fbm(v(w*5.5f,u*2.2f,floorf(w)*3.f),4);float r1=1-ss(0,.035f,fabsf(q-.47f)),r2=1-ss(0,.03f,fabsf(fbm(v(w*15.f,u*8.f,2),3)-.45f));float ve=cl(.75f*r1+.40f*r2,0,1);float th=.55f+.45f*fbm(v(w*4,u*4,9),3);trn=th*(1-.72f*ve)*(.40f+.60f*ss(0,.22f,mn(f,1-f)))*(.55f+.45f*u);al=mix3(v(.085f,.022f,.020f),v(.035f,.010f,.012f),ve);al=mul(al,.7f+.6f*nz);float g=(fbm(v(w*22.f,u*9.f,4),3)-.45f);n=nrm(add(n,mul(v(g,g*.6f,-g),.14f)));spec=.35f;gl=18;break;}
 case 2:al=mix3(v(.30f,.105f,.022f),v(.66f,.34f,.075f),cl(h.a,0,1));al=mul(al,.45f+.75f*nz);spec=1.7f;gl=46;met=.7f;break;case 3:al=mix3(v(.030f,.020f,.018f),v(.17f,.085f,.032f),.15f+.85f*ss(.1f,.9f,h.a));if(MODE==2)al=mix3(v(.30f,.17f,.05f),v(.62f,.42f,.17f),.55f);al=mul(al,.5f+.8f*nz);spec=.7f;gl=30;met=.4f;break;
 case 4:{float a=fbm(mul(p,2.6f),4);al=mix3(v(.17f,.125f,.095f),v(.36f,.28f,.20f),a);al=mix3(al,v(.075f,.115f,.045f),ss(.42f,.72f,n.y*.7f+.5f*fbm(mul(p,.7f),3)));al=mul(al,.45f+.55f*ss(-.2f,2.2f,p.y));al=mul(al,.78f);spec=.12f;break;}
 case 5:al=h.a>5?v(.20f,.13f,.06f):v(.13f,.07f,.035f);spec=.35f;break;case 6:al=v(.24f,.045f,.03f);spec=.08f;break;case 7:em=v(7,3.6f,1.2f);break;case 8:{float k=ss(.004f,.010f,h.a);em=mul(v(7.5f,3.0f,.30f),.04f+k*(1-.6f*ss(.02f,.045f,h.a)));break;}case 9:al=v(.62f,.55f,.42f);spec=.7f;gl=50;break;case 10:al=v(.20f,.035f,.03f);spec=.8f;gl=60;em=mul(v(6.5f,1.7f,.25f),h.a*h.a*.9f);break;}
 float wet=ss(5,0,p.y)*(h.m<4||h.m==11);spec*=1+wet;al=mul(al,1-.35f*wet);
 float nl=mx(dot(n,SUN),0);float sh=nl>0?(h.m==12?shadowo(add(p,mul(n,.5f)),SUN,3.0f):shadow(add(p,mul(n,.06f)),SUN)):0;float ao=1,sc=1;for(int i=1;i<=5;i++){float q=.16f*i*i*(h.m>4&&h.m<8?.12f:1);ao-=sc*mx(q-map(add(p,mul(n,q)),0).d,0)*.42f/(q+.3f)*.62f;sc*=.72f;}ao=cl(ao,.06f,1);
 V sunc=v(5.2f,3.15f,1.55f);V thru=v(0,0,0);if(h.m==12){float bk=mx(-dot(n,SUN),0);if(bk>0){float s2=shadowo(sub(p,mul(n,.5f)),SUN,3.0f);thru=mul(v(4.6f,.95f,.20f),(.25f+.75f*bk)*trn*s2*1.05f);}thru=add(thru,mul(v(.10f,.030f,.022f),trn));}float up=.5f+.5f*n.y;V amb=add(mul(v(.20f,.33f,.50f),up),mul(v(.27f,.19f,.12f),1-up));V c=mulv(al,add(mul(sunc,nl*sh),mul(amb,ao*1.15f)));
 V hv=nrm(sub(SUN,d));float sp=powf(mx(dot(n,hv),0),gl)*spec*(gl+8)*.045f;c=add(c,mulv(mix3(v(1,1,1),mul(al,2.2f),met),mul(sunc,sp*nl*sh)));
 float fre=powf(1-mx(-dot(n,d),0),4);V rf=sub(d,mul(n,2*dot(d,n)));c=add(c,mulv(mix3(v(1,1,1),mul(al,2),met),mul(sky(rf,0),(.05f+.55f*fre)*spec*.55f*ao)));
 float tr=powf(mx(dot(d,SUN),0),3);if(h.m==2)c=add(c,mul(v(1.3f,.62f,.16f),.30f*tr*sh+.10f*mx(dot(mul(n,-1),SUN),0)));
 if(MODE==2&&h.m!=15){V l=sub(PRL,p);float ld=len(l);c=add(c,mulv(al,mul(v(7,4.2f,1.7f),(.15f+mx(dot(n,mul(l,1/ld)),0))*9/(9+ld*ld))));}
 V l=sub(LP,p);float ld=len(l);c=add(c,mulv(al,mul(v(9,4.6f,1.7f),mx(dot(n,mul(l,1/ld)),0)*1.5f/(1+ld*ld))));
 return add(add(c,em),thru);}
static float DEP,MK[5];
#pragma omp threadprivate(DEP,MK)
static V render(V o,V d){float t;H h;float tw=d.y<-1e-4f?-o.y/d.y:1e9f;int hit=trace(o,d,mn(tw,420),&t,&h,1,340);V c;float dist;for(int i=0;i<5;i++)MK[i]=0;
 if(hit){V P=add(o,mul(d,t));if(h.m>=5&&h.m<=7)MK[3]=1;if(h.m==7||h.m==8||h.m==15||(h.m==10&&h.a>.25f))MK[4]=1;if(h.m!=4&&!MK[3]){if(MODE==1){V l=sub(P,DP);float ly=l.y,lz=fabsf(dot(l,DS));if(h.m==12||h.m==13)MK[2]=ss(6,58,lz);else if(head(P,0).d<.6f||body(&S[0],P,0).d<.6f)MK[1]=ss(4,30,ly);else MK[2]=ly>6?ss(8,58,lz):0;}else if(P.y>12)MK[1]=ss(46,12,len(sub(P,HP)));}
  c=shade(o,d,t,h,1);dist=t;}
 else if(tw<900){MK[0]=1;V p=add(o,mul(d,tw));float a=1/(1+tw*.012f);V q=v(p.x*.55f,0,p.z*.55f);float e=.05f;/* swell and ripples */
  #define WH(X,Z) (fbm(v((X)*.32f,2,(Z)*.55f),4)*1.4f+fbm(v((X)*1.7f,5,(Z)*2.6f),3)*.34f)
  float w0=WH(p.x,p.z),wx=WH(p.x+e,p.z)-w0,wz=WH(p.x,p.z+e)-w0;V n=nrm(v(-wx/e*.20f*a,1,-wz/e*.20f*a));V r=sub(d,mul(n,2*dot(d,n)));if(r.y<.01f)r.y=.01f;r=nrm(r);float t2;H h2;V rc;p.y=.02f;if(trace(p,r,300,&t2,&h2,1,150)){rc=shade(p,r,t2,h2,0);float f=foga(p,r,t2);rc=mix3(rc,fogc(r),f);}else rc=sky(r,5);
  float fre=.04f+.96f*powf(1-mx(-dot(n,d),0),5);V deep=v(.018f,.060f,.066f);c=add(mul(deep,1-fre),mul(rc,cl(fre*1.15f+.10f,0,1)));V hv=nrm(sub(SUN,d));c=add(c,mul(v(3.6f,2.3f,1.2f),powf(mx(dot(n,hv),0),420)*2.2f));
  /* white water where the giant breaks the surface */float nr=1e9f;for(int i=0;i<NB;i++)nr=mn(nr,body(&S[i],v(p.x,.2f,p.z),0).d);if(MODE==1)nr=mn(nr,perch(v(p.x,.2f,p.z),0)*1.6f+1.5f);else nr=mn(nr,len(v(p.x-AX.x,0,p.z-AX.z))-17);float fm=ss(13,0,nr)*ss(.46f,.70f,fbm(v(p.x*.8f,1,p.z*.8f),6)+.30f*ss(7,0,nr));c=mix3(c,v(1.0f,.93f,.84f),.8f*fm);
  V l=sub(LP,p);float ld=len(l);c=add(c,mul(v(1.0f,.5f,.18f),.55f/(1+ld*ld*.25f)));dist=tw;}
 else{c=sky(d,7);dist=1e4f;}
 if(dist<9e3f){float f=foga(o,d,dist);c=mix3(c,fogc(d),cl(f,0,.97f));}else{c=mix3(c,fogc(d),.75f*expf(-mx(d.y,0)*16));}
 DEP=dist;
 /* drifting spray around the bases */float acc=0;V bs[4]={{16,0,56},{54,0,58},{-10,0,72},{88,0,92}};float br[4]={12,14,10,20};for(int i=0;i<4;i++){V q=sub(bs[i],o);float tc=dot(q,d);if(tc<0||tc>dist+4)continue;V m=add(o,mul(d,tc));V e=sub(m,bs[i]);float g=expf(-(e.x*e.x+e.z*e.z)/(br[i]*br[i])-mx(e.y,0)*mx(e.y,0)/(br[i]*br[i]*(i?.30f:.55f)));acc+=g*ss(.30f,.75f,fbm(mul(m,.30f),6))*(i?.8f:1.7f);}
 if(dist>150||1){for(int i=0;i<26;i++){float bx=-34+26*hs(i,1,9)+10*hs(i,2,4),by=17+13*hs(i,3,2)+.35f*bx,bz=62+34*hs(i,5,7);if(bz>dist)continue;V q=sub(v(bx,by,bz),o);float tc=dot(q,d);V e=sub(mul(d,tc),q);float sz=.55f+.45f*hs(i,8,8),w=e.x/sz,fl=.15f+.75f*hs(i,6,3);float yy=e.y/sz-fl*(fabsf(w)-.9f*w*w)*.9f;if(fabsf(w)<1&&fabsf(yy)<.13f*(1.15f-fabsf(w)))c=mix3(c,v(.03f,.035f,.05f),.88f);}}
 c=mix3(c,mix3(v(.75f,.74f,.72f),v(1.35f,1.02f,.70f),.45f),cl(acc*.62f,0,.62f));return c;}
int main(int ac,char**av){int W=atoi(av[1]),Hh=atoi(av[2]),AA=atoi(av[3]);PORT=ac>5&&atoi(av[5]);if(ac>6)MODE=atoi(av[6]);
 SUN=nrm(v(-.80f,.30f,.30f));
 DP=v(38.5f,30.5f,74);DX=nrm(v(-.52f,0,-.854f));DY=v(0,1,0);DS=cross(DX,DY);PC=v(41.5f,-4.5f,79);
 {V l[]={{-9,-3,0},{-1,2,0},{7.0f,10,.0f},{9.5f,17.5f,-1.5f},{11.0f,24.5f,-4.5f},{17.0f,29.2f,-9.0f},{25.5f,28.0f,-14.0f},{34.5f,23,-18}};float r[]={7,7.0f,6.9f,6.1f,5.3f,4.8f,4.4f,4.0f};V k[8];for(int i=0;i<8;i++)k[i]=LW(l[i]);spline(&S[0],k,r,8,nrm(add(mul(DX,-.75f),mul(DY,.66f))));}
 {V l[]={{-8,-6,0},{-17,-9,0},{-27,-12.5f,-3},{-33,-15,-15},{-26,-16.5f,-28},{-11,-17.5f,-34},{4,-23,-33},{13,-34,-28},{16,-48,-24}};float r[]={6.5f,5.8f,5.0f,4.4f,3.9f,3.4f,2.8f,2.2f,1.6f};V k[9];for(int i=0;i<9;i++)k[i]=LW(l[i]);spline(&S[1],k,r,9,v(0,1,.05f));}
 {V hp=LW(v(27.0f,26.8f,-15.0f));HP=hp;}HF=nrm(v(-.80f,-.34f,-.50f));HS=nrm(cross(HF,v(0,1,0)));HU=cross(HS,HF);HZ=19.5f;
 {Wg a={{-3.5f,6.5f,6},{-12,18,14},{-5,36,25},{{-6,56,54},{-14,33,60},{-20,12,54},{-22,-3,39}},{-19,-6,6}};WG[0]=a;Wg b={{-3.5f,6.5f,6},{-13,21,15},{-5,46,25},{{-2,60,55},{-11,44,64},{-18,20,62},{-21,-3,44}},{-19,-6,6}};WG[1]=b;}
 if(MODE==2){AX=v(47,0,80);CYL=1;TW[3].p=v(47,-4,80);TW[3].s=12.5f;TW[3].br=5.3f;TW[3].rot=.35f;
  {enum{N=22};V k[N];float r[N];int M=N-6;for(int i=0;i<M;i++){float u=i/(M-1.f);float th=(-1.95f+6.2832f*1.95f*(1-u));float R=22.0f-4.0f*u;float y=mixf(-26,38,powf(u,.90f));k[i]=v(AX.x+R*cosf(th),y,AX.z+R*sinf(th));r[i]=mixf(2.0f,5.1f,ss(0,.45f,u));}
   V t[6]={{37.5f,45.0f,62},{31.5f,50.5f,60.5f},{25.0f,49.5f,58.5f},{21.5f,44.0f,56.5f},{19.0f,40.0f,54.0f},{13.0f,36,50.5f}};float tr[6]={5.0f,4.7f,4.3f,3.9f,3.3f,2.5f};for(int i=0;i<6;i++){k[M+i]=t[i];r[M+i]=tr[i];}
   spline(&S[0],k,r,N,v(0,1,0));for(int i=0;i<=NP;i+=6)fprintf(stderr,"%d %.0f %.0f %.0f\n",i,S[0].p[i].x,S[0].p[i].y,S[0].p[i].z);}
  NB=1;HP=v(17.0f,39.0f,52.5f);HF=nrm(v(-.80f,-.36f,-.48f));HS=nrm(cross(HF,v(0,1,0)));HU=cross(HS,HF);HZ=24.0f;
  Lg a={{39,39.5f,60},{41,25.5f,52},{29.0f,18.0f,49},{-.90f,.25f,-.20f},{.20f,.15f,-.95f},1.0f};LG[0]=a;Lg b={{61,24,69},{63,13,57},{53,5.0f,52},{-.80f,-.18f,-.50f},{.52f,.0f,-.82f},.95f};LG[1]=b;Lg c_={{30,9,70},{20.5f,11.5f,61},{15.5f,3.2f,55},{-.80f,-.10f,-.55f},{.55f,.05f,-.80f},1.0f};LG[2]=c_;PRL=v(23.1f,21.6f,48.0f);for(int i=0;i<3;i++){LG[i].dir=nrm(LG[i].dir);LG[i].side=nrm(sub(LG[i].side,mul(LG[i].dir,dot(LG[i].side,LG[i].dir))));}NL=3;
 }
 TR=malloc(sizeof(Tr)*40000);ND=malloc(sizeof(Nd)*40000);if(MODE==1){wing(0,0);wing(1,8);build(0,NT);}fprintf(stderr,"tris %d\n",NT);
 BP=v(-7.0f,-.05f,24);{float c=cosf(.5f),s=sinf(.5f);V l=v(.4f+1.22f,.2f+2.12f,-.2f);LP=add(BP,v(c*l.x-s*l.z,l.y,s*l.x+c*l.z));}
 V o=v(0,2.6f,0),ta=v(1.0f,18.2f,50);float fov=.655f;if(PORT){if(MODE==1){o=v(13,2.6f,-6);ta=v(26.0f,12.5f,50);fov=.88f;BP=v(12.5f,-.05f,22);}else{o=v(12,2.6f,-2);ta=v(23.5f,11.5f,50);fov=.86f;BP=v(12.0f,-.05f,25);}float c=cosf(.5f),s=sinf(.5f);V l=v(1.62f,2.32f,-.2f);LP=add(BP,v(c*l.x-s*l.z,l.y,s*l.x+c*l.z));}
 V f=nrm(sub(ta,o)),r=nrm(cross(v(0,1,0),f)),u=cross(f,r);float*im=malloc(sizeof(float)*3*W*Hh),*dm=malloc(sizeof(float)*W*Hh),*mk=calloc(sizeof(float),5*W*Hh);
 #pragma omp parallel for schedule(dynamic,2)
 for(int y=0;y<Hh;y++)for(int x=0;x<W;x++){V c=v(0,0,0);for(int s=0;s<AA*AA;s++){float px=(x+(s%AA+.5f)/AA-W*.5f)/(Hh*.5f),py=-(y+(s/AA+.5f)/AA-Hh*.5f)/(Hh*.5f);V d=nrm(add(f,add(mul(r,px*fov),mul(u,py*fov))));V q=render(o,d);if(!s)dm[y*W+x]=DEP;for(int i=0;i<5;i++)mk[5*(y*W+x)+i]+=MK[i]/(AA*AA);/* tame fireflies before averaging */float m=mx(q.x,mx(q.y,q.z));if(m>12)q=mul(q,12/m);c=add(c,q);}c=mul(c,1.f/(AA*AA));im[3*(y*W+x)]=c.x;im[3*(y*W+x)+1]=c.y;im[3*(y*W+x)+2]=c.z;}
 FILE*fp=fopen(av[4],"wb");fwrite(im,sizeof(float),3*W*Hh,fp);fclose(fp);{char n[300];snprintf(n,300,"%s.z",av[4]);fp=fopen(n,"wb");fwrite(dm,4,W*Hh,fp);fclose(fp);snprintf(n,300,"%s.m",av[4]);fp=fopen(n,"wb");fwrite(mk,4,5*W*Hh,fp);fclose(fp);}return 0;}
