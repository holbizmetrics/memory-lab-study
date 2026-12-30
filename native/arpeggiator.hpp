#pragma once
#include "voice.hpp"
#include "arp-pattern.hpp"
#include "key-presses.hpp"

namespace memorylab {
// Fixed storage and a fractional sample clock; no MIDI buffer growth in render.
class Arpeggiator {
 std::array<double,2048> velocity{};
 KeyPresses down;
 std::array<bool,16> pedal{};
 double stepLeft=0,gateLeft=0;
 int active=-1;std::uint64_t step=0;
 int remaining=0,source=-1,generated=-1,positionIndex=0;
 double spacing=0,level=0,gateFraction=0;
 bool tieNext=false;
 int tieCount=0;
 template<class Emit>void strike(Emit& emit){
  // Cancel the sound, never the subdivisions left on the clock.
  if(source<0||velocity[source]<=0)return;
  active=generated;
  emit(EventKind::NoteOn,active%128,level,active/128);
  gateLeft=std::max(1.,spacing*gateFraction);
 }
 void rewindClock(){remaining=0;step=0;stepLeft=0;positionIndex=0;tieNext=false;tieCount=0;}
public:
 static double beats(int division){constexpr double values[]{1,.5,.25,.125,1./3,1./6};return values[std::clamp(division,0,5)];}
 static int index(std::uint64_t stepNumber,int count,int mode){
  if(count<=1)return 0;
  if(mode==1)return count-1-stepNumber%count;
  if(mode==2){const int x=stepNumber%(2*count-2);return x<count?x:2*count-2-x;}
  return stepNumber%count;
 }
 int position()const{return positionIndex;}
 int heldCount()const{int n=0;for(double v:velocity)if(v>0)++n;return n;}
 void reset(){velocity.fill(0);down.clear();pedal.fill(false);stepLeft=gateLeft=0;active=-1;rewindClock();}
 template<class Emit>void stop(Emit&&emit){if(active>=0)emit(EventKind::NoteOff,active%128,0.,active/128);active=-1;gateLeft=0;}
 template<class Emit>void restart(Emit&&emit){stop(emit);rewindClock();}
 template<class Emit>void note(int channel,int pitch,double value,Emit&&emit){
  if(channel<0||channel>15||pitch<0||pitch>127||!std::isfinite(value))return;
  const bool empty=heldCount()==0;const int key=channel*128+pitch;
  if(value>0){down.press(channel,pitch);velocity[key]=std::clamp(value,0.,1.);}
  else if(down.release(channel,pitch)&&!pedal[channel]){
   velocity[key]=0;
   if(source==key)source=-1;
  }
  if(empty&&value>0){rewindClock();}
  if(heldCount()==0){stop(emit);rewindClock();}
 }
 template<class Emit>void sustain(int channel,bool value,Emit&&emit){
  pedal[channel]=value;if(!value)for(int n=0;n<128;++n)if(!down.held(channel,n)){
   velocity[channel*128+n]=0;
   if(source==channel*128+n)source=-1;
  }
  if(heldCount()==0){stop(emit);rewindClock();}
 }
 template<class Emit>void clearChannel(int channel,Emit&&emit){
  down.clear(channel);
  for(int n=0;n<128;++n)velocity[channel*128+n]=0;pedal[channel]=false;
  if(active/128==channel&&active>=0)stop(emit);
  if(source>=0&&source/128==channel)source=-1;
  if(heldCount()==0){rewindClock();}
 }
 template<class Emit,class Render>void render(int frames,double sampleRate,double bpm,int division,int mode,int octaves,double gate,Emit&&emit,Render&&audio,const ArpPattern& pattern={},unsigned part=0){
  const double interval=sampleRate*60/std::clamp(bpm,20.,400.)*beats(division);
  int offset=0;
  while(offset<frames){
   if(active>=0&&gateLeft<=1e-8&&!(tieNext&&remaining==0))stop(emit);
   if(heldCount()==0){audio(offset,frames-offset);return;}
   if(stepLeft<=1e-8){
    if(remaining>0){
     stop(emit);--remaining;
     strike(emit);
     stepLeft+=spacing;
    }else{
     positionIndex=int(step%pattern.length);
     const auto cell=pattern.at(step);
     // Swing pairs cross odd-length loop boundaries to keep long-term tempo.
     const double length=interval*(1.+((step&1)?-pattern.swing:pattern.swing)*.01);
     const bool sustain=cell.kind==ArpStep::Tie&&tieNext&&active>=0;
     // Editing the last hit into a tie must not leave an endless note.
     tieCount=sustain?tieCount+1:0;
     tieNext=tieCount+1<pattern.length&&pattern.at(step+1).kind==ArpStep::Tie;
     spacing=length;
     gateFraction=std::clamp(gate,.05,.95);
     if(sustain){
      gateLeft=std::max(1.,length*gateFraction);
     }else{
      stop(emit);
      if(cell.kind!=ArpStep::Rest&&cell.kind!=ArpStep::Tie&&cell.fires(step,part)){
       // Preserve octave, pitch and channel order. A transposed note
       // outside MIDI range is silent and still consumes its time slot.
       int total=0;
       const auto layers=std::clamp(octaves,1,3);
       for(int o=0;o<layers;++o)for(int n=0;n+12*o<128;++n)for(int c=0;c<16;++c)
        if(velocity[c*128+n]>0)++total;
       int target=index(step,total,mode);
       source=-1;
       for(int o=0;o<layers&&source<0;++o)for(int n=0;n+12*o<128&&source<0;++n)for(int c=0;c<16;++c){
        if(velocity[c*128+n]<=0||target--!=0)continue;
        const int pitch=n+12*o+cell.transpose;
        if(pitch>=0&&pitch<128){
         source=c*128+n;generated=c*128+pitch;
         level=std::min(1.,velocity[source]*(cell.velocity*.01)*(cell.kind==ArpStep::Accent?1.25:1.));
         remaining=cell.repeats-1;spacing=length/cell.repeats;
         strike(emit);
        }
        break;
       }
      }
     }
     ++step;stepLeft+=spacing;
    }
   }
   const double next=active>=0&&!(tieNext&&remaining==0)?std::min(stepLeft,gateLeft):stepLeft;
   const int count=std::min(frames-offset,std::max(1,int(std::ceil(next-1e-8))));
   audio(offset,count);offset+=count;stepLeft-=count;if(active>=0)gateLeft-=count;
  }
 }
};
}
