#define MEMORYLAB_DRIVE_PROBE 1
#include "voice.hpp"
#include <chrono>
#include <fstream>
#include <memory>
#include <vector>
using namespace memorylab;

// 33-tap Blackman half-band FIR. Even phase is a pure delay.
// The odd phase uses eight symmetric pairs with unity DC gain.
struct HalfBand {
 std::array<double,16> x{},odd{},even{};
 std::array<double,8> h{};
 int i=0;
 HalfBand(){
  double sum=0;
  for(int j=0;j<8;++j){
   double d=2*j-15;
   h[j]=std::sin(pi*d/2)/d*(.42+.5*std::cos(pi*d/16)+.08*std::cos(pi*d/8));
   sum+=2*h[j];
  }
  for(double& a:h)a/=sum;
 }
 double interpolate(const std::array<double,16>& z,int k){
  double y=0;
  for(int j=0;j<8;++j)y+=h[j]*(z[(k+16-j)&15]+z[(k+j+1)&15]);
  return y;
 }
 template<class F> double tick(double a,F process){
  x[i]=a;
  even[i]=process(x[(i+8)&15]);
  const double result=.5*(even[(i+8)&15]+interpolate(odd,(i+15)&15));
  odd[i]=process(interpolate(x,i));
  i=(i+1)&15;
  return result;
 }
};
HalfBand outer,inner;
double twice(double x,double g){
 return outer.tick(x,[g](double a){return std::clamp(a*g,-1.,1.);});
}
double four(double x,double g){
 return outer.tick(x,[g](double a){
  return inner.tick(a,[g](double b){return std::clamp(b*g,-1.,1.);});
 });
}
int main(int argc,char** argv){
 if(argc!=2)return 1;
 std::ofstream out(argv[1],std::ios::binary);
 for(int sr:{44100,48000,96000})for(int modern:{0,1})for(int note:{69,93,105})for(int db:{12,24}){
  std::vector<float> audio(sr);
  for(int pass=0;pass<5;++pass)for(int j=0;j<3;++j){
   int mode=(j+pass)%3;
   outer=HalfBand{};inner=HalfBand{};
   auto s=std::make_unique<Synth>();
   if(!s->prepare(sr))return 2;
   s->driveProbe=mode==0?nullptr:mode==1?twice:four;
   auto set=[&](Param id,double v){s->dispatch({0,EventKind::Parameter,0,v,0,id});};
   set(Param::Drive,0);set(Param::VoiceDrive,db);set(Param::PulseLevel,0);
   set(Param::Detune,0);set(Param::AmpSustain,1);set(Param::Cutoff,10000);
   set(Param::Q,.9);set(Param::ModernEnabled,modern);set(Param::ModernProfile,1);
   s->primeParameters();s->dispatch({0,EventKind::NoteOn,note,1});
   if(!s->render(audio.data(),sr))return 3;
   auto start=std::chrono::steady_clock::now();
   if(!s->render(audio.data(),sr))return 4;
   double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
   out.write(reinterpret_cast<const char*>(&seconds),sizeof(seconds));
   if(!pass)out.write(reinterpret_cast<const char*>(audio.data()),sr*sizeof(float));
  }
 }
 return out?0:5;
}
