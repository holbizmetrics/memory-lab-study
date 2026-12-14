#pragma once
#include "Processor.hpp"
#include <charconv>
#include <map>
#include <set>

namespace memorylab::recipes {
using juce::String;
using Parameter=juce::RangedAudioParameter;
inline constexpr auto header="Memory Lab tweak v1";
struct Field {
 String id,label,unit;
 juce::StringArray choices;
 Field(String key,String title,String suffix={},juce::StringArray options={})
  :id(key),label(title),unit(suffix),choices(options){}
};
inline const std::vector<Field>& fields(){
 static const auto list=[]{
  std::vector<Field> f{
   {"cutoff","Cutoff","Hz"},{"resonance","Resonance","Q"},{"profile","Classic profile"},
   {"filterFamily","Filter family","",{"Classic","LP4","BP4","Blend"}},
   {"modernEnabled","Modern filter","",{"Off","On"}},{"modernProfile","Modern profile"},
   {"modernBandwidth","Bandwidth","oct"},{"extendedLowPass","Extended LP BW","",{"Off","On"}},
   {"filterEnv","Filter envelope amount","oct"},{"filterLfo","Filter motion","oct"},
   {"keyTrack","Key tracking"},{"pressure","Pressure to cutoff","oct"},
   {"filterVelocity","Filter velocity"},{"ampVelocity","Amp velocity"},
   {"drive","Shared drive"},{"voiceDrive","Voice drive","dB"},{"depth","Memory depth"},{"recovery","Recovery","ms"},
   {"sawLevel","Oscillator 1 saw level"},{"osc1PulseLevel","Oscillator 1 pulse level"},
   {"pulseLevel","Oscillator 2 pulse level"},{"osc2SawLevel","Oscillator 2 saw level"},
   {"osc1Width","Oscillator 1 pulse width"},{"width","Oscillator 2 pulse width"},
   {"osc2Interval","Oscillator 2 interval","semitones"},{"detune","Detune","cents"},
   {"noiseLevel","White noise"},{"phaseReset","Reset osc phase","",{"Off","On"}},
   {"stereoSpread","Stereo spread"},{"unisonSize","Unison voices","",{"1","2","4"}},
   {"unisonDetune","Unison detune","cents"},{"postFilterAmp","Amp position","",{"Legacy","Post-filter"}},
   {"filterModEnvProfile","ENV 3 to profile"},{"filterModLfoProfile","LFO 1 to profile"},
   {"filterModEnvRes","ENV 3 to resonance"},{"filterModLfoRes","LFO 1 to resonance"},
   {"mpePressureDepth","MPE pressure to cutoff","oct"},{"mpeTimbreDepth","MPE timbre to cutoff","oct"},
   {"env3Lfo1Depth","ENV 3 to LFO 1 depth"}
  };
  for(int i=1;i<=4;i++){
   String n(i),lfo=i==1?String("lfo"):"lfo"+n,title="LFO "+n+" ";
   f.emplace_back(lfo+"Rate",title+"rate","Hz");
   f.emplace_back(i==1?String("vibrato"):lfo+"Pitch",title+"pitch","cents");
   f.emplace_back(i==1?String("pwm"):lfo+"Pwm",title+"PWM");
   if(i>1)f.emplace_back(lfo+"Cutoff",title+"cutoff","oct");
   f.emplace_back(lfo+"Amp",title+"amplitude");
   f.push_back({lfo+"Shape",title+"shape","",{"Sine","Triangle","Saw","Pulse"}});
   f.push_back({lfo+"Sync",title+"sync","",{"Off","On"}});
   f.push_back({lfo+"Division",title+"division","",{"1/4","1/8","1/16","1/32","1/8 T","1/16 T"}});
   f.push_back({lfo+"Retrigger",title+"retrigger","",{"Off","On"}});
   f.push_back({lfo+"Unipolar",title+"polarity","",{"Bipolar","Unipolar"}});
   f.emplace_back(lfo+"Bpm",title+"fallback tempo","BPM");
   f.emplace_back("osc1PwmLfo"+n,title+"to oscillator 1 PWM");
   const String env=i==1?String("amp"):i==2?String("flt"):"env"+n;
   const String path=i==1?String("Amp / "):i==2?String("Filter / "):"ENV "+n+" / ";
   for(String stage:{"Delay","Attack","Hold","Decay","Sustain","Release"})
    f.emplace_back(env+stage,path+stage,stage=="Sustain"?"":"ms");
   f.emplace_back(env+"Pitch",path+"Pitch","cents");
   f.emplace_back(env+"TimeScale",path+"Time scale","x");
   f.push_back({env+"Curve",path+"Curve","",{"Legacy","Curved"}});
   if(i>2){
    f.emplace_back(env+"Cutoff",path+"Cutoff","oct");
    f.emplace_back(env+"Pwm",path+"PWM");
    f.emplace_back("osc1PwmEnv"+n,path+"Oscillator 1 PWM");
   }
  }
  return f;
 }();
 return list;
}
inline String display(const Field& f,Parameter& param,float normalized){
 const auto x=param.convertFrom0to1(normalized);
 if(!f.choices.isEmpty())return f.choices[juce::roundToInt(x)];
 // All supported controls use a decimal grid of at most three places.
 const auto milli=juce::roundToInt(x*1000.);
 String s=String(milli/1000.,3).trimCharactersAtEnd("0").trimCharactersAtEnd(".");
 return f.unit.isEmpty()?s:s+" "+f.unit;
}
inline String path(int part,const Field& field){return "Part "+String(part+1)+" / "+field.label;}
inline bool appendPart(MemoryLabProcessor& p,int part,juce::StringArray& lines){
 for(const auto& f:fields()){
  auto* q=p.state.getParameter(MemoryLabProcessor::partId(part,f.id));
  if(q==nullptr)return false;
  lines.add(path(part,f)+" = "+display(f,*q,q->getValue()));
 }
 return true;
}
inline String copy(MemoryLabProcessor& p,int part){
 juce::StringArray lines{header};
 if(!appendPart(p,part,lines))return {};
 return lines.joinIntoString("\n");
}
inline bool snapshot(MemoryLabProcessor& p,juce::StringArray& lines){
 for(int part=0;part<4;++part)if(!appendPart(p,part,lines))return false;
 return true;
}
inline bool capture(MemoryLabProcessor& p){
 juce::StringArray lines;
 if(!snapshot(p,lines))return false;
 p.recipeReference.swapWith(lines);
 return true;
}
// Compare the same canonical values we export, avoiding float noise.
template<class Write>
int copyChanges(MemoryLabProcessor& p,Write write){
 const auto& reference=p.recipeReference;
 juce::StringArray current,changed{header};
 if(reference.isEmpty()||!snapshot(p,current)||current.size()!=reference.size())return -1;
 for(int i=0;i<current.size();++i)
  if(current[i]!=reference[i])changed.add(current[i]);
 if(changed.size()>1)write(changed.joinIntoString("\n"));
 return changed.size()-1;
}
inline bool decode(const Field& f,Parameter& q,String input,float& normalized){
 double value=0;
 if(!f.choices.isEmpty()){
  int i=f.choices.indexOf(input,true);
  if(i<0)return false;
  value=i;
 }else{
  if(f.unit.isNotEmpty()){
   if(!input.endsWithIgnoreCase(f.unit))return false;
   input=input.dropLastCharacters(f.unit.length()).trim();
  }
  if(input.startsWithChar('+')&&!input.startsWith("+-"))input=input.substring(1);
  if(input.isEmpty()||input.length()>18||!input.containsOnly("-0123456789."))return false;
  const auto raw=input.toStdString();
  auto parsed=std::from_chars(raw.data(),raw.data()+raw.size(),value,std::chars_format::fixed);
  if(parsed.ec!=std::errc{}||parsed.ptr!=raw.data()+raw.size()||!std::isfinite(value))return false;
 }
 const auto& range=q.getNormalisableRange();
 if(std::abs(value)>100000)return false;
 const auto milli=std::llround(value*1000.);
 const auto low=std::llround(range.start*1000.),high=std::llround(range.end*1000.);
 const auto step=q.isBoolean()?1000LL:std::llround(range.interval*1000.);
 if(value<low/1000.||value>high/1000.||value!=milli/1000.||step<=0||(milli-low)%step)return false;
 normalized=q.convertTo0to1(float(value));
 return std::llround(q.convertFrom0to1(normalized)*1000.)==milli;
}
struct Change {Parameter* parameter;float before,after;};
struct Session {
 std::vector<Change> pending,history;
 String summary;
 void cancel(){pending.clear();summary.clear();}
 String preview(MemoryLabProcessor& p,const String& text){
  cancel();
  if(text.length()>65536)return "Recipe too long (64K maximum).";
  auto lines=juce::StringArray::fromLines(text.trim());
  if(lines[0]!=header)return "Start with Memory Lab tweak v1";
  std::vector<Change> edits;
  std::set<Parameter*> seen;
  String details;
  for(int i=1;i<lines.size();++i){
   auto line=lines[i].trim();
   if(line.isEmpty())continue;
   const String where="Line "+String(i+1)+" - ";
   if(line.contains(header))return where+"Repeated header. Keep one recipe header at the top.";
   if(line.length()>200||!line.containsChar('='))return where+"Expected Part 1 / Cutoff = 900 Hz";
   auto key=line.upToFirstOccurrenceOf("=",false,false).trim().replace("->","/").replace(" / ","/");
   const int part=key.substring(5,6).getIntValue()-1;
   if(part<0||part>3||!key.startsWithIgnoreCase("Part "+String(part+1)+"/"))return where+"Specify Part 1 through Part 4.";
   auto label=key.substring(7).trim();
   if(label.startsWithIgnoreCase("Envelopes/"))label=label.substring(10);
   if(label.equalsIgnoreCase("Filter/Base cutoff")||label.equalsIgnoreCase("Filter/Cutoff"))label="Cutoff";
   if(label.equalsIgnoreCase("Voice/Sound/Classic profile"))label="Classic profile";
   const Field* field=nullptr;
   for(const auto& f:fields())if(f.label.replace(" / ","/").equalsIgnoreCase(label)||f.id.equalsIgnoreCase(label)){
    if(field)return where+"Ambiguous control.";
    field=&f;
   }
   if(!field)return where+"Unknown control. Use COPY PART for valid names.";
   auto* q=p.state.getParameter(MemoryLabProcessor::partId(part,field->id));
   if(!q||!seen.insert(q).second)return where+"Missing or repeated control.";
   float after=0;
   if(!decode(*field,*q,line.fromFirstOccurrenceOf("=",false,false).trim(),after))
    return where+"Check "+field->label+" (e.g. "+display(*field,*q,q->getDefaultValue())+").";
   auto before=q->getValue();
   if(display(*field,*q,before)==display(*field,*q,after))continue;
   edits.push_back({q,before,after});
   details<<path(part,*field)<<"   "<<display(*field,*q,before)<<"  ->  "<<display(*field,*q,after)<<"\n";
  }
  if(edits.empty())return seen.empty()?"Add a setting below the header.":"No changes needed.";
  pending=std::move(edits);summary=details;
  return {};
 }
 bool commit(bool undo=false){
  auto& changes=undo?history:pending;
  if(changes.empty())return false;
  for(auto& c:changes)if(c.parameter->getValue()!=(undo?c.after:c.before)){
   if(undo)history.clear();
   cancel();return false;
  }
  for(auto& c:changes){
   auto& q=*c.parameter;
   q.beginChangeGesture();q.setValueNotifyingHost(undo?c.before:c.after);q.endChangeGesture();
  }
  if(undo)history.clear();
  else history=pending;
  cancel();return true;
 }
};
}
