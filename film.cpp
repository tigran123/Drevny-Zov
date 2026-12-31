// Древний зов — colour cut. Time in seconds from Master 2.
// 60 frames/s unless ZOV_FPS sets another rate. The frames go to the standard
// output as rgb24, or as rgb48le with ZOV_BITS=16.
// The last scene is the "Seven turns" study.
#include "light.hpp"
#include <cstring>
constexpr float PI=TAU*.5f;
inline float sm(float t,float a,float b){return ease((t-a)/(b-a));}
inline float pulse(float t,float a,float b,float c,float d){return sm(t,a,b)*(1-sm(t,c,d));}
inline float cube(float x){return x*x*x;}
inline float quart(float x){return sq(sq(x));}
inline float fastbell(float x){return 1.f/sq(1+.59f*x*x);}
inline float ga(float x){return 1.f/(1.f+x*x);}
inline float sr(float x){return .5f+.5f*sinf(x);}
inline RGB mul(RGB a,RGB b){return {a.r*b.r,a.g*b.g,a.b*b.b};}
const RGB marine{.014f,.071f,.55f},sky{.027f,.39f,.94f},mint{.018f,.72f,.72f},lilac{.32f,.095f,.7f},rose{1,.13f,.12f},ambra{1,.45f,.078f},silk{1,.8f,.42f},pearl{.65f,.84f,1},veil{.1f,.12f,.32f};
struct V {
 float x=0,y=0,z=0;
 V operator*(float x0)const{return{x*x0,y*x0,z*x0};}
 V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 float norm()const{return sqrtf(x*x+y*y+z*z);}
 V unit()const{return (*this)*(1/(norm()+1e-15f));}
 V cross(V v)const{return{y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
};
struct Twist {
 float c,s;
 Twist(float a):c(cosf(a)),s(sinf(a)){}
 V rx(V v)const{return {v.x,c*v.y-s*v.z,s*v.y+c*v.z};}
 V ry(V v)const{return {v.x*c+v.z*s,v.y,v.z*c-v.x*s};}
 V rz(V v)const{return {c*v.x-s*v.y,c*v.y+s*v.x,v.z};}
};
struct View {
 Twist yaw,pitch,roll;
 float scale,depth,x0,y0;
 View(float y,float p,float r,float size,float perspective=.23f,float x=0,float z=0):
 yaw(y),pitch(p),roll(r),scale(size),depth(perspective),x0(x),y0(z){}
 V project(V v)const {
  V q=roll.rz(pitch.rx(yaw.ry(v)));
  float k=scale/max(.22f,1-depth*q.z);
  return {q.x*k+x0,q.y*k+y0,q.z};
 }
 // How many times larger a thing is at this depth than at the centre.
 float near(float z)const{return 1/max(.22f,1-depth*z);}
};
// Cubic interpolation of a fixed lattice. The lattice moves with the flow.
float texture[512][512];
void initNoise(){RNG g{713};for(auto &row:texture)for(auto &x:row)x=g.sym();}
inline float tex(float u,float v){
 u+=2048.f;v+=2048.f;
 int x=int(u),y=int(v);
 float k=u-x,l=v-y;
 k=k*k*(3-2*k); l=l*l*(3-2*l);
 auto &a=texture[y&511],&b=texture[(y+1)&511];
 return mix(mix(a[x&511],a[(x+1)&511],k),mix(b[x&511],b[(x+1)&511],k),l);
}
inline float mist(float x,float y){
 float a=tex(x,y),b=tex(1.74f*x-1.17f*y+8,1.17f*x+1.74f*y);
 float c=tex(1.84f*x-4.12f*y,4.12f*x+1.84f*y);
 return .58f*a+.29f*b+.13f*c;
}
// Additive emission in an optically thin medium. A MIP stack stores density
// kernels at increasing scales projected onto the image plane.
// The surfaces are clouds of samples. Their lattices were chosen at 720 lines,
// so K samples replace one along each parameter in a taller frame. Lines and
// dust stay on the original lattice, and K=1 gives the original picture.
static int fineness=0;
// The shutter is open for this part of the time between two frames, centred
// on the time of the frame. At 0 a frame shows a single instant. At 60
// frames/s nothing travels far enough between frames for it to show.
static float shutter=0;
// The net of curvature lines on the surface of «Имя» has this many times its
// usual number of lines. At 0 there is no net.
static float netting=1;
// This share of the light of the bright sheets in the fog of a sphere goes to
// thin membranes drawn at full size. At 0 there are none.
static float membrane=.7f;
// This share of the light that the silk of a ribbon has in the sharpest of its
// screens goes to fibres drawn along it at full size. At 0 there are none.
static float fibre=.5f;
// This share of the light that the near walls of the tunnel have in the
// sharpest of their screens goes to grains set in the walls. At 0 there are
// none.
static float grit=.35f;
inline uint32_t mingle(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
// Distance sizes the dust of every scene and the rings of the tunnel this
// strongly. At 0 a grain and a ring are as large near as far.
static float deep=1;
// The page of formulae has this many times its usual light. At 0 there is no
// page. page.pgm holds it, white on black, as page.py typesets it.
static float leaf=1;
static vector<unsigned char> sheet;
static int sheetW=0,sheetH=0;
bool loadPage(){
 FILE* file=fopen("page.pgm","rb");
 if(!file)return false;
 int w=0,h=0,top=0;
 bool ok=fscanf(file,"P5 %d %d %d",&w,&h,&top)==3&&top==255&&w>=16&&h>=16&&w<=16384&&h<=16384;
 if(ok){
  fgetc(file);
  sheet.resize(size_t(w)*h);
  ok=fread(sheet.data(),1,sheet.size(),file)==sheet.size();
  sheetW=w;sheetH=h;
 }
 fclose(file);
 return ok;
}
struct Frame {
 int W,H;float t,U;Control a; Tint tint;
 Screen full,mid,low,fog,haze;
 float fade=1;
 int K=1;float fill=1;
 // Dust at the middle distance of a scene has this part of its former size.
 float small=1;
 Frame(int w,int f):W(w),H(w*9/16),t((f+.5f)/fps),U(H/720.f),a(ctrl[f]),tint(palette[f]),full(W,H),mid(W/2,H/2),low(W/4,H/4),fog(W/8,H/8),haze(W/16,H/16){
  K=fineness?fineness:max(1,(int)ceilf(U-.001f));
  fill=1.f/(K*K);
  small=powf(.6f,deep);
 }
 // Dust, lines, suns and stars are drawn sharp at full size. With an open
 // shutter they are taped instead and drawn by sweep(). mark() opens a group.
 enum {MARK,DUST,LINE,SUN,STAR};
 struct Stroke{int kind,id;float x=0,y=0,x1=0,y1=0,s=0,r=0;RGB c;};
 vector<Stroke>* tape=nullptr;
 void mark(int id){if(tape)tape->push_back({MARK,id});}
 void sun(float x,float y,float power,float rad,RGB col){
  if(tape){tape->push_back({SUN,0,x,y,0,0,power,rad,col});return;}
  if(power<=.0001f)return;
  float X=x*H+W*.5f,Y=(.5f-y)*H,r=rad*U;
  star(full,{X,Y,0},power,U,col,rad);
  float width=H*.22f;
  for(int j=max(0,int(Y)-int(8*r));j<min(H,int(Y+8*r+1));j++){
   float shaft=(.21f*ga((j-Y)*2/r)+.012f*ga((j-Y)*.42f/r))*power;
   for(int i=max(0,int(X-3*width));i<min(W,int(X+3*width));i++){
    full.at(i,j)+=col*(shaft*fastbell((i-X)/(.38f*width)));
   }
  }
 }
 // Dust and the rings of the tunnel have their size in space, so they are
 // larger near than far. A thing is `m` times larger where it is than at the
 // middle distance of its scene. Most scenes have little perspective, and `p`
 // is the power that makes it tell. This gives the size to draw the thing at,
 // as a multiple of its size at the middle distance. 0 stands for no sizing.
 float sized(float m,float p)const{return deep>0?min(8.f,powf(m,p*deep)):0;}
 // `g` is what sized() gives. A grain at the middle distance has `small` of
 // its former size, and a far one is a dot .8 pixel in radius unless it was
 // smaller still, so a tall frame shows the dust as sharp sparks. A grain keeps
 // its light until the middle distance, and nearer it has g times the light.
 void dust(float x,float y,float e,RGB c,float s=.5f,float g=0){
  float X=x*H+W*.5f,Y=(.5f-y)*H,r=s*U;
  if(g>0){
   if(g>1)e*=g;
   g*=small;
   r=g>1?r*g:max(r*g,min(r,.8f));
  }
  if(tape){tape->push_back({DUST,0,X,Y,0,0,r,0,c*(e*U*U)});return;}
  if(r<.65f)full.point(X,Y,c*(e*U*U));
  else full.spot(X,Y,r,c*(e*U*U));
 }
 // The n samples of a line `w` pixels wide, each with the light c. Across the
 // line the light falls off as (1-(d/a)^2)^2, whose variance is a^2/7. A row of
 // points has 1/6, and it is the line of one pixel.
 void broad(float x,float y,float dx,float dy,float l,int n,RGB c,float w){
  float a=sqrtf((w*w-1)*(7/6.f));
  int m=min(19,max(1,(int)ceilf(a/.7f)-1));
  float d=a/(m+1),nx=-dy/l*d,ny=dx/l*d,sum=0;
  float weight[39];
  for(int k=-m;k<=m;k++)sum+=weight[k+m]=sq(1-sq(k/float(m+1)));
  for(int k=-m;k<=m;k++){
   RGB e=c*(weight[k+m]/sum);
   float ox=x+k*nx,oy=y+k*ny;
   for(int i=0;i<n;i++){float h=(i+.5f)/n;full.point(ox+h*dx,oy+h*dy,e);}
  }
 }
 // `g` is the width of the line in 2160ths of the height of the frame, where
 // it is more than one. A line is never thinner than a pixel. One that is g
 // times as wide has g times the light, so a wide line is as bright across
 // its width as the hairline of a 3840x2160 frame.
 void line(V a,V b,RGB c,float radius=1,float g=0){
  float x=W*.5f+a.x*H,y=H*(.5f-a.y),dx=(b.x-a.x)*H,dy=(a.y-b.y)*H;
  float w=1;
  if(g>1){c=c*g;w=max(1.f,g*U*(1/3.f));}
  if(tape){tape->push_back({LINE,0,x,y,x+dx,y+dy,w,0,c*(radius*U)});return;}
  float l=sqrtf(dx*dx+dy*dy);
  if(l<.001f||l>H*.2f)return;
  int n=int(1.32f*l)+1;
  c=c*(radius*U*l/n);
  if(w>1){broad(x,y,dx,dy,l,n,c,w);return;}
  for(int i=0;i<n;i++){float h=(i+.5f)/n;full.point(x+h*dx,y+h*dy,c);}
 }
 void flare(float X,float Y,float gain,RGB tone,float rad){
  if(tape){tape->push_back({STAR,0,X,Y,0,0,gain,rad,tone});return;}
  star(full,{X,Y,0},gain,U,tone,rad);
 }
 // One taped stroke between its positions at the two instants. It moves in a
 // straight line and leaves its light evenly along the way. w is its share.
 void stroke(const Stroke& a,const Stroke& b,float w){
  const float far=H*.2f;
  switch(a.kind){
  case DUST:{
   auto grain=[&](float x,float y,RGB e){if(a.s<.65f)full.point(x,y,e);else full.spot(x,y,a.s,e);};
   float dx=b.x-a.x,dy=b.y-a.y,l=sqrtf(dx*dx+dy*dy);
   // A jump is not a motion.
   if(l>far){grain(a.x,a.y,a.c*(.5f*w));grain(b.x,b.y,b.c*(.5f*w));break;}
   // Grains closer together than their own size merge into a streak.
   int n=1+int(a.s<.65f?1.32f*l:l/(.6f*a.s));
   RGB e=(a.c+b.c)*(.5f*w/n);
   for(int i=0;i<n;i++){float h=(i+.5f)/n;grain(a.x+h*dx,a.y+h*dy,e);}
   break;}
  case LINE:{
   // c is the light per pixel of length, as in line().
   auto segment=[&](float x,float y,float x1,float y1,RGB c,float w){
    float dx=x1-x,dy=y1-y,l=sqrtf(dx*dx+dy*dy);
    if(l<.001f||l>far)return false;
    int n=int(1.32f*l)+1;
    c=c*(l/n);
    if(w>1){broad(x,y,dx,dy,l,n,c,w);return true;}
    for(int i=0;i<n;i++){float h=(i+.5f)/n;full.point(x+h*dx,y+h*dy,c);}
    return true;
   };
   float travel=sqrtf(max(sq(b.x-a.x)+sq(b.y-a.y),sq(b.x1-a.x1)+sq(b.y1-a.y1)));
   if(travel>far){
    segment(a.x,a.y,a.x1,a.y1,a.c*(.5f*w),a.s);
    segment(b.x,b.y,b.x1,b.y1,b.c*(.5f*w),b.s);
    break;
   }
   int m=1+int(1.32f*travel);
   for(int k=0;k<m;k++){
    float h=(k+.5f)/m;
    segment(mix(a.x,b.x,h),mix(a.y,b.y,h),mix(a.x1,b.x1,h),mix(a.y1,b.y1,h),mix(a.c,b.c,h)*(w/m),mix(a.s,b.s,h));
   }
   break;}
  case SUN:{
   vector<Stroke>* keep=tape;tape=nullptr;
   sun(.5f*(a.x+b.x),.5f*(a.y+b.y),.5f*(a.s+b.s)*w,.5f*(a.r+b.r),(a.c+b.c)*.5f);
   tape=keep;
   break;}
  case STAR:
   star(full,{.5f*(a.x+b.x),.5f*(a.y+b.y),0},.5f*(a.s+b.s)*w,U,(a.c+b.c)*.5f,.5f*(a.r+b.r));
   break;
  }
 }
 // Strokes are matched by their order within a group. A group that is on one
 // tape only, or differs in size, is drawn unswept, half at each instant.
 void sweep(vector<Stroke>& A,vector<Stroke>& B){
  struct Group{int id;size_t from,to;bool used;};
  auto groups=[](vector<Stroke>& T){
   vector<Group> g;
   for(size_t i=0;i<T.size();i++)if(T[i].kind==MARK){
    if(!g.empty())g.back().to=i;
    g.push_back({T[i].id,i+1,T.size(),false});
   }
   return g;
  };
  auto first=groups(A),second=groups(B);
  for(auto& p:first){
   Group* q=nullptr;
   for(auto& c:second)if(!c.used&&c.id==p.id){q=&c;break;}
   if(q)q->used=true;
   size_t n=p.to-p.from;
   bool pair=q&&q->to-q->from==n;
   for(size_t k=0;pair&&k<n;k++)pair=A[p.from+k].kind==B[q->from+k].kind;
   if(pair)for(size_t k=0;k<n;k++)stroke(A[p.from+k],B[q->from+k],1);
   else{
    for(size_t k=p.from;k<p.to;k++)stroke(A[k],A[k],.5f);
    if(q)for(size_t k=q->from;k<q->to;k++)stroke(B[k],B[k],.5f);
   }
  }
  for(auto& q:second)if(!q.used)for(size_t k=q.from;k<q.to;k++)stroke(B[k],B[k],.5f);
 }
 // The scene is drawn at the instants the shutter opens and closes. Surfaces
 // are smooth over the distance they travel in between, and each instant gives
 // half of their light. They alone fill the reduced screens. What is sharp is
 // taped at both instants and swept from the one position to the other.
 void expose(){
  float centre=t,half=.5f*shutter/fps;
  vector<Stroke> open,close;
  open.reserve(1<<20);close.reserve(1<<20);
  t=centre-half;tape=&open;composite();
  t=centre+half;tape=&close;composite();
  t=centre;tape=nullptr;
  for(Screen* s:{&mid,&low,&fog,&haze})for(auto& p:s->pix)p=p*.5f;
  sweep(open,close);
  fade=sm(t,0,1.55f);
 }
 void space(float v=1){
  RNG g{813526};
  // Sparse 3D star field, slow rotation, moving camera.
  Twist axis(.063f*sinf(t*.045f)+.009f*t);
  for(int i=0;i<5750;i++){
   float angle=TAU*g.num(),z=g.num(),r=sqrtf(g.num())*1.41f;
   float mag=g.num(),gl=g.num(),phase=g.num()*TAU;
   V p=axis.rz({r*cosf(angle),r*sinf(angle),z});
   float k=.74f+.38f*z;
   float x=p.x*k+.19f*sinf(t*.047f)*z,y=p.y*k+.074f*cosf(t*.035f)*z;
   RGB tone=mix(ice,silk,gl);
   float bright=(.015f+.12f*quart(mag)+1.27f*powf(mag,55))*(.64f+.31f*sinf(phase+t*(.25f+z))+.32f*a.metal)*v;
   dust(x,y,bright,tone,.25f+.44f*mag*z);
   if(mag>.986f)flare(W*.5f+x*H,H*(.5f-y),bright*.154f,tone,.68f+.46f*z);
  }
 }
 // «Мириады миров»: twenty times as many stars again, in the same slowly turning
 // space. Each is a dot .8 pixel in radius whatever the frame size, so a
 // taller frame resolves more of them. The number of stars brighter than a
 // given light is inversely proportional to it, so every octave of brightness
 // holds the same light. They come out on the line itself, 00:44-00:57, the
 // brighter ones first, and stay.
 void myriads(){
  if(myriad<=0||t<44)return;
  RNG g{90217};
  Twist axis(.063f*sinf(t*.045f)+.009f*t);
  int n=int(115000*myriad);
  for(int i=0;i<n;i++){
   float angle=TAU*g.num(),z=sq(g.num()),r=sqrtf(g.num())*1.41f;
   float u=g.num(),gl=g.num(),phase=g.num()*TAU,late=g.num();
   V p=axis.rz({r*cosf(angle),r*sinf(angle),z});
   float k=.74f+.38f*z;
   float x=p.x*k+.19f*sinf(t*.047f)*z,y=p.y*k+.074f*cosf(t*.035f)*z;
   // From .003 to .04. The faintest of the stars in space() give .005.
   float light=.003f/mix(.075f,1.f,u);
   float rise=44+9*(.7f*u+.3f*late);
   float bright=light*(.64f+.31f*sinf(phase+t*(.25f+z))+.32f*a.metal)*sm(t,rise,rise+2.5f);
   dust(x,y,bright,mix(ice,silk,gl),.8f/U);
  }
 }
 // A page of formulae and flat plots of what the film goes on to show: the
 // knots of the ribbons, the gyroid, «Имя» and the seven turns. It is light on
 // the dark sky, as chalk on a blackboard, and everything else shines through
 // it. It hangs at a slant low on the right, a little way off. From the start
 // it turns about its own long axis and recedes in a straight line, slowly
 // while there is time to read it and then faster and faster, until at 00:28 it
 // is a point and is gone. A sheet has the same brightness at any distance, and
 // it dims as it turns its edge to us.
 void page(){
  const float T=28;
  if(leaf<=0||sheet.empty()||t>=T)return;
  float tau=t/T;
  // One over its distance.
  float near=powf(1-cube(tau),1.5f);
  // Half its width, in frame heights.
  float size=.42f*near;
  if(2*size*H<2)return;
  // It makes for this point of the frame.
  const V vanish{.56f,-.33f,0};
  float cx=vanish.x+(.38f-vanish.x)*near,cy=vanish.y+(-.17f-vanish.y)*near;
  // It passes edge-on at 00:24 and shows its back for the last seconds.
  Twist pitch((-14+34*tau+150*quart(tau))*(TAU/360)),yaw(-.34f+.25f*tau),roll(.13f+.30f*sq(tau));
  V e1=roll.rz(yaw.ry({1,0,0})),e2=roll.rz(yaw.ry(pitch.rx({0,1,0})));
  float facing=fabsf(e1.x*e2.y-e1.y*e2.x);
  const float d=.32f,aspect=.5625f;
  // With an open shutter each of the two instants gives half.
  float light=.14f*leaf*sm(t,1,5)*facing*(tape?.5f:1.f);
  const RGB chalk{.82f,.91f,1.f};
  // The sheet itself, between the lines.
  const float veil=.0135f*255;
  // The point of the page under a pixel, in cells of the sheet.
  auto locate=[&](float X,float Y,float& u,float& v){
   float sx=((X-.5f*W)/H-cx)/size,sy=(.5f-Y/H-cy)/size;
   float a00=e1.x+sx*d*e1.z,a01=e2.x+sx*d*e2.z,a10=e1.y+sy*d*e1.z,a11=e2.y+sy*d*e2.z;
   float det=a00*a11-a01*a10;
   if(fabsf(det)<1e-6f)return false;
   float p=(sx*a11-sy*a01)/det,q=(sy*a00-sx*a10)/det;
   if(1-d*(p*e1.z+q*e2.z)<.3f)return false;
   u=(p+1)*.5f*sheetW-.5f;v=(aspect-q)*(sheetH/(2*aspect))-.5f;
   return true;
  };
  float x0=1e9f,x1=-1e9f,y0=1e9f,y1=-1e9f;
  for(int k=0;k<4;k++){
   float p=k&1?1:-1,q=k&2?aspect:-aspect;
   V P=e1*p+e2*q;
   float s=size/max(.3f,1-d*P.z);
   float X=.5f*W+H*(cx+P.x*s),Y=H*(.5f-cy-P.y*s);
   x0=min(x0,X);x1=max(x1,X);y0=min(y0,Y);y1=max(y1,Y);
  }
  int i0=max(0,(int)floorf(x0)-1),i1=min(W-2,(int)ceilf(x1)+1),j0=max(0,(int)floorf(y0)-1),j1=min(H-2,(int)ceilf(y1)+1);
  for(int J=j0;J<=j1;J++)for(int I=i0;I<=i1;I++){
   float u,v,ua,va,ub,vb;
   if(!locate(I,J,u,v)||!locate(I+1,J,ua,va)||!locate(I,J+1,ub,vb))continue;
   ua-=u;va-=v;ub-=u;vb-=v;
   // The mean of the sheet over what the pixel covers of it.
   int nx=min(64,max(1,(int)ceilf(hypotf(ua,va)))),ny=min(64,max(1,(int)ceilf(hypotf(ub,vb))));
   float sum=0;
   for(int b=0;b<ny;b++)for(int a=0;a<nx;a++){
    float fx=(a+.5f)/nx-.5f,fy=(b+.5f)/ny-.5f;
    float uu=u+fx*ua+fy*ub,vv=v+fx*va+fy*vb;
    if(uu<0||vv<0||uu>=sheetW-1||vv>=sheetH-1)continue;
    int iu=int(uu),iv=int(vv);
    const unsigned char* r=&sheet[size_t(iv)*sheetW+iu];
    sum+=mix(mix(float(r[0]),float(r[1]),uu-iu),mix(float(r[sheetW]),float(r[sheetW+1]),uu-iu),vv-iv)+veil;
   }
   if(sum>0)full.at(I,J)+=chalk*(light*sum/(255*nx*ny));
  }
 }
 // A slowly drifting volume: integrate a height-localized Gaussian mixture
 // along depth. On collapse its centre surface becomes optically prominent.
 void sea(float time,float gain){
  float q=time;
  const RGB blue=tint.cool(marine,.56f),aquaLight=tint.cool(mint,.55f),goldLight=tint.warm(silk,.65f);
  float focus=sm(q,28.6,42.3),ember=sm(q,29,34.9);
  float swell=pulse(q,1,12,14,22),night=pulse(q,15,21,24,33);
  float crest=sm(q,40,57),angle=.015f+.21f*sinf(q*.089f);
  float peak=1+.32f*a.midSlow+.18f*a.kick;
  // Twice the original 280 slices: steep folds showed them as stripes.
  int w=mid.w,h=mid.h,N=560*K;
  float tr=q*.113f,p=cosf(tr),dr=.14f*q;
  float gx=.35f*cosf(q*.115f+.8f),gy=.034f*sinf(q*.36f)+.036f;
  float gold=.065f+.065f*swell+.85f*ember;
  float fogLevel=.57f+.52f*night-.37f*focus;
  float front=1;
  float h0=.064f*sinf(q*.235f)-.008f;
  for(int i=0;i<w;i++){
   float u=(i+.5f-w*.5f)/h;
   float edge=1-.58f*u*u;
   float skyward=.08f*sinf(u*4+q*.15f)+angle*u+h0;
   for(int j=0;j<N;j++){
    float v=(j+.5f)/N,z=v*2-1;
    float x=u*(1+.43f*z)+.07f*sinf(tr);
    float flow=x*1.7f+z*1.38f-dr*.47f;
    float w0=mist(2*x+1.8f*z+tr*.47f,2.8f*z-tr*.42f);
    float w1=mist(5.f*x-1.47f*z+.62f*w0-dr,3.5f*z+tr*.37f);
    float w2=tex(14*x+6*w0+z*3+dr,11*z+1.5f*w1-tr);
    float fil=tex(28*x+19*z+2*w1-2*dr,16*z+5*w0+.52f*dr);
    float wav=sinf(4*x+z*3.3f+tr+.68f*sinf(2*x-3*z+tr))*(.135f+.057f*swell);
    float wav2=.083f*sinf(5.1f*x-5.7f*z-1.39f*tr+1.6f*sinf(3*x+2.9f*z+tr*.5f));
    float warp=.155f*w0+.085f*w1+.021f*w2+.010f*fil;
    float y=skyward+.21f*z+(.80f+.43f*focus)*(wav+wav2)
      +(.97f-.94f*focus)*warp+.024f*focus*sinf(26*x+z*9+tr*3+4*w0);
    float hm=1-z*z;
    float grain=.52f+.38f*w0+.23f*w1+.16f*w2+.092f*fil;
    float structure=.07f+2.9f*sq(grain)+.88f*quart(w1);
    float lamp=fastbell((u-gx)*3.7f)*fastbell((z+.22f)*2.1f);
    float body=sr(2.46f*flow+2.6f*p+.81f*w0);
    RGB cold=mix(blue,aquaLight,sq(body)*(.77f+.22f*w1));
    cold=mix(cold,lilac,.58f*sq(sr(6*x+2*z+tr+.75f*w1))*(1-body));
    float fire=sat(gold*(lamp*1.7f+.42f*sq(sr(4.6f*x-2*z+tr))+.15f*sq(w1)));
    RGB rgb=mix(cold,mix(rose,goldLight,sat(grain+.1f)),fire);
    float f=gain*edge*hm*structure*peak*(.44f+.40f*lamp+.2f*sq(sinf(z*9+tr)));
    rgb=rgb*(.61f*f*(1+lamp*ember));
    float yy=h*(.5f-y);
    auto pen=[&](Screen& m,int d,float coeff){
     float ix=(i+.5f)/d-.5f,iy=yy/d-.5f;
     m.point(ix,iy,rgb*(coeff*h/(d*d*N)));
    };
    pen(low,2,.028f+.034f*focus);
    pen(fog,4,.123f*fogLevel);
    pen(haze,8,.24f*fogLevel);
    if(focus>.002f)pen(mid,1,.061f*focus);
   }
  }
  // Two curtains of light, co-moving with the density field.
  RNG gen{1823};
  for(int layer=0;layer<3;layer++) {
   float z0=.42f*sinf(q*.105f+2.1f*layer);
   for(int k=0;k<112;k++){
    float rz=gen.gau()*.12f,gl=gen.num(),seed=gen.num(),fl=gen.num()*TAU;
    float z=z0+rz*(1.16f-.84f*focus);
    // In the smoke the dust is as soft as it was. It grows sharp, and takes
    // its size from its distance, as the light gathers.
    float size=focus>0?sized(1+.43f*z,3*focus):0,soft=focus>0?.5f*powf(small,focus-1):.5f;
    V prev;
    for(int i=0;i<=320;i++){
     float u=(i-160)*.00565f;
     float x=u*(1+.43f*z)+.07f*sinf(tr);
     float skyward=.08f*sinf(u*4+q*.15f)+angle*u+h0;
     float wav=sinf(4*x+z*3.3f+tr+.68f*sinf(2*x-3*z+tr))*(.135f+.057f*swell);
     float wav2=.083f*sinf(5.1f*x-5.7f*z-1.39f*tr+1.6f*sinf(3*x+2.9f*z+tr*.5f));
     float y=skyward+.21f*z+(.80f+.43f*focus)*(wav+wav2)+.025f*sinf(12*x+z*6+tr*2);
     float ed=sq(sr(x*4+layer*2+2*tr));
     float lit=sm(q,1,14)*(.055f+.10f*swell+.035f*night+.84f*focus);
     float powr=gain*(.17f+.83f*ed)*(.018f+.55f*quart(gl)*quart(gl))*(lit+.1f*a.word)*(.43f+.57f*sr(x*6+fl+2*tr));
     float fire=fastbell((u-gx)*4)*gold;
     RGB col=mix(mix(layer==0?lilac:marine,layer==1?ice:mint,seed),mix(saffron,silk,seed),sat(fire*1.7f+.13f*ember));
     V now={u,y,0};
     if(i)line(prev,now,col*powr);
     prev=now;
     float grit=gen.num();
     float jitter=gen.sym();
     if(grit>.65f)dust(u+.012f*sinf(fl+q*.12f+i),y+jitter*.065f*(.7f+.4f*cosf(fl+.14f*q)),gain*sq(grit)*(.022f+.95f*quart(sq(sq(grit))))*sr(.53f*q+i+fl)*(.38f+.90f*a.metal)*(.34f+.54f*ed),col,soft,size);
    }
   }
  }
  sun(gx,gy, gain*(.52f+.95f*swell+.65f*a.word+2.7f*ember)*(.57f+.43f*a.mid),1.67f+1.82f*ember,mix(pearl,warm,.23f+.77f*ember));
 }
 // Photons distributed across ribbons. Local coordinates are in frame heights.
 // `sharp` is the part kept of the light in the sharpest of the three screens.
 void glow(V q,RGB c,bool wide=false,float sharp=1){
  float x=.5f*W+H*q.x,y=H*(.5f-q.y);
  mid.point(x*.5f-.25f,y*.5f-.25f,c*(.17f*sharp));
  low.point(x*.25f-.375f,y*.25f-.375f,c*.013f);
  if(wide)haze.point(x*.0625f-.46875f,y*.0625f-.46875f,c*.0014f);
 }
 // The choruses share a family T(2,n). Two turns in azimuth with
 // n turns of the meridian. The link has two components for n=2.
 void ribbon(float gain,int n){
  int J=n==2?2:1;
  float dt=t-(n==3?59.f:(n==2?156.f:281.4f));
  float open=sm(dt,-4.7,4.2),phase=dt*.136f;
  float intro=1-open,late=sm(dt,29.f,37.4f);
  float expansion=n==3?sm(dt,37.6,46.6):0;
  float sink=n==7?sm(dt,24,31.5):0;
  float magic=(n==3?.95f:n==2?.77f:.83f);
  float sweep=sin(.177f*dt-.9f);
  float roll=.051f*dt+.27f*sinf(phase+.92f);
  float pitch=(n==2?.89f:n==3?.70f:.47f)+.53f*sweep+.19f*sinf(.26f*dt);
  pitch+=n==7?.31f*(1-sm(dt,6,21))-.32f*sm(dt,14,24):0;
  float radi=.26f+.04f*sinf(phase-.92f)+.23f*intro+.056f*late+.157f*expansion;
  if(n==7)radi=.276f+.046f*cosf(.29f*dt)+.12f*intro+.14f*sm(dt,9,15)-.171f*sm(dt,15,23)-.020f*pulse(dt,15,20,22,28);
  radi*=.961f;
  float arm=.52f+.082f*cosf(.19f*dt+.28f);
  if(n==7)arm=.39f+.14f*sm(dt,13,24);
  float phi=phase*.74f+.23f;
  View cam(.378f*sinf(.173f*dt-.92f),pitch,roll,radi,.245f,.042f*sinf(.21f*dt),.013f*cosf(.38f*dt));
  int N=(n==7?2880:2280)/J*K, M=124, MM=M*K;
  float wind=dt*.18f;
  // Keep the entrance and exit. No bass displacement, even at the edges.
  float expand=(n==3?.60f:.618f)+.47f*open;
  float width=(n==7?.223f:.291f)*expand*(1-.77f*sink);
  float rot=(n==7?.48f:.76f)*wind;
  float bead=-.24f+(n==3?.167f:n==7?.114f:.218f)*dt;
  float beat=.81f+.20f*a.mid+.105f*a.kick+.043f*a.metal;
  float amp=gain*beat*magic*(1.f+.35f*sm(dt,2,16)+.35f*late);
  // The silk resolved into fibres, the lines v=const. Each is a pixel wide
  // whatever the frame size, so a taller frame tells more of them apart. A
  // fibre lies anywhere within its own strip of the width and has the light
  // that the silk of the strip gave up, so the fibres carry the stripes and
  // the seams of the silk. A few are bright and most are faint. Along each the
  // light gathers into long streaks, which drift the way the bead goes.
  enum{FIBRES=128};
  const int NF=fibre>0?FIBRES:0;
  struct Fibre{float v,light,phase,rate;int turns;};
  for(int layer=0;layer<J;layer++){
   V prev[158+FIBRES];RNG rng{477};
   Fibre fibres[FIBRES];
   RNG lot{uint32_t(6151+97*n+layer)};
   float sum=0;
   for(int k=0;k<NF;k++){
    Fibre& th=fibres[k];
    th.v=-1+2*(k+lot.num())/NF;
    th.light=.08f+powf(lot.num(),5);sum+=th.light;
    th.phase=TAU*lot.num();th.turns=1+int(4*lot.num());
    th.rate=th.turns*(.08f+.25f*lot.num());
   }
   for(int k=0;k<NF;k++)fibres[k].light*=NF/sum;
   auto centre=[&](float u){
    float a0=u*(2/J),b0=n*u/J+phi+layer*PI;
    float R=1+arm*cosf(b0);
    return V{R*cosf(a0),R*sinf(a0),arm*sinf(b0)};
   };
   float theta=bead+layer*1.45f;
   V light=cam.project(centre(theta));
   for(int i=0;i<=N;i++){
    float u=TAU*i/N,ang=u*(2/J),b=n*u/J+phi+layer*PI;
    float ca=cosf(ang),sa=sinf(ang),cb=cosf(b),sb=sinf(b);
    float m=(1+arm*cb)*2;
    V c=centre(u);
    V T=V{-m*sa-n*arm*sb*ca,m*ca-n*arm*sb*sa,n*arm*cb}.unit();
    V B{ca*cb,sa*cb,sb},D=T.cross(B);
    float r=(.76f+.21f*sinf(ang*2+wind)+.10f*cosf(4*b-wind));
    float f=1.26f*sinf(b+rot)+.4f*sinf(ang*3-rot)-wind*.28f;
    V A=(B*cosf(f)+D*sinf(f))*(r*width);
    V F=(D*cosf(f)-B*sinf(f))*(r*width);
    float caust=fastbell(6.4f*sinf(.5f*(u-theta)));
    float energy=.51f+.67f*sr(ang*2-rot)+1.45f*caust;
    float drift=sr(ang+wind+.62f*sinf(3*ang-phi));
    RGB c0=mix(RGB{.15f,.017f,.49f},RGB{.009f,.51f,.71f},drift);
    RGB c1=mix(RGB{.63f,.035f,.038f},silk,.18f+.65f*sr(b+rot));
    // The bead and the crests pick up slightly stronger colour.
    const float saturation=.75f+.34f*caust+.16f*drift;
    c0=tint.cool(c0,saturation);
    c1=tint.warm(c1,saturation);
    float z=cam.project(c).z;
    float base=amp*energy*(.79f+.39f*z);
    float x0=.59f*sr(b-.72f*wind)+.52f*caust +.158f*sinf(ang-wind);
    float v0=.21f*sinf(2*b+phase);
    float lumi=base*(.29f+1.45f*radi)*H*H/(N*MM*J);
    for(int j=0;j<=MM+22+NF;j++){
     bool edge=j>MM,thread=j>MM+22;
     float v=thread? fibres[j-MM-23].v : edge? (j-MM-1)/10.5f-1 : 2.f*j/MM-1;
     if(edge && j==MM+22)v=.96f;
     float k=1-v*v,qv=2.8f*v+v0;
     V model=c+A*v+F*(v*v*.43f+.14f*sinf(qv*2+b*2-.76f*wind));
     V p=cam.project(model);
     float fire=sm(x0+.34f*v,-.04f,.98f);
     if(n==2)fire=layer?.74f+.25f*fire:.05f+.21f*fire;
     if(n==7)fire=.61f*fire+.33f+.16f*sm(dt,17,26);
     RGB col=mix(c0,c1,sat(fire));
     float line1=ga((v-.76f-v0)*38);
     float line2=ga((v+.71f+v0)*62);
     col=mix(col,mix(pearl,honey,fire),.23f*line1+.49f*line2+.23f*caust);
     if(!edge||thread){
      float stripe=sr(23*v+2*v0+1.6f*sinf(5*v+b));
      float density=(.119f*k+.058f+.063f*stripe+.73f*line1+.36f*line2);
      if(!thread)glow(p,col*(lumi*density),true,1-fibre);
      else{
       const Fibre& th=fibres[j-MM-23];
       // The streaks leave the light of the whole fibre as it was.
       float streak=.25f+2*sq(sr(th.turns*ang+th.phase-th.rate*dt));
       // MM/NF points of the silk to a fibre, and a point of the half-size
       // screen is worth four of the full one.
       float e=lumi*density*(4*.17f*fibre*MM/NF)*th.light*streak;
       int l=j-MM+M;
       if(i){
        // This much light whatever the length of the step on the screen, as
        // for the silk. line() takes the light of a pixel of length.
        float len=H*hypotf(p.x-prev[l].x,p.y-prev[l].y);
        line(prev[l],p,col*(e/(U*max(len,.001f))));
       }
       prev[l]=p;
      }
     }
     if(!thread&&(edge||j==MM||j==0)){
      int l=j<MM?0:j-MM+M;
      float power=(edge?.068f:.75f)*(.47f+.65f*sr(v*19+ang*4+rot))+line1*.10f;
      if(j==MM+22)power=.27f;
      if(i)line(prev[l],p,col*(base*power*(.93f+.62f*a.hi)));
      prev[l]=p;
     }
    }
    if(i%K==0)for(int d=0;d<6;d++){
      float rv=rng.gau(),rv1=rng.gau(),e=rng.num();
      V p=cam.project(c+A*rv+F*(rv1*(.51f+.22f*cosf(wind+4*rv))+rv*rv*.27f));
      float factor=(.046f+.61f*quart(e)+3*quart(quart(e)))*(.34f+.64f*a.metal)*sr(dt*.8f+7*rv);
      dust(p.x,p.y,base*factor,mix(c0,silk,sat(x0+.28f)),.52f+.39f*e,sized(cam.near(p.z),2));
    }
   }
   sun(light.x,light.y,gain*(4.62f+1.4f*a.word+1.04f*a.kick),2.76f,n==2&&layer==0?tint.cool(ice):tint.warm(warm));
  }
 }
 // The bright sheets in the fog of a sphere, drawn again at full size as thin
 // membranes. A sheet is the surface v=0 of the field marched in sphere(), and
 // the fog spreads its light over a wide band around it. Here the band is a
 // pixel and a half thick whatever the frame size, with the density
 // (1+x^2)^(-3/2), x=v/w. Between two depths v is taken as linear, which gives
 // the light of a step exactly however thin the band is, so a sheet seen
 // edge-on has a sharp rim. The fog in front dims a membrane as it dims its
 // own light.
 template<class Rot> void membranes(V o,float radius,Rot rot,float f,float shift,float offset,float shear,float bias,RGB ca,RGB cb,RGB cc,float gain){
  enum{MOST=26*9};
  const int N=26*(min(K,8)+1);
  const float sub=N/52.f,h=2.f/N,SZ=radius*H,OX=.5f*W+o.x*H,OY=H*(.5f-o.y);
  // v changes by about 1.2 f over one radius, so w is .8 pixel.
  const float w=.96f*f/SZ,iw=1/w;
  // A sheet seen face-on gives the light it has in the fog.
  const float amount=.41f*(PI/13.9f)/(2*w*sub),thin=.59f/sub;
  V d=rot({0,0,f}),e=rot({f/SZ,0,0});
  Twist ex(e.x),ey(e.y),ez(e.z);
  alignas(32) float Z[MOST+8],Cx[MOST+8],Sx[MOST+8],Cy[MOST+8],Sy[MOST+8],Cz[MOST+8],Sz[MOST+8];
  alignas(32) float A[MOST+8],Wt[MOST+8],W2[MOST+8],Cc[MOST+8],X[MOST+8],Sq[MOST+8],Q0[MOST+8],Q1[MOST+8],Q2[MOST+8],At[MOST+8];
  for(int k=0;k<=N;k++){
   float z=-1+k*h;Z[k]=z;
   Cx[k]=cosf(z*d.x);Sx[k]=sinf(z*d.x);Cy[k]=cosf(z*d.y);Sy[k]=sinf(z*d.y);Cz[k]=cosf(z*d.z);Sz[k]=sinf(z*d.z);
  }
  auto step=[](Twist& p,const Twist& v){float t=p.c*v.c-p.s*v.s;p.s=p.s*v.c+p.c*v.s;p.c=t;};
  for(int J=max(0,(int)ceilf(OY-SZ));J<=min(H-1,(int)floorf(OY+SZ));J++){
   float y=(J-OY)/SZ,half=SZ*sqrtf(max(0.f,1-y*y));
   int first=max(0,(int)ceilf(OX-half)),last=min(W-1,(int)floorf(OX+half));
   if(first>last)continue;
   V p=rot({(first-OX)/SZ,-y,0})*f;
   Twist bx(p.x+shift),by(p.y+offset),bz(p.z-.68f*shift);
   for(int I=first;I<=last;I++,step(bx,ex),step(by,ey),step(bz,ez)){
    float x=(I-OX)/SZ,r2=x*x+y*y;
    if(r2>=1)continue;
    // The part of the ray inside the sphere.
    int k0=max(0,int((1-sqrtf(1-r2))/h)),k1=N-k0;
    const float bxc=bx.c,bxs=bx.s,byc=by.c,bys=by.s,bzc=bz.c,bzs=bz.s,tone=.48f+.27f*x;
    // The field of sphere() at every depth.
    for(int k=k0;k<=k1;k++){
     float cx=bxc*Cx[k]-bxs*Sx[k],sx=bxs*Cx[k]+bxc*Sx[k];
     float cy=byc*Cy[k]-bys*Sy[k],sy=bys*Cy[k]+byc*Sy[k];
     float cz=bzc*Cz[k]-bzs*Sz[k],sz=bzs*Cz[k]+bzc*Sz[k];
     float g=sx*cy+sy*cz+sz*cx,g2=cx*sy+cy*sz+cz*sx;
     float r=r2+Z[k]*Z[k];
     float v=g+shear*(r-.55f)+bias;
     float shell=fastbell((r-.55f-.109f*g2)*6.2f);
     float soft=ga(v*3.64f),edge=ga(v*13.9f);
     float envelope=min(1.f,max(0.f,6*(1-r)));
     float weight=(.22f+.99f*shell)*envelope*(.87f+.37f*Z[k]);
     A[k]=(.006f+.068f*soft+.41f*edge)*weight;
     Wt[k]=weight;W2[k]=shell*envelope;
     Cc[k]=min(1.f,max(0.f,tone+.33f*g2-.13f*cy));
     float xi=v*iw;
     X[k]=xi;Sq[k]=sqrtf(1+xi*xi);
    }
    for(int k=k0;k<k1;k++){
     // The integral of the density over the step, divided by the step.
     float band=(1+Sq[k]*Sq[k+1]-X[k]*X[k+1])/((Sq[k]+Sq[k+1])*Sq[k]*Sq[k+1]);
     float q=band*.5f*(Wt[k]+Wt[k+1]),c=.5f*(Cc[k]+Cc[k+1]);
     Q0[k]=q-q*c;Q1[k]=q*c;
     Q2[k]=band*.5f*(W2[k]+W2[k+1]);
     At[k]=1-thin*.5f*(A[k]+A[k+1]);
    }
    // From the front to the back.
    float s0=0,s1=0,s2=0,clear=1;
    for(int k=k1-1;k>=k0;k--){
     s0+=clear*Q0[k];s1+=clear*Q1[k];s2+=clear*Q2[k];
     clear*=At[k];
    }
    full.at(I,J)+=(ca*s0+cb*s1+cc*(s2*(.37f/.41f)*.48f))*(gain*amount);
   }
  }
 }
 // A spherical window in a periodic gyroid field, integrated from the
 // back to the front of the volume. Fixed midpoints keep the silhouettes stable.
 void sphere(V o,float radius,float phi,float heat,float gain,float omega){
  if(radius<.005f||gain<.001f)return;
  float shift=phi*.72f;
  RGB ca=mix(RGB{.034f,.005f,.46f},RGB{.62f,.023f,.05f},heat);
  RGB cb=mix(RGB{.006f,.73f,.80f},RGB{1,.49f,.05f},heat);
  RGB cc=mix(ice,silk,heat);
  ca=mix(tint.cool(ca,.60f),tint.warm(ca,.60f),heat);
  cb=mix(tint.cool(cb,.65f),tint.warm(cb,.65f),heat);
  Twist pp(.61f*sinf(.81f*phi)+.27f),yy(phi*.59f),rr(.7f*phi);
  auto rot=[&](V p){return rr.rz(yy.ry(pp.rx(p)));};
  int N=52;
  float f=5.02f+.95f*cosf(phi*1.3f);
  V dr=rot({0,0,2.f*f/N});
  Twist tx(dr.x),ty(dr.y),tz(dr.z);
  float ox=.5f*mid.w+o.x*mid.h,oy=mid.h*(.5f-o.y),sz=radius*mid.h;
  float pitch=max(1.f,min(1.75f,sz*.014f));
  int R=ceilf(sz/pitch);
  float offset=1.25f*sinf(shift)+.7f*cosf(phi*.62f);
  float shear=.76f*sinf(phi*.41f);
  float ht=1+.25f*a.word+.24f*a.loSlow;
  for(int j=-R;j<=R;j++){
   float y=j*pitch/sz;
   for(int i=-R;i<=R;i++){
    float x=i*pitch/sz,r2=x*x+y*y;
    if(r2>=1)continue;
    V p=rot({x,-y,-1+1.f/N})*f;
    Twist px(p.x+shift),py(p.y+offset),pz(p.z-.68f*shift);
    float d0=0,d1=0,d2=0,e0=0,e1=0;
    for(int k=0;k<N;k++){
     float z=-1+(2*k+1.f)/N;
     float r=r2+z*z;
     if(r<1){
      float g=px.s*py.c+py.s*pz.c+pz.s*px.c;
      float g2=px.c*py.s+py.c*pz.s+pz.c*px.s;
      float v=g+shear*(r-.55f)+.23f*omega-.09f;
      float shell=fastbell((r-.55f-.109f*g2)*6.2f);
      float soft=ga(v*3.64f),edge=ga(v*13.9f);
      float envelope=sat(6*(1-r));
      float a=(.006f+.068f*soft+.41f*edge)*(.22f+.99f*shell)*envelope*(.87f+.37f*z);
      float c=sat(.48f+.33f*g2+.27f*x-.13f*py.c);
      float att=1-.59f*a;
      d0=d0*att+a*(1-c);d1=d1*att+a*c;
      d2=d2*att+.37f*edge*shell*envelope;
      // The part of the light that comes from the bright sheets alone.
      float b=.41f*edge*(.22f+.99f*shell)*envelope*(.87f+.37f*z);
      e0=e0*att+b*(1-c);e1=e1*att+b*c;
     }
     auto step=[](Twist& p,const Twist& v){float t=p.c*v.c-p.s*v.s;p.s=p.s*v.c+p.c*v.s;p.c=t;};
     step(px,tx);step(py,ty);step(pz,tz);
    }
    RGB color=ca*d0+cb*d1+cc*(d2*.48f);
    color=color*(.32f*gain*ht*pitch*pitch);
    // The membranes take their share from the sharpest of the three screens.
    RGB sheets=(ca*e0+cb*e1+cc*(d2*.48f))*(-membrane*.32f*gain*ht*pitch*pitch);
    mid.point(ox+i*pitch-.5f,oy+j*pitch-.5f,(membrane>0?color+sheets:color)*.77f);
    low.point((ox+i*pitch)*.5f-.5f,(oy+j*pitch)*.5f-.5f,color*.052f);
    haze.point((ox+i*pitch)*.125f-.5f,(oy+j*pitch)*.125f-.5f,color*.005f);
   }
  }
  // With an open shutter each of the two instants gives half, as for the fog.
  if(membrane>0)membranes(o,radius,rot,f,shift,offset,shear,.23f*omega-.09f,ca,cb,cc,.32f*gain*ht*.77f*membrane*(tape?.5f:1.f));
  // Broken rings of luminous dust orbit on a family of tilted planes.
  RNG g{3798};
  float gleam=gain*(.82f+.76f*a.hi+.3f*a.word);
  for(int k=0;k<58;k++){
    float a0=g.num(),b0=g.num(),nu=g.gau();
    View cam(.17f*cosf(phi),1.33f+.22f*sinf(phi)+nu*.06f,.7f*cosf(.61f*phi)+nu*.10f,radius,.092f,o.x,o.y);
    float r0=.97f+.41f*a0;
    float strength=.017f+.61f*quart(sq(b0));
    V prev;
    for(int j=0;j<=520;j++){
     float u=TAU*j/520;
     float r=r0+.034f*sinf(3*u+phi+nu);
     V model={r*cosf(u),r*sinf(u),.16f*sinf(2*u+phi*1.6f+4*a0)};
     V q=cam.project(model);
     float energy=gleam*sq(sr(3*u+phi*2+nu*4))*(.71f+.38f*q.z);
     RGB tone=mix(cb,pearl,.47f*b0);
     if(j)line(prev,q,tone*(strength*energy));
     prev=q;
     float mg=g.num(),w=g.gau(),w0=g.gau();
     if(mg>.53f){
       V d=cam.project(model*(1+.13f*w)+V{0,0,.21f*w0});
       dust(d.x,d.y,energy*(.062f+.90f*quart(sq(mg)))*sr(w*32+phi*4),tone,.5f,sized(cam.near(d.z),7));
     }
    }
  }
  // A rotating family of luminous trails, with emission tied to exactly
  // the field sampled above. Project model points with the inverse rotation.
  auto inv=[&](V point){
   point={rr.c*point.x+rr.s*point.y,rr.c*point.y-rr.s*point.x,point.z};
   point={yy.c*point.x-yy.s*point.z,point.y,yy.c*point.z+yy.s*point.x};
   point={point.x,pp.c*point.y+pp.s*point.z,pp.c*point.z-pp.s*point.y};
   return V{o.x+radius*point.x,o.y-radius*point.y,point.z};
  };
  for(int j=0;j<298;j++){
    float v0=g.sym(),a0=g.num(),phi0=g.num()*TAU,mag=g.num();
    float w0=.077f*g.gau(),power=(.056f+.91f*quart(sq(mag)));
    V prev;
    for(int i=0;i<=330;i++){
      float u=TAU*i/330;
      float v=v0*1.26f+.28f*cosf(2*u+.48f*phi)+.1f*sinf(4*u+3*v0+.57f*phi);
      float r=.755f+.087f*cosf(4*v+2*u-phi)+w0+.071f*sinf(3*u+1.27f*phi+v);
      float cv=r*cosf(v);
      V pt{cv*cosf(u),cv*sinf(u),r*sinf(v)};
      Twist x(f*pt.x+shift),y(f*pt.y+offset),z(f*pt.z-.68f*shift);
      float G=x.s*y.c+y.s*z.c+z.s*x.c+shear*(r*r-.55f)+.23f*omega-.09f;
      V q=inv(pt);
      float h=ga(G*6.f);
      float e=gain*(.86f+.77f*a.hi+.58f*a.metal)*(.17f+.83f*sq(sr(phi0+phi*2+3*u)))*(.66f+.50f*q.z);
      RGB col=mix(cb,cc,a0*.92f);
      if(i)line(prev,q,col*(e*power*(.093f+2.15f*h)));
      prev=q;
      float gl=g.num();
      // As if seen with the perspective of the rings.
      if(gl>.91f)dust(q.x,q.y,e*h*(.38f+5*quart(quart(sq(gl)))),mix(cc,pearl,.45f),.5f,sized(1/(1-.092f*q.z),7));
    }
  }
  sun(o.x,o.y,gain*(1+3*a.mid+4*a.word),1.84f+1.76f*radius,cc);
 }
 void twin(float gain){
  float reveal=sm(t,97,105),birth=sm(t,115,125),warmth=sm(t,126.8,134);
  float meet=sm(t,138.8,154.05),v=t-98;
  float d=(.39f+.046f*cosf(.21f*v))*sm(t,108,121)*(1-meet);
  float y=.15f*sinf(.183f*v+.92f);
  V L{-d,y*d*2.56f,0},R{d,-y*d*2.56f,0};
  float radius=(.48f-.127f*reveal-.118f*sm(t,108,120)+.026f*sinf(v*.39f)+.05f*meet)*1.004f;
  float glow=.72f+.153f*a.mid+.13f*a.kick;
  float speak=sm(t,135,140);
  float answer=sm(t,149,154);
  float p=v*.20f;
  mark(21);
  sphere(L,radius,p,.014f+.055f*warmth+.88f*answer,gain*glow*(1-.51f*answer),.5f);
  mark(22);
  sphere(R,radius*birth,p+(1-answer)*3.41f,.79f+warmth*.16f,birth*gain*glow*(1-.51f*answer),.5f);
  mark(23);
  if(birth>0 && meet<1){
   RNG seed{71348};
   // An echo travels to the other sphere, returning changed.
   float z=sm(t,128,135)-sm(t,141,146)+sm(t,149,153.7);
   for(int j=0;j<105;j++){
    float bh=seed.gau(),phi=seed.num()*TAU;
    RGB tint=mix(ice,honey,.52f+.46f*sinf(phi+p));
    V prev;
    for(int i=0;i<=320;i++){
     float u=i/320.f;
     float up=4*u*(1-u);
     float rad=(.31f+.12f*bh)*d*up;
     V q=L*(1-u)+R*u;
     q.y+=rad*sinf(up*bh+u*6+phi+p*2);
     float intensity=fastbell((z-u)*11);
     if(i)line(prev,q,tint*((.022f+.29f*intensity)*gain*birth*(1-meet)*(.63f+.58f*speak)));
     prev=q;
    }
   }
   V ball=L*(1-z)+R*z;
   sun(ball.x,ball.y,gain*birth*(1-meet)*(1+4*a.word),2.14f,warm);
  }
 }
 // The bridge. Light falls onto a plane and returns. Ripples expand
 // radially in the plane, the viewing angle lifts as the music rises.
 void vigil(float gain){
  float s=t-197, dawn=sm(s,12,20),hush=pulse(s,-.5,2.6,11,14);
  float rise=sm(s,16.8,23.5),widen=sm(s,10,19);
  float hit=fastbell((s-5.8f)/.51f)+1.39f*fastbell((s-14)/.67f);
  float alpha=.15f+.045f*sinf(s*.35f)+rise*.585f;
  float Y=-.104f+.11f*rise;
  float height=.142f*(1-sm(s,-1,5.8))+.068f*sm(s,5.8,10.5)-.068f*sm(s,10.5,14)+.16f*dawn-.056f*rise;
  float amp=gain*(.51f+.7f*(1-hush)+.82f*dawn)*(.78f+.37f*a.mid+.21f*a.kick);
  View cam(0,alpha,.035f*sinf(s*.18f),1,.39f,0,Y);
  RNG g{68991};
  const RGB glint=tint.warm(honey,.55f),pool=tint.cool(mint,.5f);
  auto ripple=[&](float r){
   float h=0;
   for(float k:{-1.f,5.8f,14.f}){
    float u=(s-k-r*6.1f);
    h+=(k>10?.031f:.018f)*cosf(7*u)*fastbell(u*1.12f)*sm(s-k,0,.55);
   }
   return h;
  };
  // Every K-th ring is one of the original 280 and carries a line and dust.
  int N=280,P=620*K;
  float zprev=0;
  RNG scatter{40213};
  for(int j=1;j<=N;j++){
   float z1=g.num();
   if(j==1)zprev=z1;
   for(int sub=1;sub<=K;sub++){
    bool ring=sub==K;
    float r=1.46f*((j-1)*K+sub)/(N*K);
    float z0=ring?z1:mix(zprev,z1,sub/float(K));
    float wave=ripple(r);
    float excite=abs(wave)*30;
    V prev;
    for(int i=0;i<=P;i++){
     float theta=TAU*i/P;
     float x=r*cosf(theta),z=r*sinf(theta);
     float curl=sr(s*.34f+4*x+2*cosf(3*theta+.42f*s)+r*16);
     float y=wave+.023f*curl*r+.018f*sinf(4*x+5*z+.57f*s)*r;
     V q=cam.project({x,y,z});
     float fl=fastbell(x*7/(.62f+r));
     float intensity=amp*1.36f*sq(1-r*.684f)*(.17f+excite+.78f*sq(curl))*(.12f+.88f*z0);
     RGB tone=mix(mix(marine,pool,.68f*curl),mix(saffron,glint,r*.58f),sat(fl*(.53f+.51f*dawn)+.29f*dawn));
     float e=intensity*(.23f+.85f*fl+.62f*excite);
     if(ring){
      if(i)line(prev,q,tone*(e*(.17f+.39f*quart(z0))));
      prev=q;
     }
     glow(q,tone*(intensity*(.063f+.33f*fl)*U*U*fill),true);
     if(ring&&i%K==0){
      float m=g.num();
      // A grain lies anywhere in its cell, not at the node: nodes line up as spokes.
      if(m>.89f){
       float ta=theta+scatter.sym()*.5f*TAU/620,ra=r+scatter.sym()*.5f*1.46f/N;
       float xa=ra*cosf(ta),za=ra*sinf(ta);
       float ca=sr(s*.34f+4*xa+2*cosf(3*ta+.42f*s)+ra*16);
       V d=cam.project({xa,ripple(ra)+.023f*ca*ra+.018f*sinf(4*xa+5*za+.57f*s)*ra,za});
       dust(d.x,d.y,e*sr(4*theta+10*r+s*.74f)*5,tone,.5f,sized(cam.near(d.z),1));
      }
     }
    }
   }
   zprev=z1;
  }
  // Low drifting luminous mist just beyond the plane.
  for(int j=0;j<low.h;j++)for(int i=0;i<low.w;i++){
   float u=(i-.5f*low.w)/low.h,v=.5f-(j+.5f)/low.h-Y;
   float n=mist(4*u-.12f*s,9*v+.09f*s);
   float fog=fastbell((v-.061f-.046f*n+.024f*sinf(6*u+s*.27f))*12.3f);
   float light=ga(5.3f*u);
   RGB col=mix(marine,ambra,(.11f+.83f*dawn)*light);
   low.at(i,j)+=col*(amp*(.09f+.21f*light)*fog*(.61f+.48f*n)*(.97f-u*u));
  }
  // Trails drawn down to the mirror plane.
  for(int j=0;j<57;j++){
   float b=g.num(),p=g.num()*TAU,k=g.num();
   V prev;
   for(int i=0;i<=310;i++){
    float u=i/310.f,ang=TAU*u+.32f*s+p;
    float r=(.019f+.15f*dawn)*u*b*(1+.25f*cosf(3*ang));
    V q{r*cosf(ang),Y+height+u*(.62f+.1f*b),r*sinf(ang)};
    RGB col=mix(ice,honey,k);
    float shine=amp*.19f*quart(k)*sq(1-u)*(.36f+.64f*sr(11*u+p-s*1.3f));
    if(i)line(prev,q,col*shine);
    // The trails fall at the middle distance.
    if(g.num()<.095f)dust(q.x,q.y,shine*9,col,.5f,sized(1,1));
    prev=q;
   }
  }
  sun(0,Y+height,gain*(1.5f+1.8f*a.mid+2.3f*a.word+4*hit+9*dawn),1.5f+1.24f*(1-hush)+2.51f*dawn,warm);
 }
 // A tunnel of folded sheets. Radius projects as 1/z. A helical wave
 // propagates on the walls while the observer advances through the tube.
 void ascent(float gain){
  float dt=t-219.36f;
  float rise=sm(dt,-4,4),high=sm(dt,11.2,22),land=sm(dt,24.5,33);
  float turn=.056f*dt+.37f*sinf(.29f*dt),speed=.622f*dt+.76f*sinf(.24f*dt);
  float yaw=.19f*sinf(dt*.28f)*rise,pitch=.11f*sinf(dt*.34f)*rise;
  float amp=gain*(.81f+.36f*a.loSlow+.17f*a.kick+.08f*a.word);
  float grav=.245f+.49f*high+.17f*land;
  RGB pink=tint.cool(lilac,.68f),deep=tint.cool(mint,.65f),sunny=tint.warm(silk,.72f);
  float originX=yaw*(1-sm(dt,27,33)),originY=pitch*(1-sm(dt,27,33));
  float radius=.89f-.29f*(1-rise)+.11f*cosf(dt*.35f)+.35f*land;
  RNG gen{45679};
  float rr=dt*.21f;
  auto project=[&](float level,float angle,float shape,float v){
    float depth=level-speed;
    float Z=max(depth,.63f);
    float spiral=angle+turn+.35f*level;
    float fold=cosf(7*angle+.81f*rr+.37f*level);
    float r=radius*(1+.118f*fold+.082f*cosf(3*spiral+.51f*level+rr))*(1+.14f*shape);
    float r0=r/Z;
    float ox=yaw+(.59f*sinf(.47f*level)-.52f*sinf(.47f*speed))/Z;
    float oy=pitch+.36f*(cosf(.39f*level)-cosf(.39f*speed))/Z;
    float xx=spiral+.16f*shape+.104f*v+.08f*sinf(3*angle+level*.59f);
    return V{r0*cosf(xx)+ox,r0*sinf(xx)+oy,depth};
  };
  // The colour of the wall at a point, and the light of its seven stripes.
  auto tone=[&](float level,float depth,float u,float theta,float v,RGB& col,float& stripe){
    float p=sr(3*theta+.79f*level+turn);
    float fire=sat(grav-.32f+.39f*sin(theta*2+u*.13f)+.37f*v+depth*.065f);
    col=mix(mix(pink,deep,p),mix(saffron,sunny,.41f+.54f*p),fire);
    stripe=.14f+1.38f*quart(sr(7*theta+level*.37f+rr*.81f));
  };
  // The grains take their light from the walls no farther than this, and all
  // of their share no farther than `close`. Beyond, they would lie closer
  // together than the pixels of a 3840x2160 frame.
  const float close=3,far=5.5f;
  // The walls are one continuous sheet. Rings are spaced by their distance
  // on the screen, which falls as the square of the depth, so no lattice
  // stands still while the tunnel flows through it. The original 534 rings lay
  // at depth=.69+f(5.3+8.8f), and `was` rescales the light to that density.
  const float grain=3.f/H;
  V prev[120];
  int ring=0;
  for(float from=.69f;from<14.79f;ring++){
   float step=min(grain*sq(max(from,1.f))/(1.5f+.3f*from),.045f);
   float depth=from+.5f*step;
   from+=step;
   float was=533*step/sqrtf(28.09f+35.2f*(depth-.69f));
   float level=speed+depth;
   float u=TAU*level*.83f;
   float e=(.11f+.67f*sq(sr(u))+.42f*ga(4.1f*cosf(u)))*sm(depth,.69f,1.52f)*(1-sm(depth,9,14.6));
   float b=.41f*cosf(u);
   float lum=amp*e*(.46f+.30f*depth)/(1+.43f*depth*depth);
   int M=min(1440*K,int(TAU*1.5f/(depth*grain))+1);
   float energy=lum*U*U*(.92f+11.4f*fastbell((depth-2.26f)*.47f))*was*360/M;
   float offset=ring*.618034f;
   offset-=floorf(offset);
   auto wall=[&](float theta,V& q,RGB& col,float& stripe,bool cull){
    float v=sinf(7*theta-.44f*level+rr);
    q=project(level,theta,b+.42f*v,v);
    if(cull&&(fabsf(q.x)>.9f||fabsf(q.y)>.51f))return false;
    tone(level,depth,u,theta,v,col,stripe);
    return true;
   };
   V q;RGB col;float stripe;
   float sharp=1-grit*(1-sm(depth,close,far));
   for(int i=0;i<M;i++)
    if(wall(TAU*(i+offset)/M,q,col,stripe,true))glow(q,col*(energy*stripe*.75f),true,sharp);
   // Every third of the original 360 meridians carries a line.
   for(int i=0;i<120;i++){
    wall(TAU*i/120,q,col,stripe,false);
    if(ring)line(prev[i],q,col*(stripe*lum*.62f));
    prev[i]=q;
   }
  }
  // «От глины до высших сфер». The near walls are set with grains, which have
  // the light that the sheet around each gave up. A grain is a dot .8 pixel in
  // radius whatever the frame size, and it is fixed in the wall, so it flies
  // past with the wall. Low in the tunnel the grains lie anywhere: clay. As
  // the levels rise they leave their places one by one for the nearest of the
  // 240 original meridians that carry no line, and string out along it. At
  // the top all 360 meridians are lines of light, 120 drawn and 240 of grains.
  // Along the tunnel a grain stays where chance put it, so nothing repeats at
  // the pace of the frames.
  if(grit>0){
   const int COLS=1440;
   const float ROW=1/96.f;
   for(int row=(int)ceilf((speed+.69f)/ROW-.5f);(row+.5f)*ROW-speed<far;row++){
    float level=(row+.5f)*ROW,depth=level-speed;
    float u=TAU*level*.83f;
    float e=(.11f+.67f*sq(sr(u))+.42f*ga(4.1f*cosf(u)))*sm(depth,.69f,1.52f)*(1-sm(depth,9,14.6));
    float b=.41f*cosf(u);
    float lum=amp*e*(.46f+.30f*depth)/(1+.43f*depth*depth);
    // The light of the sheet over one cell, as the rings above lay it. A point
    // of the half-size screen is worth four of the full one.
    float cell=lum*(.92f+11.4f*fastbell((depth-2.26f)*.47f))*533/sqrtf(28.09f+35.2f*(depth-.69f))*360*ROW/COLS;
    float share=4*.17f*.75f*grit*(1-sm(depth,close,far))*cell;
    float order=sm(level,2,17);
    // One group to a row, so that a row entering leaves the others paired.
    mark(5000+(row&2047));
    for(int k=0;k<COLS;k++){
     RNG lot{mingle(uint32_t(row)*0x9E3779B1U^(uint32_t(k)*0x85EBCA6BU+0x165667B1U))|1};
     float home=TAU*(k+lot.num())/COLS,along=(row+lot.num())*ROW;
     float weight=(.1f+quart(lot.num()))*(1/.3f),joins=.75f*lot.num();
     // The nearest meridian of the 360 that is not one of the 120 with a line.
     float m=home*(360/TAU);
     int rail=(int)lroundf(m);
     if(rail%3==0)rail+=m>rail?1:-1;
     float theta=home+(rail*(TAU/360)-home)*sm(order,joins,joins+.25f);
     float v=sinf(7*theta-.44f*along+rr);
     V q=project(along,theta,b+.42f*v,v);
     // With an open shutter every grain is taped, so that the pairs hold.
     if(!tape&&(fabsf(q.x)>.9f||fabsf(q.y)>.51f))continue;
     RGB col;float stripe;
     tone(along,along-speed,u,home,sinf(7*home-.44f*along+rr),col,stripe);
     dust(q.x,q.y,share*stripe*weight,col,.8f/U);
    }
   }
  }
  // Material rings and dust are fixed in space. The camera moves past them.
  // A ring is a 2160th of the height of the frame thick at this depth, and as
  // many times thicker as it is nearer. The dust has its middle size there.
  const float middle=2.5f;
  for(int j=-6;j<=40;j++){
   float level=(j+.25f)/.83f,depth=level-speed;
   mark(400+j);
   if(depth<.62f||depth>=15.f)continue;
   RNG g{(uint32_t)(55438+j*239)};
   float strength=1.42f*amp*sm(depth,.62f,1.15f)*(1-sm(depth,8,15));
   for(int k=0;k<8;k++){
    float w=g.sym(),hot=g.num(),bias=g.sym()*.46f;
    V last;
    for(int i=0;i<=680;i++){
     float theta=TAU*i/680;
     float v=sinf(7*theta-.44f*level+rr);
     V q=project(level+bias*.24f,theta,bias+.42f*v,v+.26f*w);
     float tone=sr(3*theta+level+turn);
     RGB col=mix(mix(ice,lilac,tone),honey,sat(.32f*hot+grav-.34f+.47f*v));
     float e=strength*(.16f+sq(sr(7*theta+level*.37f+rr*.81f)))*(.18f+.73f*hot)*(.45f+.72f*a.hi);
     if(i)line(last,q,col*(e*.42f),1,sized(middle/max(q.z,.63f),1));
     last=q;
     float rn=g.num(),mag=g.num();
     if(rn>.43f){
      V dot=project(level+rn-.59f,theta,bias+mag-.36f,v);
      dust(dot.x,dot.y,e*mag*mag*(.87f+1.62f*a.metal),col,.5f,sized(middle/max(dot.z,.63f),1));
     }
    }
   }
  }
  mark(41);
  sun(originX,originY,gain*(5+3*a.word+1.7f*a.kick+7*land),2.4f+land*3,warm);
 }
 // A branched minimal immersion, in the associated family of
 // F=(w^2-w^12/6, -i(w^2+w^12/6), 4w^7/7), X=Re(exp(i eta) F).
 // Under w -> exp(2 pi i / 7) w, X+iY rotates by 4 pi / 7.
 void blossom(float gain){
  float s=t-261.23f;
  float start=sm(s,-11,-4.5),bloom=sm(s,-2.1,2.6),hymn=sm(s,7.4,12.2);
  float sunlit=.34f+.34f*start+.32f*a.midSlow;
  float amp=gain*(.68f+.26f*a.mid+.16f*a.kick+.1f*a.word);
  float spark=fastbell((s-.88f)*1.7f)+.73f*fastbell((s-10.74f)*1.38f);
  float eta=.163f*s+.41f*sinf(.32f*s);
  float rad=.69f+.21f*start+.224f*bloom+.02f*hymn+.0016f+.009f*sinf(.82f*s);
  float tilt=1.284f-.26f*start-.39f*bloom-.49f*hymn+.19f*sinf(s*.47f);
  float sc=.186f+.048f*start+.019f*sinf(.38f*s+.65f)*bloom-.029f*hymn;
  float xp=.19f*sinf(.28f*(t-219.36f))*(1-sm(t-219.36f,27,33));
  float yp=.11f*sinf(.34f*(t-219.36f))*(1-sm(t-219.36f,27,33));
  View view(.183f*cosf(s*.23f),tilt,s*.083f+.68f,sc,.205f,xp,yp);
  float sunStrength=gain*(3.1f+3.2f*a.word+1.4f*a.hi+6*spark);
  sun(xp,yp,sunStrength,2.43f+3.4f*bloom+2.21f*spark,warm);
  int N=1872*K,M=214,MM=M*K;
  float inc=.19f*s;
  float lamp=amp*(.22f+.19f*start+.66f*bloom)*(1+.18f*spark);
  V prev[216];
  RNG g{2316};
  for(int i=0;i<=N;i++){
    float u=TAU*i/N;
    float C2=cosf(2*u+eta),S2=sinf(2*u+eta);
    float C12=cosf(12*u+eta),S12=sinf(12*u+eta);
    float C7=cosf(7*u+eta);
    float sheen=sr(14*u+2*eta+inc);
    float base=sr(7*u+eta-.66f*inc);
    RGB cold=mix(marine,mint,.27f+.58f*base);
    RGB hot=tint.warm(mix(RGB{1,.054f,.012f},warm,.09f+.87f*sheen),.74f);
    cold=tint.cool(cold,.69f);
    for(int j=0;j<=MM;j++){
     float k=j/(float)MM;
     float r=rad*(1-sq(1-k)*.88f-.12f*(1-k));
     float r2=r*r,r6=cube(r2),r12=sq(r6)/6;
     V x={r2*C2-r12*C12,r2*S2+r12*S12,(4.f/7)*r6*r*C7};
     V q=view.project(x);
     float crest=ga((r-1.02f)*54);
     float flame=sat(sunlit-.86f*r+.50f*base-.25f*sheen+.23f*hymn);
     float bands=sr(59*r+4*sheen+inc*2);
     RGB c=mix(cold,hot,flame);
     c=mix(c,pearl,.27f*crest+.07f*sheen);
     float power=lamp*(.68f+.51f*sheen+.63f*base)*(.82f+.34f*q.z)*(.5f+.53f*r);
     if(j%K==0){
      int l=j/K;
      if(i){
       // The net stands in for the faint circles and has their light.
       float weight=(l==M?1.f:(l%11==0?.32f:.032f));
       if(l==M||l%11==0||netting<=0)line(prev[l],q,c*(weight*power*(.72f+.75f*bands)));
      }
      prev[l]=q;
     }
     float density=power*(.09f+.25f*crest+.075f*bands+.12f*sheen);
     glow(q,c*(density*U*U*fill),true);
     if(i%K==0&&j%(12*K)==0){
      V seed=V{g.gau(),g.gau(),g.gau()};
      V pt=view.project(x+seed*(.051f+.045f*base));
      float e=g.num();
      dust(pt.x,pt.y,power*(.04f+1.64f*quart(sq(e)))*sr(s+e*42+u+1.5f*k)*(.71f+a.metal),mix(c,silk,.4f),.5f,sized(view.near(pt.z),3));
     }
    }
  }
  if(netting<=0)return;
  // The surface's own lines of curvature. Put zeta = exp(i eta/2) w^(7/2). The
  // second fundamental form is a real multiple of Re(d zeta^2), so the lines
  // are Re zeta = const and Im zeta = const: a square grid in the zeta-plane,
  // brought back through the seven branches of w = (exp(-i eta/2) zeta)^(2/7).
  // zeta is a conformal coordinate, so the cells are curvilinear squares. As
  // eta runs, the grid turns at half its rate and the net slides over the
  // surface. Lines a tenth apart in zeta are bold, with `fine` cells between.
  // at() gives the point of the surface at w = r exp(iu) and the light of a
  // line there, as in the loop above.
  auto at=[&](float r,float u,RGB& c){
   float sheen=sr(14*u+2*eta+inc),base=sr(7*u+eta-.66f*inc);
   RGB cold=tint.cool(mix(marine,mint,.27f+.58f*base),.69f);
   RGB hot=tint.warm(mix(RGB{1,.054f,.012f},warm,.09f+.87f*sheen),.74f);
   float r2=r*r,r6=cube(r2),r12=sq(r6)/6;
   V q=view.project({r2*cosf(2*u+eta)-r12*cosf(12*u+eta),r2*sinf(2*u+eta)+r12*sinf(12*u+eta),(4.f/7)*r6*r*cosf(7*u+eta)});
   float crest=ga((r-1.02f)*54),flame=sat(sunlit-.86f*r+.50f*base-.25f*sheen+.23f*hymn);
   float bands=sr(59*r+4*sheen+inc*2);
   c=mix(mix(cold,hot,flame),pearl,.27f*crest+.07f*sheen);
   c=c*(lamp*(.68f+.51f*sheen+.63f*base)*(.82f+.34f*q.z)*(.5f+.53f*r)*(.72f+.75f*bands));
   return q;
  };
  const int fine=max(1,int(8*netting+.5f));
  // The disc |w| <= rad is |zeta| <= R, and R stays below 1.66.
  const float step=.1f/fine,R=powf(rad,3.5f),most=1.66f,h=.008f;
  // The thin lines share one amount of light, however many they are.
  const float bold=fine>1?.07f:.196f,thin=.126f/max(1,fine-1);
  for(int family=0;family<2;family++)for(int k=0;k*step<R;k++){
   float b=k*step,T=sqrtf(R*R-b*b);
   // A line comes in at the rim from nothing.
   float weight=(k%fine?thin:bold)*sat((R-b)/step);
   int n=k?2*(int(sqrtf(most*most-b*b)/h)+1):600;
   // One group to a line, so that a new line leaves the others paired.
   mark(1000+2*k+family);
   for(int m=0;m<7;m++){
    V prev{};RGB pc{};
    for(int j=0;j<=n;j++){
     float r,u;
     if(k){
      // zeta = b + i tau, or i times that in the second family.
      float tau=T*(2.f*j/n-1);
      r=powf(b*b+tau*tau,1.f/7);
      u=(2.f/7)*(atan2f(tau,b)+family*(TAU/4)-.5f*eta+TAU*m);
     }else{
      // The lines through the centre are rays.
      r=rad*sqrtf(j/(float)n);
      u=(2.f/7)*((family+1)*(TAU/4)-.5f*eta+TAU*m);
     }
     RGB c;V q=at(r,u,c);
     if(j)line(prev,q,(pc+c)*(.5f*weight));
     prev=q;pc=c;
    }
   }
  }
 }
 void composite(){
  mark(1);space();
  mark(10);myriads();
  page();
  mark(2);if(t<62)sea(t,1-sm(t,54,62));
  mark(3);if(t>=54 && t<107)ribbon(pulse(t,54,59.7,97.6,107),3);
  mark(4);if(t>97 && t<157)twin(pulse(t,97,104,153.5,157));
  mark(5);if(t>154 && t<200)ribbon(pulse(t,154,156.4,194,200),2);
  mark(6);if(t>194 && t<223)vigil(pulse(t,194,198,217.4,223));
  mark(7);if(t>216 && t<253)ascent(pulse(t,216,222,246,253));
  mark(8);if(t>246 && t<283)blossom(pulse(t,246,252,276,283));
  mark(9);if(t>276 && t<313)ribbon(pulse(t,276,282,310.35,312.65),7);
  fade=sm(t,0,1.55f);
 }
 // Linear HDR compositing with a seven-level bloom pyramid.
 void lift(Screen &dst,Screen& src,float k){
   for(int j=0;j<dst.h;j++)for(int i=0;i<dst.w;i++)dst.at(i,j)+=src.sample(i*.5f-.25f,j*.5f-.25f)*k;
 }
 vector<unsigned char> output(){
  haze.blur();haze.blur();fog.blur();fog.blur();low.blur();mid.blur();
  lift(fog,haze,1);lift(low,fog,1);lift(mid,low,1);
  Screen e=full.shrink();
  for(int k=0;k<mid.w*mid.h;k++) e.pix[k]+=mid.pix[k];
  vector<Screen> blur;blur.reserve(7);blur.emplace_back(move(e));blur[0].blur();
  for(int i=1;i<7 && blur.back().h>=5;i++){blur.emplace_back(blur.back().shrink());blur.back().blur();}
  for(int i=blur.size()-1;i>0;i--)lift(blur[i-1],blur[i],.88f);
  for(int k=0;k<mid.w*mid.h;k++)mid.pix[k]+=blur[0].pix[k]*.138f;
  const int wide=bits/8;
  vector<unsigned char> dst(W*H*3*wide);
  RNG rnd{169};
  for(int j=0;j<H;j++)for(int i=0;i<W;i++){
    float u=(i-W*.5f)/H,v=(j-H*.5f)/H;
    RGB p=full.at(i,j);
    if(i>0 && i+1<W && j>0 && j+1<H)p=p*.672f+(full.at(i-1,j)+full.at(i+1,j)+full.at(i,j-1)+full.at(i,j+1))*.082f;
    RGB col=p+mid.sample(i*.5f-.25f,j*.5f-.25f)+RGB{.0022f,.0038f,.010f};
    col=col*max(.27f,1-.76f*sq(sq(u)+sq(v)));
    int k=(j*W+i)*3*wide;float d=.83f*rnd.sym();
    put(&dst[k],col.r,d,fade);put(&dst[k+wide],col.g,d,fade);put(&dst[k+2*wide],col.b,d,fade);
  }
  return dst;
 }
};
vector<unsigned char> film(int w,int f){
 // The finale fades in from 05:10 and stands alone from 05:13.
 if(f>=313*fps)return render(w,f);
 Frame b(w,f);
 if(shutter>0)b.expose();else b.composite();
 auto rgb=b.output();
 if(f>=310*fps){
  auto thread=render(w,f);
  float s=sm(b.t,310.23,313.f);
  if(bits==8)for(size_t i=0;i<rgb.size();i++) rgb[i]=mix(float(rgb[i]),float(thread[i]),s)+.5f;
  else for(size_t i=0;i<rgb.size();i+=2){
   unsigned v=mix(float(rgb[i]|rgb[i+1]<<8),float(thread[i]|thread[i+1]<<8),s)+.5f;
   rgb[i]=v&255;rgb[i+1]=v>>8;
  }
 }
 return rgb;
}
int main(int argc,char** argv){
 if(argc<4)return 1;
 initNoise(); FILE *file=fopen("music.dat","r"); if(!file)return 2;
 for(auto& a:music)if(fscanf(file,"%f%f%f%f%f%f%f%f%f",&a.bass,&a.mid,&a.hi,&a.loSlow,&a.midSlow,&a.hiSlow,&a.kick,&a.word,&a.metal)!=9)return 3;
 fclose(file);
 float tintStrength=1.f;
 auto number=[](const char* name,double top,float& value){
  const char* setting=getenv(name);
  if(!setting)return true;
  char *end=nullptr;
  double v=strtod(setting,&end);
  // The finite check must survive compilation using -ffast-math.
  uint64_t bits=0;
  static_assert(sizeof(v)==sizeof(bits),"Expected an IEEE binary64 double");
  memcpy(&bits,&v,sizeof(bits));
  if(end==setting||*end||((bits>>52)&2047)==2047||v<0||v>top){
   fprintf(stderr,"%s must be a number in [0, %g]\n",name,top);
   return false;
  }
  value=float(v);
  return true;
 };
 if(!number("ZOV_TINT",1.4,tintStrength)||!number("ZOV_SHUTTER",1,shutter)||!number("ZOV_STARS",4,myriad)||!number("ZOV_NET",4,netting)||!number("ZOV_MEMBRANES",1,membrane)||!number("ZOV_FIBRES",1,fibre)||!number("ZOV_PAGE",4,leaf)||!number("ZOV_GRAINS",1,grit)||!number("ZOV_DEPTH",2,deep))return 6;
 if(leaf>0&&!loadPage()){
  fprintf(stderr,"page.pgm is missing or is not an 8-bit PGM. python3 page.py makes it, ZOV_PAGE=0 does without it\n");
  return 7;
 }
 if(const char* setting=getenv("ZOV_FINE")){
  char *end=nullptr;
  long v=strtol(setting,&end,10);
  if(end==setting||*end||v<1||v>8){
   fprintf(stderr,"ZOV_FINE must be a whole number from 1 to 8\n");
   return 6;
  }
  fineness=int(v);
 }
 // Scene and lyric times are in seconds, so the rate moves nothing in the film.
 if(const char* setting=getenv("ZOV_FPS")){
  char *end=nullptr;
  long v=strtol(setting,&end,10);
  if(end==setting||*end||v<1||v>240){
   fprintf(stderr,"ZOV_FPS must be a whole number from 1 to 240\n");
   return 6;
  }
  fps=int(v);
 }
 if(const char* setting=getenv("ZOV_BITS")){
  if(strcmp(setting,"8")&&strcmp(setting,"16")){
   fprintf(stderr,"ZOV_BITS must be 8 or 16\n");
   return 6;
  }
  bits=atoi(setting);
 }
 prepareMusic(tintStrength);
 // First and end frame are counted at the chosen rate.
 int w=atoi(argv[1]),start=atoi(argv[2]),end=atoi(argv[3]),threads=argc>=5?atoi(argv[4]):6;
 if(w%32 || w<320 || start<0||end>SECONDS*fps||start>=end||threads<1)return 4;
 double t=omp_get_wtime();
 #pragma omp parallel for ordered schedule(dynamic,1) num_threads(threads)
 for(int f=start;f<end;f++){
  auto rgb=film(w,f);
  #pragma omp ordered
  {
   if(fwrite(rgb.data(),1,rgb.size(),stdout)!=rgb.size())exit(5);
   if((f-start)%fps==0)fprintf(stderr,"%d (%.2fs) - %.2f fps\n",f,f/double(fps),(f-start+1)/(omp_get_wtime()-t));
  }
 }
 return 0;
}
