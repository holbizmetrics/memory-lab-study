#pragma once
#include "Patch.hpp"
#include <random>

namespace memorylab::randomizer {
inline std::array<bool,4> targets(const MemoryLabProcessor&p){
 const auto& session=p.randomizerSession;
 if(session.multiPart)return session.selectedParts;
 std::array<bool,4> selected{};
 selected[std::size_t(p.editingPart.load())]=true;
 return selected;
}
inline bool needsDriveBypass(MemoryLabProcessor&p,int part){
 for(const char* id:{"drive","voiceDrive"})
  if(p.state.getRawParameterValue(MemoryLabProcessor::partId(part,id))->load()>0)return true;
 return false;
}
inline bool hasUnlockedSection(const RandomizerSession& session){
 return std::any_of(session.locked.begin(),session.locked.end(),[](bool locked){return !locked;});
}
inline bool independent(const MemoryLabProcessor& p,int part){
 return PartArp::decode(p.partArps[part].load()).mode==PartArp::Independent;
}
inline bool canVaryArp(const MemoryLabProcessor& p,int part){
 using S=RandomizerSession;
 if(!independent(p,part))return false;
 const auto& locks=p.randomizerSession.arpLocked;
 for(auto key:{S::order,S::rhythm,S::gate,S::octaves,S::division})if(!locks[key])return true;
 if(locks[S::velocity])return false;
 const auto pattern=p.patterns[part].load();
 for(int i=0;i<pattern.length;++i){
  const auto step=pattern.at(i);
  if((step.kind==ArpStep::Hit||step.kind==ArpStep::Accent)&&step.chance>0)return true;
 }
 return false;
}
inline bool canRoll(MemoryLabProcessor&p){
 const auto selected=targets(p);
 if(p.randomizerSession.arpPage){
  for(int part=0;part<4;++part)if(selected[part]&&canVaryArp(p,part))return true;
  return false;
 }
 const bool unlocked=hasUnlockedSection(p.randomizerSession);
 for(int part=0;part<4;++part)
  if(selected[std::size_t(part)]&&(unlocked||(p.randomizerSession.bypassDrives&&needsDriveBypass(p,part))))return true;
 return false;
}
inline bool canUndo(MemoryLabProcessor&p){
 auto&s=p.randomizerSession;
 if(s.beforeRoll.isEmpty())return false;
 if(patch::encode(p)==s.afterRoll)return true;
 s.beforeRoll.clear();s.afterRoll.clear();return false;
}
inline bool undo(MemoryLabProcessor&p){
 if(!canUndo(p))return false;
 const auto before=p.randomizerSession.beforeRoll;
 if(patch::apply(p,before).failed())return false;
 p.randomizerSession.history.followUndo(before,p.randomizerSession.beforeTitle);
 p.setPatchTitle(p.randomizerSession.beforeTitle);
 p.randomizerSession.beforeRoll.clear();p.randomizerSession.afterRoll.clear();return true;
}
inline bool recall(MemoryLabProcessor&p,int index){
 auto& session=p.randomizerSession;
 auto& history=session.history;
 if(index<0||index>history.last())return false;
 const auto current=patch::encode(p);
 const auto target=history.entries[std::size_t(index)].patch;
 if(current!=target && patch::apply(p,target).failed())return false;
 const bool edited=current!=history.entries[std::size_t(history.cursor)].patch;
 history.cursor=index;
 if(edited&&current!=target)history.append(DiceHistory::Kind::edit,current,p.patchTitle());
 p.setPatchTitle(history.title());
 session.beforeRoll.clear();session.afterRoll.clear();
 p.presetSession.beforeLoad.clear();p.presetSession.afterLoad.clear();
 return true;
}
// Leave pitch offsets, loop length and the hidden tail as the player set them.
inline void varyArp(PartArp& arp,ArpPattern& pattern,const RandomizerSession& session,std::mt19937& rng){
 using S=RandomizerSession;
 const auto& locked=session.arpLocked;
 auto pick=[&](int count){return int(rng()%unsigned(count));};
 auto different=[&](int current,int low,int high){
  if(current<low||current>high)return low+pick(high-low+1);
  int value=low+pick(high-low);
  return value>=current?value+1:value;
 };
 if(!locked[S::order])arp.order=different(arp.order,0,2);
 if(!locked[S::gate])arp.gate=different(arp.gate,20,85);
 if(!locked[S::octaves])arp.octaves=different(arp.octaves,1,3);
 if(!locked[S::division])arp.rate=different(arp.rate,0,5);
 if(!locked[S::rhythm])pattern.swing=different(pattern.swing,0,24);
 bool sounding=false;
 for(int i=0;i<pattern.length;++i){
  auto step=pattern.at(i);
  if(!locked[S::rhythm]){
   // Accents share the kind field with rests and ties. Pin locked accents.
   const bool pinned=locked[S::velocity]&&step.kind==ArpStep::Accent;
   const int draw=pick(100);
   if(!pinned){
    if(i==0)step.kind=ArpStep::Hit;
    else if(draw<30)step.kind=ArpStep::Rest;
    else if(draw<42&&sounding)step.kind=ArpStep::Tie;
    else step.kind=ArpStep::Hit;
   }
   // Anchor the downbeat. Occasional lighter probabilities vary the phrase.
   step.chance=i>0&&step.kind==ArpStep::Hit&&pick(6)==0?75:100;
   step.repeats=step.kind!=ArpStep::Rest&&step.kind!=ArpStep::Tie&&pick(8)==0?2:1;
   sounding=step.kind!=ArpStep::Rest;
  }
  if(!locked[S::velocity]&&(step.kind==ArpStep::Hit||step.kind==ArpStep::Accent)&&step.chance>0){
   step.velocity=different(step.velocity,65,115);
   step.kind=pick(4)==0?ArpStep::Accent:ArpStep::Hit;
  }
  pattern.steps[i]=step.encode();
 }
}
inline void recordRoll(MemoryLabProcessor& p,const juce::String& before){
 auto& session=p.randomizerSession;
 session.beforeRoll=before;
 session.afterRoll=patch::encode(p);
 session.beforeTitle=p.patchTitle();
 session.history.record(before,session.afterRoll,session.beforeTitle,session.arpPage);
 p.setPatchTitle(session.history.title());
}
// Only explicit UI/offline calls. No random generation or XML work on audio thread.
inline bool roll(MemoryLabProcessor&p,std::uint32_t seed){
 const auto locks=p.randomizerSession.locked;
 const auto selected=targets(p);
 const bool bypass=p.randomizerSession.bypassDrives;
 std::mt19937 rng(seed);
 if(p.randomizerSession.arpPage){
  if(!canRoll(p))return false;
  const auto before=patch::encode(p);
  for(int part=0;part<4;++part){
   if(!selected[part]||!canVaryArp(p,part))continue;
   auto arp=PartArp::decode(p.partArps[part].load());
   auto pattern=p.patterns[part].load();
   varyArp(arp,pattern,p.randomizerSession,rng);
   p.setPattern(part,pattern);
   p.setPartArp(part,arp.encode());
  }
  recordRoll(p,before);
  return true;
 }
 auto unit=[&]{return double(rng())/4294967296.;};
 auto range=[&](double lo,double hi){return float(lo+(hi-lo)*unit());};
 auto pick=[&](int count){return int(rng()%unsigned(count));};
 std::vector<std::pair<juce::RangedAudioParameter*,float>> values;
 for(int part=0;part<4;++part){
  if(!selected[std::size_t(part)])continue;
  auto add=[&](const char* id,float value){
   auto* parameter=p.state.getParameter(MemoryLabProcessor::partId(part,id));
   jassert(parameter);
   if(parameter)values.emplace_back(parameter,parameter->convertTo0to1(value));
  };
  if(bypass)for(const char* id:{"drive","voiceDrive"})
   if(p.state.getRawParameterValue(MemoryLabProcessor::partId(part,id))->load()!=0)add(id,0);
  if(!locks[0]){
   add("sawLevel",range(.18,.42));add("pulseLevel",range(.08,.25));
   add("noiseLevel",pick(4)==0?range(0,.06):0);add("width",range(.22,.78));add("detune",range(-12,12));
   const int intervals[]{0,0,0,7,12,-12,-5};add("osc2Interval",float(intervals[pick(7)]));
  }
  if(!locks[1]){
   add("filterFamily",float(pick(4)));add("profile",range(.5,1));add("resonance",range(.6,1.3));
   add("cutoff",float(400*std::pow(12.5,unit())));
  }
  if(!locks[2]){
   add("ampDelay",0);add("ampAttack",range(5,500));add("ampHold",range(0,60));add("ampDecay",range(100,1100));add("ampSustain",range(.4,.85));add("ampRelease",range(150,1400));
   add("fltDelay",0);add("fltAttack",range(5,700));add("fltHold",range(0,80));add("fltDecay",range(60,900));add("fltSustain",range(0,.6));add("fltRelease",range(100,1000));add("filterEnv",range(0,1.5));
  }
  if(!locks[3]){
   add("lfoShape",float(pick(4)));add("lfoRate",float(.15*std::pow(40.,unit())));
   add("vibrato",range(0,8));add("pwm",range(0,.1));add("filterLfo",range(0,.6));add("pressure",range(0,.8));
   add("lfoSync",float(pick(2)));add("lfoDivision",float(pick(6)));add("lfoRetrigger",float(pick(2)));
  }
 }
 if(values.empty())return false;
 const auto before=patch::encode(p);
 for(const auto&v:values){v.first->beginChangeGesture();v.first->setValueNotifyingHost(v.second);v.first->endChangeGesture();}
 p.updateHostDisplay();
 recordRoll(p,before);
 return true;
}
}
