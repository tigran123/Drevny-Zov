// "Древний зов" | The seventh turn | HDR software renderer
// Final movement, included by film.cpp
#include <cmath>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <array>
#include <omp.h>
using namespace std;
constexpr float TAU=6.28318530718f;
float sat(float t){return min(1.f,max(0.f,t));}
float ease(float t){t=sat(t);return t*t*(3-2*t);}
float sq(float t){return t*t;}
float bell(float x){return expf(-x*x);}
float mix(float a,float b,float x){return a+(b-a)*x;}
struct RGB {
 float r=0,g=0,b=0;
 RGB operator+(RGB o)const{return {r+o.r,g+o.g,b+o.b};}
 RGB operator*(float x)const{return {r*x,g*x,b*x};}
 RGB& operator+=(RGB c){r+=c.r;g+=c.g;b+=c.b; return *this;}
};
RGB mix(RGB a,RGB b,float x){return a*(1-x)+b*x;}
struct RNG{
 uint32_t state;
 float num(){state^=state<<13;state^=state>>17;state^=state<<5;return (state>>8)*(1.f/16777216);}
 float sym(){return 2*num()-1;}
 float gau(){return (sym()+sym()+sym()+sym())*.86f;}
};
struct Screen{
 int w,h;vector<RGB> pix;
 Screen(int x,int y):w(x),h(y),pix(x*y){}
 RGB& at(int x,int y){return pix[y*w+x];}
 RGB sample(float x,float y){
   x=min(w-1.001f,max(x,0.f));y=min(h-1.001f,max(y,0.f));int i=int(x),j=int(y);
   return mix(mix(at(i,j),at(i+1,j),x-i),mix(at(i,j+1),at(i+1,j+1),x-i),y-j);
 }
 void point(float x,float y,RGB c) {
  if(x<0||x>=w-1||y<0||y>=h-1)return;
  int i=int(x),j=int(y);x-=i;y-=j;
  at(i,j)+=c*((1-x)*(1-y));at(i+1,j)+=c*(x*(1-y));
  at(i,j+1)+=c*((1-x)*y);at(i+1,j+1)+=c*(x*y);
 }
 void spot(float x,float y,float rad,RGB c){
   if(rad<.51f){point(x,y,c);return;}
   float f=1/(rad*rad); c=c*(.31831f*f);
   int R=ceilf(rad*2.4f);
   if(x<-R||x>w+R||y<-R||y>h+R)return;
   for(int j=max(0,int(y)-R);j<=min(h-1,int(y)+R);j++) {
    RGB cc=c*bell((j-y)/rad);
    for(int i=max(0,int(x)-R);i<=min(w-1,int(x)+R);i++)at(i,j)+=cc*expf(-sq(i-x)*f);
   }
 }
 Screen shrink(){
  Screen b(w/2,h/2);
  for(int j=0;j<b.h;j++)for(int i=0;i<b.w;i++)b.at(i,j)=(at(i*2,j*2)+at(i*2+1,j*2)+at(i*2,j*2+1)+at(i*2+1,j*2+1))*.25f;
  return b;
 }
 void blur(){
  vector<RGB> b(pix.size());
  for(int j=0;j<h;j++)for(int i=0;i<w;i++)b[j*w+i]=(at(max(0,i-2),j)+at(min(w-1,i+2),j)+(at(max(0,i-1),j)+at(min(w-1,i+1),j))*4+at(i,j)*6)*.0625f;
  for(int j=0;j<h;j++)for(int i=0;i<w;i++)pix[j*w+i]=(b[max(0,j-2)*w+i]+b[min(h-1,j+2)*w+i]+(b[max(0,j-1)*w+i]+b[min(h-1,j+1)*w+i])*4+b[j*w+i]*6)*.0625f;
 }
};
// music.dat holds nine control values for every 1/24 s of the 352 s master, and
// row k is centred on (k+.5)/24 s. The picture has `fps` frames a second, and
// frame f shows the time (f+.5)/fps. ctrl and palette hold one entry per frame.
constexpr int ROWS=8448,SECONDS=352;
static int fps=60;
// The deep field of stars has this many times its usual number. At 0 the sky
// and the closing galaxy are as they were without it.
static float myriad=1;
struct Control {float bass,mid,hi,loSlow,midSlow,hiSlow,kick,word,metal;} music[ROWS];
static vector<Control> ctrl;
#include "color.hpp"
struct Vec{float x,y,z;};
struct Cam{
 float t,dt,open,turn,tilt,roll,size,shift,vert,lambda,twist,height,phase,bob,cycle,fire,petal,expose;
 float co,si,croll,sroll;
 int W,H;
 Control a;
 Tint tint;
 float hush,mu,launch,out,fade,ignition,ray,finale,bead,travel,heart,calm;
 // df is a fraction of a frame, so sub-frame samples keep their shutter angle.
 Cam(int w,int f,float df=0):t((f+.5f+df)/fps),W(w),H(w*9/16),a(ctrl[f]),tint(palette[f]){
  dt=t-322.23f;
  auto s=[&](float l,float r){return ease((dt-l)/(r-l));};
  ignition=s(-.05,.29f);
  hush=1-.88f*s(-1.18,-.42)* (1-s(-.04,.35));
  launch=s(-.9f,1.32f);
  open=s(-.18,4.75);
  out=s(16.1,21.2);
  finale=s(21.24,27.2);
  fade=(1-s(26.32,29.65))*s(-12.42,-11.03);
  calm=s(15.4,18.85);
  turn=(dt-1.01f)/2.46f;
  if(dt<0.f)turn=-1.01f/2.46f+.065f*dt+(.406504f-.065f)*(expf(dt*1.4f)-1)/1.4f;
  turn=min(7.f,turn);
  cycle=TAU*turn/7;
  fire=ignition*(1-out);
  tilt=1.51f-.12f*s(-10,-1)-1.15f*open+.095f*s(5,13)-.225f*s(13,20)+.94f*finale;
  roll=-.26f+.15f*s(-10,0)+(.053f*dt+.10f*s(0,10))*launch+.1f*finale;
  size=mix(.492f-.085f*s(-10,0),.153f,open);
  size*=1-.107f*bell((dt-1.6f)/1.7f)-.076f*s(4,9)+.08f*s(10,16)+.36f*finale;
  shift=0;vert=0;
  mu=.39f+.2f*s(-5,1.5)-.395f*s(1.4,7)+.12f*s(7,14)-.24f*s(14,19);
  lambda=.54f+.2f*open+.12f*s(3,10)-.24f*out;
  twist=-.42f+.70f*s(-10,5)+.45f*s(4,18)-.2f*finale;
  height=.22f+.7f*launch+.13f*s(-9,-1)-.65f*out;
  phase=0;
  bob=.54f+.16f*dt;
  petal=(.03f+.97f*ignition)*hush;
  heart=bell(dt/.52f)*ignition+bell((dt-21.42f)/.53f)*s(21.26,21.44);
  ray=expf(-max(0.f,dt-21.38f)*.42f)*s(21.27,21.45);
  expose=1+.36f*heart;
  travel=s(-1.8,1.01);
  bead=mix(.46f,.96f,travel)*(powf(1-s(18.23,21.37),7));
  co=cosf(tilt);si=sinf(tilt);croll=cosf(roll);sroll=sinf(roll);
 }
 Vec project(float x,float y,float z){
  float d=x*0+y*si+z*co;
  float sc=size*H/(1-d*.092f);
  float b=y*co-z*si;
  return {W*.5f+sc*(croll*x-sroll*b+shift),H*.5f-sc*(sroll*x+croll*b+vert),d};
 }
 Vec surf(float r,float th){
  // z=r exp(7i th), w=r^(1/7) exp(i th), w^7=z.
  if(r<1.e-20f)return project(0,0,0);
  float p=7*th+phase;
  float u=r*cosf(p),v=r*sinf(p);
  float R=expf(logf(r)*(1.f/7.f)+lambda*u);
  float T=th+mu*v+twist*r*r+.4f;
  return project(R*cosf(T),R*sinf(T),height*(v*cosf(bob)+u*sinf(bob)));
 }
};
RGB cobalt={.0035,.048,.49},ice={.032,.64,1.0},aqua={.017,.72,.9},saffron={1,.237,.032},warm={1,.61,.19},honey={1,.84,.56};
void star(Screen &b,Vec p,float gain,float S,RGB col,float rad){
 float r=rad*S;
 b.spot(p.x,p.y,r*.8f,col*(gain*r*r*17));
 b.spot(p.x,p.y,r*2.5f,col*(gain*r*r*11));
 b.spot(p.x,p.y,r*6,col*(gain*r*r*20));
 b.spot(p.x,p.y,r*18,col*(gain*r*r*36));
}
void filaments(Screen &b,Cam c){
 RNG rng{83145};float S=b.h/720.f;
 int n=385;
 int steps=int(2430*S);
 for(int j=0;j<n;j++){
  float k=(j+rng.num())/n;
  float seed=rng.num(),off=TAU*rng.num(),p=TAU*rng.num();
  float r0=.057f+1.047f*k;
  rng.sym();
  float power=.008+.206*powf(seed,7)+.86f*powf(seed,39);
  RGB base=mix(cobalt,ice,.29f+.29f*sinf(k*13));
  float band=.5f+.5f*sinf(35*k+1.4f*sinf(11*k));
  float hot=bell((k-.22f)/.054f)+bell((k-.91f)/.023f)+.85f*bell((k-.62f)/.032f);
  RGB line=mix(c.tint.cool(base,.62f),c.tint.warm(mix(saffron,warm,.05f+.28f*seed),.64f),sat(hot));
  float jit=rng.num();
  Vec prev{};RGB old{};
  for(int i=0;i<=steps;i++){
    float th=TAU*((i+jit)/steps);
    float u=7*th;
    float r=r0*(1+.055f*sinf(3*th+19*k-c.dt*.27f)+.032f*sinf(2*u+10*k+c.dt*.49f)+.012f*sinf(3*u-23*k+.38f*c.dt)+.004f*sinf(9*u+off-c.dt*.68f));
    Vec a=c.surf(r,th);
    float shine=.5f+.5f*cosf(2*th+13*k+c.dt*.7f),spec=.5+.5*cosf(5*th+65*k+c.dt*.33f);
    float q=.015f+.73f*sq(shine)+.08f*spec+1.9f*sq(spec*spec*shine);
    float pass=bell(3.9f*sinf((th-c.cycle)*.5f));
    float attack=1+.82f*c.a.kick*bell(8.f*(k-.85f));
    float level=c.petal*(1-c.out)*(.70f+.62f*c.a.midSlow);
    float dist=th*7/TAU;
    float memory=c.ignition*max(ease((c.turn+.12f-dist)/.28f),ease((dist-6.63f)/.37f)*ease((c.turn+.12f)/.28f));
    float imprint=memory*(.36f+.48f*sq(cosf(u*.5f)))*bell((k-.75f)/.23f);
    RGB col=mix(mix(line,RGB{1,.34,.055},imprint),RGB{1,.4,.12},c.fire*pass*.74f)*((.05+1.32*band)*power*q*(.47f+1.1f*k)*level*attack*(1+1.35f*imprint+c.fire*pass*1.3f));
    if(i>0){
     float dx=a.x-prev.x,dy=a.y-prev.y,len=sqrtf(dx*dx+dy*dy);
     int m=1+int(1.28f*len);
     RGB avg=(col+old)*(.5f*S*(len+.09f*S)/m);
     for(int l=0;l<m;l++){float f=(l+.5f)/m;b.point(prev.x+dx*f,prev.y+dy*f,avg);}
    }
    prev=a;old=col;
  }
 }
}
void thread_of_light(Screen& b,Cam c){
 float S=b.h/720.f;
 RNG rng{8357002};
 float shine=.5f+.5f*c.a.mid+1.3f*c.a.word+.8f*c.a.kick;
 float orient=1-c.open;
 float alive=1-ease((c.dt-18.23f)/2.99f);
 for(int j=0;j<106;j++){
  float rho=rng.gau(),sig=rng.num(),off=TAU*rng.num(),p=TAU*rng.num();
  float pix=.035f+1.37f*powf(sig,12);
  bool solo=j==0;
  int n=int(3750*S);Vec prev{};
  for(int i=0;i<=n;i++){
   float x=TAU*(float(i)/n-.57f);
   float th=c.cycle+x;
   float u=7*th;
   float thick=(1+.79f*cosf(u+p+c.dt*.3f))*(.03f+.064f*c.open);
   float r=c.bead*(1+(solo?0:rho*thick+.013f*sinf(4*u+off+c.dt)+.006f*sinf(20*u+p-c.dt*.7f)));
   Vec v=c.surf(r,th);
   float after=bell(x/(x>0?.15f:.52f));
   float m= .005f+.90f*after+.09f*orient;
   float q=.44f+.56f*sq(cosf(u+off+.28f*c.dt));
   RGB col=mix((j%5==0?ice:saffron),warm,sig*sig*.72f);
   RGB cc=solo?honey*((.13f+.37f*c.fire+5*after)*alive):col*(m*pix*q*shine*alive);
   if(i>0){
    float dx=v.x-prev.x,dy=v.y-prev.y,len=sqrtf(dx*dx+dy*dy);
    int m=1+int(1.23f*len);cc=cc*(S*len*c.hush/m);
    for(int l=0;l<m;l++){float f=(l+.5f)/m;b.point(prev.x+dx*f,prev.y+dy*f,cc);}
   }
   prev=v;
  }
 }
 
 
}
// Four scales of stardust. Random draws are seeded per layer and fixed in time.
unsigned int scramble(unsigned int i){i^=i>>16;i*=0x7feb352d;i^=i>>15;i*=0x846ca68b;i^=i>>16;return i;}
float lattice(int i,int j){return float(scramble(unsigned(i)*3377u+unsigned(j)*101113u)>>8)*(2.f/16777216)-1;}
float noise2(float x,float y){
 int i=floorf(x),j=floorf(y);float u=ease(x-i),v=ease(y-j);
 return mix(mix(lattice(i,j),lattice(i+1,j),u),mix(lattice(i,j+1),lattice(i+1,j+1),u),v);
}
float cloud(float x,float y){
 float v=0,f=.53f;
 for(int i=0;i<6;i++){
  v+=f*noise2(x,y);float a=x*1.71f+y*1.19f;
  y=y*1.71f-x*1.19f-.715f;x=a+.321f;f*=.525f;
 }
 return v;
}
Screen nebula(Cam c){
 Screen bg(c.W/3,c.H/3);
 for(int j=0;j<bg.h;j++)for(int i=0;i<bg.w;i++){
   float u=(i-bg.w*.5f)/bg.h,v=(j-bg.h*.5f)/bg.h;
   float x=u+.004f*c.dt,y=v+.025f*c.open;
   float sw=cloud(x*3.6f+3.4f,y*3.6f+.006f*c.dt);
   float dust=cloud(6*x+.36f*sw,6*y+7+sw*.39f);
   float curl=cloud(16*x+2*dust,16*y+.012f*c.dt);
   float dist=fabsf(y+.32f*x+.18f*sw+.034f*dust+.04f);
   float light=(.53f+.62f*dust+.18f*curl)*(.75f*expf(-dist*7.7f)+.2f*expf(-dist*1.8f));
   float alt=(.3f+.74f*sw+.12f*curl)*expf(-dist*5.f);
   RGB col=RGB{.002f,.004f,.010f}+RGB{.005f,.012f,.046f}*light+RGB{.022f,.006f,.02f}*max(0.f,alt);
   bg.at(i,j)=col*((.61f+.52f*c.fire+.32f*c.ray)*(1.1f-.64f*(u*u+v*v)));
 }
 return bg;
}
void universe(Screen &b,Cam c){
 float S=c.H/720.f;
 RNG ran{8857};
 for(int i=0;i<9200;i++){
   float z=ran.num(),x=ran.sym()*1.48f,y=ran.sym()*.91f;
   if(i>5500)y=y*.21f-x*.32f-.06f;
   float drift=.0035f+.009f*z*z;
   x-=drift*c.dt; y+=drift*1.2f*sinf(c.dt*.17f)-.028f*c.open;
   float zoom=1+drift*(6*c.open+13*c.finale); x*=zoom;y*=zoom;
   float a=c.W*.5f+x*c.H,d=(.5f+y)*c.H;
   float mag=ran.num(),tw=ran.num()*TAU;
   RGB tone=mix(ice,honey,ran.num());
   float R=.22f+.31f*z+.53f*powf(mag,49);
   float gain=.009f+.087f*sq(mag)+.32f*powf(mag,14)+1.7f*powf(mag,245);
   gain*=((.73f+.26f*sinf(tw+c.dt*(.39f+z)))+c.a.metal*.25f);
   if(i>5500)gain*=.19f;
   if(mag>.992f)star(b,{a,d,1},gain*.059f,S,tone,R);
   else b.spot(a,d,S*R,tone*(gain*S*S));
 }
 // The deep field of film.cpp goes on here with the same law of brightness.
 // Three stars in five are spread evenly, half as densely as there, and two
 // are gathered along the band of the nebula.
 RNG far{71933};
 int n=int(108000*myriad);
 for(int i=0;i<n;i++){
   float z=sq(far.num()),x=far.sym()*1.48f,y=far.sym()*.91f;
   float u=far.num(),tw=far.num()*TAU,hue=far.num(),lane=far.gau();
   if(i%5>2)y=lane*.09f-x*.32f-.06f;
   float drift=.0035f+.009f*z*z;
   x-=drift*c.dt; y+=drift*1.2f*sinf(c.dt*.17f)-.028f*c.open;
   float zoom=1+drift*(6*c.open+13*c.finale); x*=zoom;y*=zoom;
   float gain=.003f/mix(.075f,1.f,u)*((.73f+.26f*sinf(tw+c.dt*(.39f+z)))+c.a.metal*.25f);
   b.spot(c.W*.5f+x*c.H,(.5f+y)*c.H,.8f,mix(ice,honey,hue)*(gain*S*S));
 }
}
void pollen(Screen& b,Cam c){
 float S=c.H/720.f;
 RNG g{3449};
 float life=c.ignition*(1-c.out);
 float breath=.58f+.37f*c.a.hi+.96f*c.a.metal;
 // Small glowing grains projected from a turbulent neighbourhood of the surface
 for(int i=0;i<84000;i++){
  float u=g.num(),v=g.num(),h=g.sym(),ph=TAU*g.num();
  float r=.08f+1.07f*u;
  float th=TAU*v+.022f*c.dt*(.14f+.36f*u*u+.42f*h);
  float k=g.num();
  float free=.001f+.142f*sq(k*k);
  float mag=g.num(),off1=g.gau(),off2=g.gau(),off3=g.gau();
  float amp= .02f+.11f*sq(mag)+.61f*powf(mag,20)+2.0f*powf(mag,87);
  float wave=.21f+.79f*sq(sinf(th*4+4*u+c.dt*.31f));
  float near=bell(4*sinf((th-c.cycle)*.5f));
  float fuel=life*(.09f+2.5f*wave*wave)*(.33f+u)*(1.f+.82f*near);
  float density=c.hush*(.095f*(1-c.out)+fuel)*breath;
  float w=mag>.989f?.63f:.33f;
  float rad=w*(1+.9f*k*k);
  float dr=.036f*sinf(th*14+u*21+c.dt*.43f)+.02f*cosf(th*21-u*11-c.dt*.25f);
  Vec p=c.surf(r+dr,th);
  float s=c.size*c.H*free;
  p.x+=s*(off1+.55f*sinf(ph+c.dt*.31f));
  p.y+=s*(off2+.49f*cosf(ph+c.dt*.43f));
  RGB color=mix(mix(ice,cobalt,u*u),warm,sat(.26f+.42f*h+.80f*near));
  float energy=amp*S*S*density*(.12f+.88f*sq(sinf(ph+c.dt*(.57f+.76f*u))));
  b.spot(p.x,p.y,S*rad,color*energy);
 }
 // Comet-like spray along the lifted path, with a gold afterimage.
 float active=c.hush*(1-ease((c.dt-18.23f)/3.1f));
 for(int i=0;i<15800;i++){
  float k=g.num(),u=g.num(),h=g.gau(),j=g.gau(),m=g.num(),ph=TAU*g.num();
  float offset=-powf(k,1.65f)*(.75f+.55f*c.open)+.03f*h;
  float r=c.bead*expf(.078f*j*(.14f+k));
  Vec p=c.surf(max(r,1.e-20f),c.cycle+offset+.011f*cosf(ph+c.dt));
  float s=c.size*c.H*(.045f+.11f*c.open)*u*u*(k+.22f);
  p.x+=s*(h+.49f*sinf(ph+c.dt*.46f));
  p.y+=s*(j+.42f*cosf(ph+c.dt*.52f));
  RGB col=mix(saffron,honey,u*u);
  float energy=active*(.06f+1.83f*powf(m,14))*(.22f+.78f*sq(sinf(ph+c.dt*.92f)))*(.23f+.87f*c.a.mid+.75f*c.a.word);
  b.spot(p.x,p.y,S*(.4f+.51f*u),col*(energy*S*S));
 }
}
void small_suns(Screen &b,Cam c){
 float S=c.H/720.f;
 for(int i=0;i<7;i++){
  float dist=c.turn-i;
  float strength=ease((dist+.14f)/.23f)*(1-c.out);
  Vec p=c.surf(.96f,i*TAU/7);
  float q=strength*(.8f+.2f*cosf(1.7f*c.dt+i)+.42f*c.a.kick);
  star(b,p,q*1.92f,S,RGB{1,.43f,.11f},1.82f);
  star(b,p,q*.8f,S,honey,.82f);
 }
}
void return_of_light(Screen& b,Cam c){
 const float dt=c.dt-21.35f;
 if(dt<-.1f)return;
 float t=max(dt,0.f);
 float S=b.h/720.f;
 float energy=ease((dt+.1f)/.38f)*(.09f+.51f*expf(-t*.29f)+.46f*c.a.mid);
 float scale=.009f+.46f*(1-expf(-t*.62f))+.046f*t;
 float a=.42f+.80f*ease(t/4.8f);
 float ct=cosf(a),st=sinf(a);
 // With the deep field the galaxy is resolved into stars. Its 84,500 grains
 // keep three fifths of their light and are as small in pixels in any frame
 // as they were at 720 lines. The rest of the light goes to a million fainter
 // stars along the same seven arms, .8 pixel in radius, with the law of the
 // deep field below the faintest grain. The whole gives the light it gave.
 const int grains=84500,faint=int(1000000*myriad);
 const bool deep=faint>0;
 const float share=.4f,least=.07f;
 // .078 is the mean of the grains' law, -log(least)/(1-least) that of 1/mix(least,1,q).
 const float unit=deep?share*grains*.078f*(1-least)/(-logf(least)*faint):0;
 RNG g{1227},far{640007};
 for(int n=0;n<grains+faint;n++){
   const bool grain=n<grains;
   const int i=grain?n:n-grains;
   RNG& from=grain?g:far;
   float h=from.gau(),u=from.num(),j=from.sym(),q=from.num(),k=from.gau(),ph=from.num()*TAU;
   float r=powf(u,.64f)*(1+.045f*k);
   float arm=(i%7)*TAU/7.f;
   float theta=arm+1.7f+2.98f*r+.16f*h*(.18f+u)+.11f*sqrtf(t)*j+.38f*t/(.35f+r);
   float x=r*cosf(theta),y=r*sinf(theta);
   float depth=k*.058f+.115f*sin(7*theta-.38f*t)*u;
   float w=y*ct+st*depth, v=y*st-ct*depth;
   float rad=c.H*scale/(1-.47f*scale*v);
   float xx=c.W*.5f+rad*(.969f*x-.247f*w),yy=c.H*.5f-rad*(.247f*x+.969f*w);
   RGB col=mix(mix(honey,saffron,u*.97f),ice,sat(.97f*u+.24f*h-.26f));
   float twink=sq(sinf(ph+dt*(.54f+.24f*h)));
   float size=S*(.42f+.32f*sq(q)+.57f*u*scale);
   float bright=(.028f+.098f*sq(q)+.88f*powf(q,50))*(.36f+.94f*twink)*energy*S*S;
   if(deep){
    size=grain?max(.8f,size/S):.8f;
    bright=grain?bright*(1-share):unit/mix(least,1.f,q)*(.36f+.94f*twink)*energy*S*S;
   }
   bright*=(1.3f+5.6f*ease(t*.78f))*ease(t*2.f)*(.26f+.84f*c.a.hi+.6f*c.a.metal);
   b.spot(xx,yy,size,col*bright);
 }
 star(b,{b.w*.5f,b.h*.5f,0},(.5f+3.3f*c.ray+.55f*c.a.word)*energy,S,honey,4.f);
}
unsigned char encode(float y,float noise){return (unsigned char)min(255.f,max(0.f,255.f*sqrtf(y*y/(y*y+.86f*y+.026f))+noise+.5f));}
// The output has 8 bits to a channel, or 16 with the low byte first. In 8
// bits a little noise hides the steps, and a fade scales the level after it is
// rounded. In 16 bits the steps are 257 times finer: there is no noise, and a
// fade scales the level before it is rounded.
static int bits=8;
inline void put(unsigned char* at,float y,float noise,float fade){
 if(bits==8){*at=fade*encode(y,noise);return;}
 unsigned v=(unsigned)min(65535.f,max(0.f,fade*65535.f*sqrtf(y*y/(y*y+.86f*y+.026f))+.5f));
 at[0]=v&255;at[1]=v>>8;
}
vector<unsigned char> render(int W,int f){
 Cam c(W,f);int H=c.H;
 Screen b(W,H);
 Screen bg=nebula(c);universe(b,c);if(c.dt<21.4f){filaments(b,c);thread_of_light(b,c);pollen(b,c);small_suns(b,c);}
 return_of_light(b,c);
 Vec sun=c.surf(c.bead,c.cycle);
 float spark=(4.5f+1.5f*c.a.mid+3.9f*c.a.word+2.4f*c.a.kick)*(1-ease((c.dt-21.41f)/6.f))*(1+.34f*c.heart);
 // Composite five shutter samples for the fastest moving body.
 for(int j=-2;j<=2;j++){
  Cam sub(W,f,.11f*j);
  star(b,sub.surf(sub.bead,sub.cycle),spark*.2f,H/720.f,warm,3.35f);
 }
 vector<Screen> blur;
 for(int i=0;i<7;i++){
   auto &a=i?blur.back():b;if(a.h<5)break;
   blur.push_back(a.shrink());blur.back().blur();
 }
 for(int i=(int)blur.size()-1;i>0;i--){
  auto& x=blur[i-1];auto &y=blur[i];
  for(int j=0;j<x.h;j++)for(int k=0;k<x.w;k++)x.at(k,j)+=y.sample((k-.5f)*.5f,(j-.5f)*.5f)*.934f;
 }
 vector<unsigned char> dest(W*H*3*(bits/8));RNG rnd{1323};
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  
  RGB p=b.at(i,j);
  if(i>0 && i+1<W && j>0 && j+1<H)
   p=p*.652f+(b.at(i-1,j)+b.at(i+1,j)+b.at(i,j-1)+b.at(i,j+1))*.087f;
  RGB glow=blur[0].sample((i-.5f)*.5f,(j-.5f)*.5f);
  p=(p*.86f+glow*.134f)*c.expose + bg.sample(i/3.f,j/3.f);

  float dx=(i-sun.x)/H,dy=(j-sun.y)/H;
  float streak=expf(-fabsf(dx)*10.f-fabsf(dy)*560.f)+.18f*expf(-fabsf(dx)*6.f-fabsf(dy)*150.f);
  p+=RGB{1,.51f,.16f}*(streak*(.074f+.065f*c.a.mid+.32f*c.heart)*(1-ease((c.dt-21.4f)/5.5f)));
  const int wide=bits/8;
  int idx=3*wide*(j*W+i);
  float noise=rnd.sym()*.81f;
  put(&dest[idx],p.r,noise,c.fade);put(&dest[idx+wide],p.g,noise,c.fade);put(&dest[idx+2*wide],p.b,noise,c.fade);
 }
 return dest;
}
