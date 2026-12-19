#pragma once
#include "Processor.hpp"
#include <charconv>
#include <map>
#include <set>

namespace memorylab::recipes {
using juce::String;
using Parameter=juce::RangedAudioParameter;
inline constexpr auto header="Memory Lab tweak v1";
inline constexpr auto relativeHeader="Memory Lab tweak v2";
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
inline String relativeLine(int index,const String& from,const String& to){
 const auto& field=fields()[size_t(index)%fields().size()];
 if(!field.choices.isEmpty())return to;
 const auto key=to.upToFirstOccurrenceOf(" = ",false,false);
 const auto milli=[](const String& line){
  return std::llround(line.fromFirstOccurrenceOf(" = ",false,false).getDoubleValue()*1000.);
 };
 const auto a=milli(from),b=milli(to);
 const auto decimal=[](double n,int places){
  return String(n,places).trimCharactersAtEnd("0").trimCharactersAtEnd(".");
 };
 // Use a ratio for pitch-like changes. At either range limit use an
 // exact Hz delta so a repeating decimal cannot overshoot on replay.
 if(field.id=="cutoff"&&a>0&&b>30000&&b<18000000)
  return key+" *= "+decimal(double(b)/double(a),9);
 const bool points=field.id=="stereoSpread";
 const String unit=points?String("pp"):field.unit;
 return key+(b<a?" -= ":" += ")+decimal(std::abs(b-a)/(points?10.:1000.),3)
        +(unit.isEmpty()?String{}:" "+unit);
}
template<class Write>
int copyChanges(MemoryLabProcessor& p,Write write,bool asRelative=false){
 const auto& reference=p.recipeReference;
 juce::StringArray current,changed{asRelative?relativeHeader:header};
 if(reference.isEmpty()||!snapshot(p,current)||current.size()!=reference.size())return -1;
 for(int i=0;i<current.size();++i)
  if(current[i]!=reference[i])changed.add(asRelative?relativeLine(i,reference[i],current[i]):current[i]);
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
// Resolve once against the exact value guarded by Apply. Work on the
// displayed decimal grid so JUCE normalization noise cannot shift a tie.
inline String relative(const Field& f,Parameter& q,float before,String op,String input,float& after){
 if(!f.choices.isEmpty())return "Use = for "+f.label+".";
 const bool scale=op=="*";
 const bool octave=!scale&&f.id=="cutoff"&&input.endsWithIgnoreCase("oct");
 const bool points=!scale&&f.id=="stereoSpread";
 const String unit=scale?String{}:octave?String("oct"):points?String("pp"):f.unit;
 if(unit.isNotEmpty()){
  if(!input.endsWithIgnoreCase(unit))return "Expected "+unit+" for "+f.label+".";
  input=input.dropLastCharacters(unit.length()).trim();
 }
 if(input.isEmpty()||input.length()>18||!input.containsOnly("0123456789."))
  return "Use an unsigned decimal amount for "+f.label+".";
 const auto raw=input.toStdString();
 double amount=0;
 const auto end=raw.data()+raw.size();
 const auto parsed=std::from_chars(raw.data(),end,amount,std::chars_format::fixed);
 if(parsed.ec!=std::errc{}||parsed.ptr!=end||!std::isfinite(amount)||amount>100000)
  return "Invalid amount for "+f.label+".";
 const auto& range=q.getNormalisableRange();
 const auto low=std::llround(range.start*1000.),high=std::llround(range.end*1000.);
 const auto step=std::llround(range.interval*1000.);
 const double base=std::round(q.convertFrom0to1(before)*1000.);
 const double delta=op=="-"?-amount:amount;
 const double target=scale?base*amount:octave?base*std::exp2(delta):base+delta*(points?10.:1000.);
 if(step<=0||!std::isfinite(target)||target<low-1e-7||target>high+1e-7)
  return f.label+" outside "+display(f,q,0)+" to "+display(f,q,1)+".";
 const auto snapped=low+std::llround((target-low)/step)*step;
 if(!scale&&!octave&&std::abs(target-snapped)>1e-7)return "Check step size for "+f.label+".";
 after=q.convertTo0to1(float(snapped/1000.));
 if(std::llround(q.convertFrom0to1(after)*1000.)!=snapped)return "Unsupported value for "+f.label+".";
 return {};
}
struct Change {
 Parameter* parameter;
 float before,after,full;
 const Field* field;
 int part;
 float at(int percent)const{
  if(percent==0)return before;
  if(percent==100)return full;
  if(!field->choices.isEmpty())return percent>=50?full:before;
  const double t=percent/100.;
  const double a=std::round(parameter->convertFrom0to1(before)*1000.)/1000.;
  const double b=std::round(parameter->convertFrom0to1(full)*1000.)/1000.;
  const double value=field->id=="cutoff"?a*std::pow(b/a,t):a+(b-a)*t;
  return parameter->convertTo0to1(float(value));
 }
};
struct Session {
 std::vector<Change> pending,history;
 String summary;
 void cancel(){pending.clear();summary.clear();}
 String preview(MemoryLabProcessor& p,const String& text){
  cancel();
  if(text.length()>65536)return "Recipe too long (64K maximum).";
  auto lines=juce::StringArray::fromLines(text.trim());
  const bool v2=lines[0]==relativeHeader;
  if(!v2&&lines[0]!=header)return "Start with Memory Lab tweak v1 or Memory Lab tweak v2.";
  std::vector<Change> edits;
  std::set<Parameter*> seen;
  String details;
  for(int i=1;i<lines.size();++i){
   auto line=lines[i].trim();
   if(line.isEmpty())continue;
   const String where="Line "+String(i+1)+" - ";
   if(line.contains(header)||line.contains(relativeHeader))return where+"Repeated header. Keep one recipe header at the top.";
   if(line.length()>200||!line.containsChar('='))return where+"Expected Part 1 / Cutoff = 900 Hz";
   auto key=line.upToFirstOccurrenceOf("=",false,false).trim().replace("->","/").replace(" / ","/");
   String op;
   if(key.isNotEmpty()&&String("+-*").containsChar(key.getLastCharacter())){
    if(!v2)return where+"Relative edits need Memory Lab tweak v2.";
    op=key.getLastCharacters(1);
    if(!line.contains(op+"="))return where+"Keep the operator together.";
    key=key.dropLastCharacters(1).trim();
   }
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
   const auto before=q->getValue();
   const auto input=line.fromFirstOccurrenceOf("=",false,false).trim();
   if(op.isNotEmpty()){
    const auto error=relative(*field,*q,before,op,input,after);
    if(error.isNotEmpty())return where+error;
   }else if(!decode(*field,*q,input,after))
    return where+"Check "+field->label+" (e.g. "+display(*field,*q,q->getDefaultValue())+").";
   if(display(*field,*q,before)==display(*field,*q,after))continue;
   edits.push_back({q,before,after,after,field,part});
   details<<path(part,*field)<<"   "<<display(*field,*q,before)<<"  ->  "<<display(*field,*q,after)<<"\n";
  }
  if(edits.empty())return seen.empty()?"Add a setting below the header.":"No changes needed.";
  pending=std::move(edits);summary=details;
  return {};
 }
 static void write(Parameter& q,float target){
  if(q.getValue()==target)return;
  q.beginChangeGesture();q.setValueNotifyingHost(target);q.endChangeGesture();
 }
 // Live strength always interpolates the same endpoints, even after a
 // return to zero. Validate the entire set before touching any target.
 bool strength(int percent){
  if(history.empty()||percent<0||percent>100||!pending.empty())return false;
  for(const auto& c:history)if(c.parameter->getValue()!=c.after){
   history.clear();summary.clear();return false;
  }
  summary.clear();
  for(auto& c:history){
   auto& q=*c.parameter;
   const auto target=c.at(percent);
   write(q,target);
   c.after=target;
   summary<<path(c.part,*c.field)<<"   "<<display(*c.field,q,c.before)<<"  ->  "<<display(*c.field,q,target)<<"\n";
  }
  return true;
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
   write(q,undo?c.before:c.after);
  }
  if(undo)history.clear();
  else history=pending;
  cancel();return true;
 }
};
}
