#pragma once
#include "voice.hpp"
#include "part-allocator.hpp"
#include <array>
#include <algorithm>

namespace memorylab {
// Four independent sound engines share eight reserved voice slots.
class PartSynth {
 std::array<Synth,4> parts{};
 PartAllocator allocator;
 bool ready=false;
 unsigned audibleParts=0xf;
 std::array<float,4> auditionGain{{1.f,1.f,1.f,1.f}};
 float auditionStep=1.f;
 int start(int part)const{int n=0;for(int p=0;p<part;++p)n+=allocator.layout()[p].voices;return n;}
 void sync(){
  int global=0;
  for(int p=0;p<4;++p)for(int local=0;local<allocator.layout()[p].voices;++local,++global){
   const auto status=parts[p].voiceStatus(local);
   if(status.active)allocator.level(global,status.level);else allocator.finished(global);
  }
 }
 bool range(float*out,std::size_t frames,float*right){
  int only=-1,enabled=0;
  for(int p=0;p<4;++p)if(allocator.layout()[p].voices){only=p;++enabled;}
  // No arithmetic or extra latency in the one-part route.
  if(enabled==1&&(audibleParts&(1u<<only))&&auditionGain[only]==1.f){
   const bool ok=parts[only].render(out,frames,nullptr,0,right);sync();return ok;
  }
  std::fill_n(out,frames,0.f);
  if(right)std::fill_n(right,frames,0.f);
  if(enabled==0)return true;
  std::array<float,256> scratch{};
  std::array<float,256> scratchRight{};
  for(std::size_t offset=0;offset<frames;offset+=scratch.size()){
   const auto n=std::min(scratch.size(),frames-offset);
   for(int p=0;p<4;++p)if(allocator.layout()[p].voices){
    if(!parts[p].render(scratch.data(),n,nullptr,0,right?scratchRight.data():nullptr))return false;
    const float target=(audibleParts&(1u<<p))?1.f:0.f;
    auto& gain=auditionGain[p];
    if(gain==target){
     if(target==0.f)continue;
     for(std::size_t i=0;i<n;++i)out[offset+i]+=scratch[i];
     if(right)for(std::size_t i=0;i<n;++i)right[offset+i]+=scratchRight[i];
    }else{
     for(std::size_t i=0;i<n;++i){
      gain+=std::clamp(target-gain,-auditionStep,auditionStep);
      out[offset+i]+=scratch[i]*gain;
      if(right)right[offset+i]+=scratchRight[i]*gain;
     }
    }
   }
  }
  sync();return true;
 }
public:
 bool prepare(double sr){
  if(!std::isfinite(sr)||sr<44100||sr>192000)return false;
  for(auto&p:parts)if(!p.prepare(sr))return false;
  allocator=PartAllocator{};
  audibleParts=0xf;
  auditionGain.fill(1.f);
  auditionStep=1.f/static_cast<float>(sr*.005);
  ready=true;return true;
 }
 void setMpePitch(bool enabled){
  dispatch({0,EventKind::AllSoundOff});
  for(auto& part:parts)part.setMpePitch(enabled);
 }
 const PartAllocator::Layout& layout()const{return allocator.layout();}
 void setIntervalGlide(int part,int ms){
  if(part>=0&&part<4)parts[part].setIntervalGlide(ms);
 }
 void setMotionLane(int part,const MotionLane& lane,double bpm,double ppq){
  parts[part].setMotionLane(lane,bpm,ppq);
 }
 double motionLanePhase(int part)const{return parts[part].motionLanePhase();}
 void setAudition(unsigned muted,unsigned soloed,unsigned disabled){
  unsigned active=0;
  for(int p=0;p<4;++p)if(allocator.layout()[p].voices)active|=1u<<p;
  const auto activeSolos=soloed&active&~disabled;
  audibleParts=activeSolos?activeSolos:~(muted|disabled);
 }
 bool setUnisonSize(int part,int size){
  if(part<0||part>3)return false;
  if(allocator.requestedUnison(part)==size)return true;
  if(!allocator.setUnisonSize(part,size))return false;
  parts[part].dispatch({0,EventKind::AllSoundOff});
  for(int channel=0;channel<16;++channel)
   if(allocator.pedalDown(channel))parts[part].dispatch({0,EventKind::Sustain,0,1,channel});
  return true;
 }
 bool configure(const PartAllocator::Layout& next){
  const auto prior=allocator.layout();
  if(!allocator.configure(next))return false;
  for(int p=0;p<4;++p){parts[p].dispatch({0,EventKind::AllSoundOff});if(prior[p].voices==0&&next[p].voices>0)parts[p].primeParameters();}
  return true;
 }
 bool parameter(int part,Param parameter,double value){
  if(part<0||part>3||int(parameter)<0||int(parameter)>int(Param::ExtendedLowPass)||!std::isfinite(value))return false;
  parts[part].dispatch({0,EventKind::Parameter,0,value,0,parameter});return true;
 }
 std::size_t activeVoices()const{std::size_t n=0;for(const auto&p:parts)n+=p.activeVoices();return n;}
 std::size_t activeVoices(int part)const{return part>=0&&part<4?parts[part].activeVoices():0;}
 bool sounding(int part,int note,int channel)const{return part>=0&&part<4&&parts[part].sounding(note,channel);}
 void dispatch(const Event&e){
  if(e.kind==EventKind::Parameter){parameter(0,e.parameter,e.value);return;}
  if(e.kind==EventKind::AllSoundOff){allocator.allSoundOff();for(auto&p:parts)p.dispatch(e);return;}
  if(e.kind==EventKind::AllOff){allocator.allNotesOff();for(auto&p:parts)p.dispatch(e);return;}
  if(e.channel<0||e.channel>15||!std::isfinite(e.value))return;
  if(e.kind==EventKind::NoteOn||e.kind==EventKind::NoteOff){
   if(e.note<0||e.note>127)return;
   if(e.kind==EventKind::NoteOn&&e.value>0){
    sync();const auto result=allocator.noteOn(e.note,e.channel,e.value);
    for(int i=0;i<result.count;++i){
     const auto&a=result.assignments[i];
     parts[a.part].assignVoice(a.slot-start(a.part),e,std::uint32_t(a.part),a.stackSize,a.member);
    }
    return;
   }
   allocator.noteOff(e.note,e.channel);
  }else if(e.kind==EventKind::Sustain)allocator.pedal(e.channel,e.value>=.5);
  else if(e.kind==EventKind::ChannelAllOff)allocator.allNotesOff(e.channel);
  else if(e.kind==EventKind::ChannelAllSoundOff)allocator.allSoundOff(e.channel);
  for(auto&p:parts)p.dispatch(e);
 }
 // Same offset contract as Synth: validate the whole block before edits.
 // EventKind::Parameter targets part 1 for legacy compatibility; other parts
 // can be set explicitly between render ranges with parameter().
 bool render(float*out,std::size_t frames,const Event*events=nullptr,std::size_t count=0,float*right=nullptr){
  if(!out)return false;
  auto silence=[&]{std::fill_n(out,frames,0.f);if(right)std::fill_n(right,frames,0.f);};
  if(!ready||(count&&!events)){silence();return false;}
  for(std::size_t i=0;i<count;++i)if(events[i].offset>=frames||(i&&events[i].offset<events[i-1].offset)){silence();return false;}
  std::size_t cursor=0;
  for(std::size_t i=0;i<count;++i){
   if(events[i].offset>cursor&&!range(out+cursor,events[i].offset-cursor,right?right+cursor:nullptr))return false;
   cursor=events[i].offset;dispatch(events[i]);
  }
  if(cursor<frames)return range(out+cursor,frames-cursor,right?right+cursor:nullptr);
  return true;
 }
};
}

