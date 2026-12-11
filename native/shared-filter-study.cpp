#include "part-synth.hpp"
#include "../outputs/shared-filter/part-synth.hpp"
#include <chrono>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <memory>
#include <vector>
#include <stdexcept>
using Audio=std::vector<float>;
void require(bool ok){if(!ok)throw std::runtime_error("fixture failure");}
template<class Engine,class P,class Kind,class Lane>
auto setup(int rate,int block,int mode,Audio& audio){
 auto engine=std::make_unique<Engine>();
 require(engine->prepare(rate));
 auto layout=engine->layout();
 for(int p=0;p<4;p++)layout[p]={2,0,127,p};
 require(engine->configure(layout));
 auto set=[ptr=engine.get()](int p,P id,double x){require(ptr->parameter(p,id,x));};
 for(int p=0;p<4;p++){
  set(p,P::Volume,.025);set(p,P::Drive,4);set(p,P::VoiceDrive,2);
  set(p,P::Cutoff,650+450*p);set(p,P::Q,1.2+.2*p);set(p,P::ModernEnabled,mode==1?1:p%2);
  set(p,P::ModernBandwidth,.5+.6*p);set(p,P::KeyTrack,.5);set(p,P::FilterEnvelope,.8);
  set(p,P::NoiseLevel,.02);set(p,P::StereoSpread,.7);
  for(auto id:{P::CutoffLfo,P::Lfo2Cutoff,P::Lfo3Cutoff,P::Lfo4Cutoff})set(p,id,.15);
  Lane lane;lane.enabled=true;lane.points={-63,-32,0,32,63,32,0,-32};
  engine->setMotionLane(p,lane,137.3,0);
  for(int n:{48+5*p,52+5*p})engine->dispatch({0,Kind::NoteOn,n,.8,p});
 }
 using Clock=std::chrono::steady_clock;
 require(engine->activeVoices()==8);
 return [engine=std::move(engine),set,block,mode,&audio](int i){
  if(mode&&i%17==0)for(int p=0;p<4;p++){
   double t=.5+.5*std::sin(.19*i+p);
   set(p,P::Q,.5+7.5*t);set(p,P::ModernBandwidth,.25+3.75*t);
   set(p,P::ExtendedLowPass,(i/17)%2);set(p,P::ModernProfile,t);
   set(p,P::Cutoff,(i/17)%2?18000:30);
   if(mode==2){set(p,P::FilterFamily,(i/17+p)%4);set(p,P::ModernEnabled,(i/51+p)%2);}
  }
  float* left=audio.data()+2*i*block;
  auto start=Clock::now();
  require(engine->render(left,block,nullptr,0,left+block));
  return std::chrono::duration<double>(Clock::now()-start).count();
 };
}
int main(){
 auto a=setup<memorylab::PartSynth,memorylab::Param,memorylab::EventKind,memorylab::MotionLane>;
 auto b=setup<shared::PartSynth,shared::Param,shared::EventKind,shared::MotionLane>;
 std::cout<<"rate,block,mode,repeat,baseline_ns,shared_ns,saving_percent\n";
 for(int rate:{44100,48000,96000,192000})for(int mode:{0,1,2}){
  int block=mode==2?127:128;
  Audio x(2*(rate/4/block)*block),y(x.size());
  for(int r=0;r<(rate==96000?8:2);r++){
   auto base=a(rate,block,mode,x);
   auto test=b(rate,block,mode,y);
   double u=0,v=0;
   int blocks=int(x.size()/2)/block,warm=blocks/5;
   for(int i=0;i<blocks;i++){
    double t1,t2;
    if((r+i/4)%2){t2=test(i);t1=base(i);}
    else{t1=base(i);t2=test(i);}
    if(i>=warm){u+=t1;v+=t2;}
   }
   u*=1e9/((blocks-warm)*block);
   v*=1e9/((blocks-warm)*block);
   require(!std::memcmp(x.data(),y.data(),x.size()*sizeof(float)));
   require(std::all_of(x.begin(),x.end(),[](float s){return std::isfinite(s);}));
   require(*std::max_element(x.begin(),x.end())>1e-6);
   std::cout<<rate<<','<<block<<','<<mode<<','<<r<<','<<u<<','<<v<<','<<(1-v/u)*100<<std::endl;
  }
 }
}
