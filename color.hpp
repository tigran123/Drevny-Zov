#pragma once
// All lengths, positions and camera controls follow the score's time line.
// Spectral contrast tints the lights, preserving their linear Rec.709 Y.
// The slower signal supplies only the intensity of the light sources.
struct Tint {
 float amber=0, violet=0, teal=0;
 static RGB shift(RGB c,RGB tint,float strength){
  const auto y=[](RGB p){return .2126f*p.r+.7152f*p.g+.0722f*p.b;};
  RGB v={c.r*(1+strength*tint.r),c.g*(1+strength*tint.g),c.b*(1+strength*tint.b)};
  return v*(y(c)/max(y(v),1.e-10f));
 }
 RGB cool(RGB c,float w=1)const{
  return shift(c,{-.26f*teal+.52f*violet,.35f*teal-.20f*violet,-.21f*teal+.18f*violet},w);
 }
 RGB warm(RGB c,float w=1)const{
  return shift(c,{.28f*amber+.10f*violet,-.11f*amber-.035f*violet,-.42f*amber+.36f*violet},w);
 }
};
static vector<Tint> palette;
static void prepareMusic(float amount=1.0f){
 // A symmetric, offline filter avoids envelope delay and clip-boundary jumps.
 // It is evaluated at the time of a frame, which lies `frac` of a row past
 // row k. At 24 frames/s the frames sit on the rows and frac is zero.
 auto blur=[](int k,float frac,float sigma){
   Control v{}; float den=0;
   int h=ceilf(4*24*sigma);
   for(int i=-h;i<=h+(frac>0);i++){
     auto c=music[clamp(k+i,0,ROWS-1)];
     float w=expf(-.5f*sq((i-frac)/(24*sigma)));
     v.bass+=w*c.bass; v.mid+=w*c.mid; v.hi+=w*c.hi;
     v.loSlow+=w*c.loSlow; v.midSlow+=w*c.midSlow; v.hiSlow+=w*c.hiSlow;
     v.kick+=w*c.kick; v.word+=w*c.word; v.metal+=w*c.metal;
     den+=w;
   }
   return Control{v.bass/den,v.mid/den,v.hi/den,v.loSlow/den,v.midSlow/den,
                  v.hiSlow/den,v.kick/den,v.word/den,v.metal/den};
 };
 int frames=SECONDS*fps;
 ctrl.resize(frames);palette.resize(frames);
 for(int f=0;f<frames;f++){
   // The row position (f+.5)*24/fps-.5, split exactly into whole and fraction.
   int n=24*(2*f+1)-fps,d=2*fps;
   int k=n>=0?n/d:-((d-1-n)/d);
   float frac=float(n-k*d)/d;
   const Control p=blur(k,frac,.092f),b=blur(k,frac,.92f);
   palette[f]={
     amount*tanhf(3.60f*(p.kick-b.kick)+1.47f*(p.bass-b.bass)),
     amount*tanhf(2.45f*(p.mid-b.mid)+1.51f*(p.word-b.word)),
     amount*tanhf(3.60f*(p.metal-b.metal)+2.15f*(p.hi-b.hi))
   };
   ctrl[f]=blur(k,frac,.315f);
 }
}
