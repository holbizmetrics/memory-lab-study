#pragma once
#include "arpeggiator.hpp"
#include "part-allocator.hpp"

namespace memorylab {
// One atomic word per part. The clock itself belongs to the audio thread.
struct PartArp {
 enum Mode { Global, Independent, Off };
 int mode=Global,rate=2,order=0,octaves=1,gate=50;
 constexpr int encode()const{
  return mode | rate<<2 | order<<5 | octaves<<7 | gate<<9;
 }
 static PartArp decode(int word){
  return {word&3,(word>>2)&7,(word>>5)&3,(word>>7)&3,(word>>9)&127};
 }
 static bool valid(int word){
  if(word<0||word>65535)return false;
  const auto s=decode(word);
  return s.mode<=Off&&s.rate<=5&&s.order<=2&&s.octaves>=1&&s.gate>=5&&s.gate<=95;
 }
};

// A shared sequence keeps the original output-zone routing. Local sequences
// filter held keys first so another zone's notes never consume a step.
class PartArps {
 std::array<Arpeggiator,5> clocks{};
 std::array<PartArp,5> settings{};
 std::array<ArpPattern,5> patterns{};
 std::array<unsigned,5> targets{};
 unsigned direct=15;
 bool globalOn=false;
 template<class SynthType>auto emitter(SynthType& synth,int i){
  return [this,&synth,i](EventKind kind,int note,double velocity,int channel){
   synth.dispatch({0,kind,note,velocity,channel},targets[i],i!=0);
  };
 }
 // Each clock subdivides only the current span. The innermost call renders
 // every sample once. Depth is bounded by the five clocks, even at high BPM.
 template<class SynthType,class Audio>
 void span(int i,int start,int frames,double sr,double bpm,SynthType& synth,Audio& audio){
  while(i<5&&!targets[i])++i;
  if(i==5){audio(start,frames);return;}
  const auto& s=settings[i];
  clocks[i].render(frames,sr,bpm,s.rate,s.order,s.octaves,s.gate*.01,emitter(synth,i),
   [&](int offset,int length){span(i+1,start+offset,length,sr,bpm,synth,audio);},patterns[i],i);
 }
public:
 void reset(){for(auto& clock:clocks)clock.reset();}
 int position(int index)const{return clocks[index].position();}
 template<class SynthType>
 void configure(SynthType& synth,bool enabled,PartArp shared,const std::array<PartArp,4>& local,const ArpPatterns& rhythms={}){
  const unsigned oldShared=targets[0];
  settings[0]=shared;
  targets.fill(0);direct=0;
  for(int p=0;p<4;++p){
   const auto mode=local[p].mode;
   const unsigned bit=1u<<p;
   if(mode!=settings[p+1].mode||(mode==PartArp::Global&&enabled!=globalOn)){
    synth.resetPartInput(p);
    clocks[p+1].reset();
   }
   settings[p+1]=local[p];
   patterns[p+1]=rhythms[p];
   if(mode==PartArp::Independent){
    if(synth.layout()[p].voices)targets[p+1]=bit;
   }else if(mode==PartArp::Global&&enabled)targets[0]|=bit;
   else direct|=bit;
  }
  if(bool(oldShared)!=bool(targets[0]))clocks[0].reset();
  globalOn=enabled;
 }
 template<class SynthType>void note(SynthType& synth,int ch,int pitch,double velocity){
  if(direct)synth.dispatch({0,velocity>0?EventKind::NoteOn:EventKind::NoteOff,pitch,velocity,ch},direct);
  if(targets[0])clocks[0].note(ch,pitch,velocity,emitter(synth,0));
  for(int p=0;p<4;++p)if(targets[p+1]){
   const auto& zone=synth.layout()[p];
   if(pitch>=zone.low&&pitch<=zone.high&&(zone.channel<0||zone.channel==ch))
    clocks[p+1].note(ch,pitch,velocity,emitter(synth,p+1));
  }
 }
 template<class SynthType>void pedal(SynthType& synth,int ch,bool down){
  if(direct)synth.dispatch({0,EventKind::Sustain,0,down?1.:0.,ch},direct);
  for(int i=0;i<5;++i)if(targets[i])clocks[i].sustain(ch,down,emitter(synth,i));
 }
 template<class SynthType>void clearChannel(SynthType& synth,int ch){
  for(int i=0;i<5;++i)if(targets[i])clocks[i].clearChannel(ch,emitter(synth,i));
 }
 template<class SynthType>void transport(SynthType& synth,bool playing){
  for(int i=0;i<5;++i)if(targets[i]){
   if(playing)clocks[i].restart(emitter(synth,i));
   else{clocks[i].stop(emitter(synth,i));clocks[i].reset();}
  }
 }
 template<class SynthType,class Audio>void render(SynthType& synth,int frames,double sr,double bpm,Audio&& audio){
  span(0,0,frames,sr,bpm,synth,audio);
 }
};
}
