#include "Processor.hpp"
#include "Editor.hpp"

namespace {
struct BankControl {const char* id;const char* name;float low,high,step,initial;};
constexpr BankControl bankControls[]{
 {"bank1Detune","Saw 1 width (cents)",0,48,.1f,18},
 {"bank1Balance","Saw 1 centre balance",-100,100,1,0},
 {"bank1Spacing","Saw 1 spacing",-100,100,1,0},
 {"bank2Detune","Saw 2 width (cents)",0,48,.1f,18},
 {"bank2Balance","Saw 2 centre balance",-100,100,1,0},
 {"bank2Spacing","Saw 2 spacing",-100,100,1,0}
};
struct Osc1PwmSpec {
 const char* id;
 const char* source;
 memorylab::Param target;
};
constexpr std::array<Osc1PwmSpec,6> osc1PwmSpecs{{
 {"osc1PwmLfo1","LFO 1",memorylab::Param::Osc1Lfo1Pwm},
 {"osc1PwmLfo2","LFO 2",memorylab::Param::Osc1Lfo2Pwm},
 {"osc1PwmLfo3","LFO 3",memorylab::Param::Osc1Lfo3Pwm},
 {"osc1PwmLfo4","LFO 4",memorylab::Param::Osc1Lfo4Pwm},
 {"osc1PwmEnv3","ENV 3",memorylab::Param::Osc1Env3Pwm},
 {"osc1PwmEnv4","ENV 4",memorylab::Param::Osc1Env4Pwm}
}};
struct Spec{const char* id;const char* name;float low,high,step;double initial;float skew;memorylab::Param parameter;};
const std::array<Spec,99> specs{{
 {"drive","Drive",0,12,.1f,5,1,memorylab::Param::Drive},
 {"depth","Memory depth",0,1.5f,.01f,.8,1,memorylab::Param::Depth},
 {"recovery","Memory recovery (ms)",50,400,1,250,.5f,memorylab::Param::Recovery},
 {"detune","Oscillator detune (cents)",-30,30,.1f,7,1,memorylab::Param::Detune},
 {"width","Pulse width",.1f,.9f,.001f,.43,1,memorylab::Param::PulseWidth},
 {"cutoff","Filter cutoff (Hz)",30,18000,1,1450,.3f,memorylab::Param::Cutoff},
 {"resonance","Filter Q",.5f,8,.01f,2.4,.5f,memorylab::Param::Q},
 {"volume","Output gain",0,.8f,.001f,.25f,1,memorylab::Param::Volume},
 {"profile","Profile: 0 HP / 0.5 notch / 1 LP",0,1,.001f,1,1,memorylab::Param::Profile},
 {"lfoRate","LFO rate (Hz)",.05f,20,.01f,4.5f,.4f,memorylab::Param::LfoRate},
 {"vibrato","Pitch LFO (cents)",-50,50,.1f,0,1,memorylab::Param::PitchLfo},
 {"pwm","Pulse width LFO depth",-.35f,.35f,.001f,0,1,memorylab::Param::PwmLfo},
 {"filterLfo","Cutoff LFO (octaves)",-2,2,.01f,0,1,memorylab::Param::CutoffLfo},
 {"filterEnv","Filter envelope (octaves)",-4,4,.01f,0,1,memorylab::Param::FilterEnvelope},
 {"pressure","Pressure to cutoff (octaves)",-2,2,.01f,0,1,memorylab::Param::PressureDepth},
 {"phaseReset","Oscillator phase reset",0,1,1,1,1,memorylab::Param::Retrigger},
 {"ampDelay","Amplitude delay (ms)",0,5000,1,0,.3f,memorylab::Param::AmpDelay},
 {"ampAttack","Amplitude attack (ms)",0,10000,1,12,.3f,memorylab::Param::AmpAttack},
 {"ampHold","Amplitude hold (ms)",0,5000,1,0,.3f,memorylab::Param::AmpHold},
 {"ampDecay","Amplitude decay (ms)",0,10000,1,180,.3f,memorylab::Param::AmpDecay},
 {"ampSustain","Amplitude sustain",0,1,.001f,.65,1,memorylab::Param::AmpSustain},
 {"ampRelease","Amplitude release (ms)",0,10000,1,500,.3f,memorylab::Param::AmpRelease},
 {"fltDelay","Filter delay (ms)",0,5000,1,0,.3f,memorylab::Param::FilterDelay},
 {"fltAttack","Filter attack (ms)",0,10000,1,20,.3f,memorylab::Param::FilterAttack},
 {"fltHold","Filter hold (ms)",0,5000,1,0,.3f,memorylab::Param::FilterHold},
 {"fltDecay","Filter decay (ms)",0,10000,1,350,.3f,memorylab::Param::FilterDecay},
 {"fltSustain","Filter sustain",0,1,.001f,.15,1,memorylab::Param::FilterSustain},
 {"fltRelease","Filter release (ms)",0,10000,1,400,.3f,memorylab::Param::FilterRelease},
 {"voiceDrive","Voice drive (dB): zero bypasses",0,24,.1f,0,1,memorylab::Param::VoiceDrive},
 {"sawLevel","Oscillator 1 saw level",0,1,.001f,.42,1,memorylab::Param::SawLevel},
 {"pulseLevel","Oscillator 2 pulse level",0,1,.001f,.28,1,memorylab::Param::PulseLevel},
 {"osc2Interval","Oscillator 2 interval (semitones)",-24,24,1,0,1,memorylab::Param::Osc2Interval},
 {"noiseLevel","White noise level",0,1,.001f,0,1,memorylab::Param::NoiseLevel},
 {"filterFamily","Filter family: Classic / LP4 / BP4 / Blend",0,3,1,0,1,memorylab::Param::FilterFamily},
 {"lfoShape","LFO shape: Sine / Triangle / Saw / Pulse",0,3,1,0,1,memorylab::Param::LfoShape},
 {"lfoSync","LFO tempo sync",0,1,1,0,1,memorylab::Param::LfoSync},
 {"lfoDivision","LFO note division",0,5,1,2,1,memorylab::Param::LfoDivision},
 {"lfoRetrigger","LFO note retrigger",0,1,1,1,1,memorylab::Param::LfoRetrigger},
 {"lfoBpm","LFO fallback BPM",20,400,.1f,130,1,memorylab::Param::LfoBpm},
 {"keyTrack","Filter keyboard tracking",0,1,.01f,0,1,memorylab::Param::KeyTrack},
 {"ampVelocity","Amplitude velocity sensitivity",0,1,.01f,1,1,memorylab::Param::AmpVelocity},
 {"filterVelocity","Filter envelope velocity sensitivity",0,1,.01f,1,1,memorylab::Param::FilterVelocity},
 {"lfo2Rate","LFO 2 rate (Hz)",.05f,20,.01f,.7,.4f,memorylab::Param::Lfo2Rate},
 {"lfo2Pitch","LFO 2 pitch (cents)",-50,50,.1f,0,1,memorylab::Param::Lfo2Pitch},
 {"lfo2Pwm","LFO 2 pulse width depth",-.35f,.35f,.001f,0,1,memorylab::Param::Lfo2Pwm},
 {"lfo2Cutoff","LFO 2 cutoff (octaves)",-2,2,.01f,0,1,memorylab::Param::Lfo2Cutoff},
 {"lfo2Shape","LFO 2 shape",0,3,1,0,1,memorylab::Param::Lfo2Shape},
 {"lfo2Sync","LFO 2 tempo sync",0,1,1,0,1,memorylab::Param::Lfo2Sync},
 {"lfo2Division","LFO 2 note division",0,5,1,2,1,memorylab::Param::Lfo2Division},
 {"lfo2Retrigger","LFO 2 note retrigger",0,1,1,1,1,memorylab::Param::Lfo2Retrigger},
 {"lfo2Bpm","LFO 2 fallback BPM",20,400,.1f,130,1,memorylab::Param::Lfo2Bpm},
 {"lfo3Rate","LFO 3 rate (Hz)",.05f,20,.01f,.35,.4f,memorylab::Param::Lfo3Rate},
 {"lfo3Pitch","LFO 3 pitch (cents)",-50,50,.1f,0,1,memorylab::Param::Lfo3Pitch},
 {"lfo3Pwm","LFO 3 pulse width depth",-.35f,.35f,.001f,0,1,memorylab::Param::Lfo3Pwm},
 {"lfo3Cutoff","LFO 3 cutoff (octaves)",-2,2,.01f,0,1,memorylab::Param::Lfo3Cutoff},
 {"lfo3Shape","LFO 3 shape",0,3,1,0,1,memorylab::Param::Lfo3Shape},
 {"lfo3Sync","LFO 3 tempo sync",0,1,1,0,1,memorylab::Param::Lfo3Sync},
 {"lfo3Division","LFO 3 note division",0,5,1,2,1,memorylab::Param::Lfo3Division},
 {"lfo3Retrigger","LFO 3 note retrigger",0,1,1,1,1,memorylab::Param::Lfo3Retrigger},
 {"lfo3Bpm","LFO 3 fallback BPM",20,400,.1f,130,1,memorylab::Param::Lfo3Bpm},
 {"lfo4Rate","LFO 4 rate (Hz)",.05f,20,.01f,1.1,.4f,memorylab::Param::Lfo4Rate},
 {"lfo4Pitch","LFO 4 pitch (cents)",-50,50,.1f,0,1,memorylab::Param::Lfo4Pitch},
 {"lfo4Pwm","LFO 4 pulse width depth",-.35f,.35f,.001f,0,1,memorylab::Param::Lfo4Pwm},
 {"lfo4Cutoff","LFO 4 cutoff (octaves)",-2,2,.01f,0,1,memorylab::Param::Lfo4Cutoff},
 {"lfo4Shape","LFO 4 shape",0,3,1,0,1,memorylab::Param::Lfo4Shape},
 {"lfo4Sync","LFO 4 tempo sync",0,1,1,0,1,memorylab::Param::Lfo4Sync},
 {"lfo4Division","LFO 4 note division",0,5,1,2,1,memorylab::Param::Lfo4Division},
 {"lfo4Retrigger","LFO 4 note retrigger",0,1,1,1,1,memorylab::Param::Lfo4Retrigger},
 {"lfo4Bpm","LFO 4 fallback BPM",20,400,.1f,130,1,memorylab::Param::Lfo4Bpm},
 {"env3Delay","Envelope 3 delay (ms)",0,5000,1,0,.3,memorylab::Param::Env3Delay},
 {"env3Attack","Envelope 3 attack (ms)",0,10000,1,500,.3,memorylab::Param::Env3Attack},
 {"env3Hold","Envelope 3 hold (ms)",0,5000,1,0,.3,memorylab::Param::Env3Hold},
 {"env3Decay","Envelope 3 decay (ms)",0,10000,1,350,.3,memorylab::Param::Env3Decay},
 {"env3Sustain","Envelope 3 sustain",0,1,.001f,0.5,1,memorylab::Param::Env3Sustain},
 {"env3Release","Envelope 3 release (ms)",0,10000,1,500,.3,memorylab::Param::Env3Release},
 {"env3Pitch","Envelope 3 pitch (cents)",-1200,1200,.01f,0,1,memorylab::Param::Env3Pitch},
 {"env3Cutoff","Envelope 3 cutoff (octaves)",-4,4,.01f,0,1,memorylab::Param::Env3Cutoff},
 {"env4Delay","Envelope 4 delay (ms)",0,5000,1,0,.3,memorylab::Param::Env4Delay},
 {"env4Attack","Envelope 4 attack (ms)",0,10000,1,500,.3,memorylab::Param::Env4Attack},
 {"env4Hold","Envelope 4 hold (ms)",0,5000,1,0,.3,memorylab::Param::Env4Hold},
 {"env4Decay","Envelope 4 decay (ms)",0,10000,1,350,.3,memorylab::Param::Env4Decay},
 {"env4Sustain","Envelope 4 sustain",0,1,.001f,0.5,1,memorylab::Param::Env4Sustain},
 {"env4Release","Envelope 4 release (ms)",0,10000,1,500,.3,memorylab::Param::Env4Release},
 {"env4Pitch","Envelope 4 pitch (cents)",-1200,1200,.01f,0,1,memorylab::Param::Env4Pitch},
 {"env4Cutoff","Envelope 4 cutoff (octaves)",-4,4,.01f,0,1,memorylab::Param::Env4Cutoff},
 {"lfoAmp","LFO 1 amplitude depth",-1,1,.001f,0,1,memorylab::Param::LfoAmp},
 {"lfo2Amp","LFO 2 amplitude depth",-1,1,.001f,0,1,memorylab::Param::Lfo2Amp},
 {"lfo3Amp","LFO 3 amplitude depth",-1,1,.001f,0,1,memorylab::Param::Lfo3Amp},
 {"lfo4Amp","LFO 4 amplitude depth",-1,1,.001f,0,1,memorylab::Param::Lfo4Amp},
 {"ampPitch","Amplitude envelope pitch (cents)",-1200,1200,.001f,0,1,memorylab::Param::AmpPitch},
 {"fltPitch","Filter envelope pitch (cents)",-1200,1200,.001f,0,1,memorylab::Param::FltPitch},
 {"env3Pwm","Envelope 3 pulse width depth",-0.35f,0.35f,.001f,0,1,memorylab::Param::Env3Pwm},
 {"env4Pwm","Envelope 4 pulse width depth",-0.35f,0.35f,.001f,0,1,memorylab::Param::Env4Pwm},
 {"osc1PulseLevel","Oscillator 1 pulse level",0,1,.001f,0,1,memorylab::Param::Osc1PulseLevel},
 {"osc2SawLevel","Oscillator 2 saw level",0,1,.001f,0,1,memorylab::Param::Osc2SawLevel},
 {"osc1Width","Oscillator 1 pulse width",.1f,.9f,.001f,.5,1,memorylab::Param::Osc1Width},
 {"modernEnabled","Modern filter enabled",0,1,1,0,1,memorylab::Param::ModernEnabled},
 {"modernProfile","Modern filter profile: BP4 / XF4 / LP2 / LP3 / LP4",0,1,.001f,.5,1,memorylab::Param::ModernProfile},
 {"modernBandwidth","Modern filter bandwidth (octaves)",.25f,4,.001f,1,1,memorylab::Param::ModernBandwidth}
}};
struct ArpSpec{const char*id;const char*name;float low,high,step,initial;};
const std::array<ArpSpec,7> arpSpecs{{
 {"arpOn","Arpeggiator on",0,1,1,0},
 {"arpSync","Arpeggiator host tempo",0,1,1,1},
 {"arpBpm","Arpeggiator internal BPM",20,400,.1f,130},
 {"arpRate","Arpeggiator rate: quarter/eighth/sixteenth/32nd/eighth triplet/sixteenth triplet",0,5,1,2},
 {"arpOrder","Arpeggiator order: up/down/up-down",0,2,1,0},
 {"arpOctaves","Arpeggiator octave range",1,3,1,1},
 {"arpGate","Arpeggiator gate (%)",5,95,1,50}
}};
}

juce::AudioProcessorValueTreeState::ParameterLayout MemoryLabProcessor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout result;
 auto addSpec=[&](const Spec&s,int part=0){
  auto attributes=juce::AudioParameterFloatAttributes();
  if(juce::String(s.id)=="keyTrack"||juce::String(s.id)=="ampVelocity"||juce::String(s.id)=="filterVelocity")attributes=attributes.withStringFromValueFunction([](float v,int){return juce::String(v*100,0)+" %";}).withValueFromStringFunction([](const juce::String&t){return t.getFloatValue()*.01f;});
  if(juce::String(s.id)=="modernEnabled"||juce::String(s.id)=="lfoSync"||juce::String(s.id)=="lfoRetrigger"||juce::String(s.id)=="lfo2Sync"||juce::String(s.id)=="lfo3Sync"||juce::String(s.id)=="lfo4Sync"||juce::String(s.id)=="lfo2Retrigger"||juce::String(s.id)=="lfo3Retrigger"||juce::String(s.id)=="lfo4Retrigger")attributes=attributes.withStringFromValueFunction([](float v,int){return juce::String(v>=.5f?"ON":"OFF");}).withValueFromStringFunction([](const juce::String&t){if(t.trim().toUpperCase()=="ON")return 1.f;if(t.trim().toUpperCase()=="OFF")return 0.f;return t.getFloatValue();});
  if(juce::String(s.id)=="lfoDivision"||juce::String(s.id)=="lfo2Division"||juce::String(s.id)=="lfo3Division"||juce::String(s.id)=="lfo4Division")attributes=attributes.withStringFromValueFunction([](float v,int){const char*n[]{"1/4","1/8","1/16","1/32","1/8 T","1/16 T"};return juce::String(n[juce::jlimit(0,5,int(std::round(v)))]);}).withValueFromStringFunction([](const juce::String&t){const char*n[]{"1/4","1/8","1/16","1/32","1/8 T","1/16 T"};for(int i=0;i<6;++i)if(t.trim().toUpperCase()==n[i])return float(i);return t.getFloatValue();});
  if(juce::String(s.id)=="lfoShape"||juce::String(s.id)=="lfo2Shape"||juce::String(s.id)=="lfo3Shape"||juce::String(s.id)=="lfo4Shape")attributes=attributes.withStringFromValueFunction([](float value,int){const char*names[]{"SINE","TRIANGLE","SAW","PULSE"};return juce::String(names[juce::jlimit(0,3,int(std::round(value)))]);}).withValueFromStringFunction([](const juce::String&text){const char*names[]{"SINE","TRIANGLE","SAW","PULSE"};for(int i=0;i<4;++i)if(text.trim().toUpperCase()==names[i])return float(i);return text.getFloatValue();});
  if(juce::String(s.id)=="filterFamily")attributes=attributes.withStringFromValueFunction([](float value,int){const char*names[]{"CLASSIC","LP4","BP4","BLEND"};return juce::String(names[juce::jlimit(0,3,int(std::round(value)))]);}).withValueFromStringFunction([](const juce::String&text){const char*names[]{"CLASSIC","LP4","BP4","BLEND"};for(int i=0;i<4;++i)if(text.trim().toUpperCase()==names[i])return float(i);return text.getFloatValue();});
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{partId(part,s.id),1},part==0?juce::String(s.name):"Part "+juce::String(part+1)+" "+s.name,
   // Shared Drive starts bypassed; retain historical spec values for legacy
   // migration and exact DSP canonicalisation of already-saved sounds.
   juce::NormalisableRange<float>{s.low,s.high,s.step,s.skew},float(juce::String(s.id)=="drive"||(part>0&&juce::String(s.id)=="voiceDrive")?0:part>0&&juce::String(s.id)=="resonance"?.9:s.initial),attributes));
 };
 // Keep the original 35 host indices stable. New controls append after the arp.
 for(std::size_t i=0;i<28;++i)addSpec(specs[i]);
 for(std::size_t i=0;i<arpSpecs.size();++i){const auto&s=arpSpecs[i];
  auto attributes=juce::AudioParameterFloatAttributes()
   .withStringFromValueFunction([i](float value,int){
    if(i<2)return juce::String(value>=.5f?"ON":"OFF");
    if(i==3){const char*names[]{"1/4","1/8","1/16","1/32","1/8 T","1/16 T"};return juce::String(names[juce::jlimit(0,5,int(value))]);}
    if(i==4){const char*names[]{"UP","DOWN","UP/DOWN"};return juce::String(names[juce::jlimit(0,2,int(value))]);}
    return juce::String(value,i==2?1:0);
   }).withValueFromStringFunction([i](const juce::String&text){
    const auto clean=text.trim().toUpperCase();
    if(i<2){if(clean=="ON")return 1.f;if(clean=="OFF")return 0.f;}
    if(i==3){const char*names[]{"1/4","1/8","1/16","1/32","1/8 T","1/16 T"};for(int n=0;n<6;++n)if(clean==names[n])return float(n);}
    if(i==4){const char*names[]{"UP","DOWN","UP/DOWN"};for(int n=0;n<3;++n)if(clean==names[n])return float(n);}
    return text.getFloatValue();
   });
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{s.id,1},s.name,juce::NormalisableRange<float>{s.low,s.high,s.step},s.initial,attributes));
 }
 for(std::size_t i=28;i<specs.size();++i)addSpec(specs[i]);
 for(int part=1;part<4;++part)for(const auto&s:specs)addSpec(s,part);
 const char*routeIds[]{"partMode","splitNote","part1Channel","part2Channel","part3Channel","part4Channel"};
 for(int i=0;i<6;++i){
  auto attributes=juce::AudioParameterFloatAttributes();
  if(i==0)attributes=attributes.withStringFromValueFunction([](float v,int){const char*n[]{"SINGLE","2-LAYER","2-SPLIT","4-LAYER"};return juce::String(n[juce::jlimit(0,3,int(std::round(v)))]);}).withValueFromStringFunction([](const juce::String&t){const char*n[]{"SINGLE","2-LAYER","2-SPLIT","4-LAYER"};for(int k=0;k<4;++k)if(t.trim().toUpperCase()==n[k])return float(k);return t.getFloatValue();});
  else if(i>=2)attributes=attributes.withStringFromValueFunction([](float v,int){return v<.5f?juce::String("OMNI"):juce::String(int(std::round(v)));}).withValueFromStringFunction([](const juce::String&t){return t.trim().toUpperCase()=="OMNI"?0.f:t.getFloatValue();});
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{routeIds[i],1},routeIds[i],juce::NormalisableRange<float>{i==1?1.f:0.f,i==0?3.f:i==1?127.f:16.f,1.f},i==1?60.f:0.f,attributes));
 }
 for(int part=0;part<4;++part)for(const char*id:{"lfoUnipolar","lfo2Unipolar","lfo3Unipolar","lfo4Unipolar"}){
  auto attrs=juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v,int){return juce::String(v>=.5f?"UNIPOLAR":"BIPOLAR");}).withValueFromStringFunction([](const juce::String&t){return t.trim().toUpperCase()=="UNIPOLAR"?1.f:t.trim().toUpperCase()=="BIPOLAR"?0.f:t.getFloatValue();});
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{partId(part,id),1},"Part "+juce::String(part+1)+" "+id,juce::NormalisableRange<float>{0,1,1},0,attrs));
 }
 for(int part=0;part<4;++part)for(const char*prefix:{"amp","flt","env3","env4"}){
  const auto base=juce::String(prefix);auto curveAttrs=juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v,int){return juce::String(v>=.5f?"CURVED":"LEGACY");}).withValueFromStringFunction([](const juce::String&t){return t.trim().toUpperCase()=="CURVED"?1.f:t.trim().toUpperCase()=="LEGACY"?0.f:t.getFloatValue();});
  auto timeAttrs=juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v,int){return "x"+juce::String(v,3);}).withValueFromStringFunction([](const juce::String&t){return t.removeCharacters("xX ").getFloatValue();});
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{partId(part,base+"Curve"),1},"Part "+juce::String(part+1)+" "+base+" envelope curve",juce::NormalisableRange<float>{0,1,1},0.f,curveAttrs));
  result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{partId(part,base+"TimeScale"),1},"Part "+juce::String(part+1)+" "+base+" envelope time scale",juce::NormalisableRange<float>{.01f,20.f,.001f,.4f},1.f,timeAttrs));
 }
 const char*filterIds[]{"filterModEnvProfile","filterModLfoProfile","filterModEnvRes","filterModLfoRes"};
 for(int part=0;part<4;++part)for(int i=0;i<4;++i)result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{partId(part,filterIds[i]),1},"Part "+juce::String(part+1)+" "+filterIds[i],juce::NormalisableRange<float>{i<2?-1.f:-7.5f,i<2?1.f:7.5f,.001f},0.f));
 for(int part=0;part<4;++part)for(const auto& route:osc1PwmSpecs)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,route.id),1},
   "Part "+juce::String(part+1)+" OSC 1 PWM "+route.source,
   juce::NormalisableRange<float>{-.35f,.35f,.001f},0.f));
 const auto voicePathText=juce::AudioParameterFloatAttributes()
  .withStringFromValueFunction([](float value,int){return juce::String(value>=.5f?"POST-FILTER":"LEGACY");})
  .withValueFromStringFunction([](const juce::String& text){
   const auto mode=text.trim().toUpperCase();
   if(mode=="POST-FILTER")return 1.f;
   if(mode=="LEGACY")return 0.f;
   return text.getFloatValue();
  });
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"postFilterAmp"),1},
   "Part "+juce::String(part+1)+" amp position",juce::NormalisableRange<float>{0,1,1},0.f,voicePathText));
 const auto stereoText=juce::AudioParameterFloatAttributes()
  .withStringFromValueFunction([](float value,int){return juce::String(100*value,0)+" %";})
  .withValueFromStringFunction([](const juce::String& text){return text.getFloatValue()*.01f;});
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"stereoSpread"),1},
   "Part "+juce::String(part+1)+" stereo spread",juce::NormalisableRange<float>{0,1,.01f},0.f,stereoText));
 const auto unisonText=juce::AudioParameterFloatAttributes()
  .withStringFromValueFunction([](float value,int){return juce::String(1<<juce::roundToInt(value));})
  .withValueFromStringFunction([](const juce::String& text){
   const auto voices=text.getIntValue();
   return voices==4?2.f:voices==2?1.f:0.f;
  });
 for(int part=0;part<4;++part){
  const auto name="Part "+juce::String(part+1)+" unison ";
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"unisonSize"),1},name+"voices",juce::NormalisableRange<float>{0,2,1},0.f,unisonText));
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"unisonDetune"),1},name+"detune (cents)",juce::NormalisableRange<float>{0,50,.1f},12.f));
 }
 result.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"mpePitch",1},"MPE lower-zone pitch",false));
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"mpePressureDepth"),1},
   "Part "+juce::String(part+1)+" MPE pressure to cutoff (octaves)",
   juce::NormalisableRange<float>{-2,2,.01f},0.f));
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"mpeTimbreDepth"),1},
   "Part "+juce::String(part+1)+" MPE timbre to cutoff (octaves)",
   juce::NormalisableRange<float>{-2,2,.01f},0.f));
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,"env3Lfo1Depth"),1},
   "Part "+juce::String(part+1)+" ENV 3 to LFO 1 depth",
   juce::NormalisableRange<float>{0,1,.01f},0.f,stereoText));
 for(int part=0;part<4;++part)
  result.add(std::make_unique<juce::AudioParameterBool>(
   juce::ParameterID{partId(part,"extendedLowPass"),1},
   "Part "+juce::String(part+1)+" extended LP bandwidth",false));
 // Keep the previous 530 automation slots in place.
 for(int part=0;part<4;++part)for(const auto& ctl:bankControls)
  result.add(std::make_unique<juce::AudioParameterFloat>(
   juce::ParameterID{partId(part,ctl.id),1},"Part "+juce::String(part+1)+" "+ctl.name,
   juce::NormalisableRange<float>{ctl.low,ctl.high,ctl.step},ctl.initial));
 return result;
}
MemoryLabProcessor::MemoryLabProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"MemoryLabState",layout()){
 mpePitchValue=state.getRawParameterValue("mpePitch");
 for(int part=0;part<4;++part){
  for(int i=0;i<6;++i)bankValues[part][i]=state.getRawParameterValue(partId(part,bankControls[i].id));
  extendedLowPassValues[part]=state.getRawParameterValue(partId(part,"extendedLowPass"));
  env3Lfo1Values[part]=state.getRawParameterValue(partId(part,"env3Lfo1Depth"));
  mpeTimbreValues[part]=state.getRawParameterValue(partId(part,"mpeTimbreDepth"));
  mpePressureValues[part]=state.getRawParameterValue(partId(part,"mpePressureDepth"));
  unisonSizeValues[part]=state.getRawParameterValue(partId(part,"unisonSize"));
  unisonDetuneValues[part]=state.getRawParameterValue(partId(part,"unisonDetune"));
 }
 for(int part=0;part<4;++part)
  stereoSpreadValues[part]=state.getRawParameterValue(partId(part,"stereoSpread"));
 for(int part=0;part<4;++part)
  postFilterAmpValues[part]=state.getRawParameterValue(partId(part,"postFilterAmp"));
 for(int part=0;part<4;++part)for(std::size_t i=0;i<osc1PwmSpecs.size();++i)
  osc1PwmValues[part][i]=state.getRawParameterValue(partId(part,osc1PwmSpecs[i].id));
 for(auto&row:filterRoutePrevious)row.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:envelopeOptionPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:polarityPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());previous.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:partPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());
 for(std::size_t i=0;i<specs.size();++i)values[i]=state.getRawParameterValue(specs[i].id);
 for(std::size_t i=0;i<arpSpecs.size();++i)arpValues[i]=state.getRawParameterValue(arpSpecs[i].id);
 for(int part=1;part<4;++part)for(std::size_t i=0;i<specs.size();++i){partValues[part-1][i]=state.getRawParameterValue(partId(part,specs[i].id));partInitial[part-1][i]=juce::String(specs[i].id)=="drive"||juce::String(specs[i].id)=="voiceDrive"?0:juce::String(specs[i].id)=="resonance"?.9:specs[i].initial;}
 const char*routeIds[]{"partMode","splitNote","part1Channel","part2Channel","part3Channel","part4Channel"};
 for(int i=0;i<6;++i)routingValues[i]=state.getRawParameterValue(routeIds[i]);
 const char*polarityIds[]{"lfoUnipolar","lfo2Unipolar","lfo3Unipolar","lfo4Unipolar"};
 for(int part=0;part<4;++part)for(int i=0;i<4;++i)polarityValues[part][i]=state.getRawParameterValue(partId(part,polarityIds[i]));
 const char*envIds[]{"ampCurve","ampTimeScale","fltCurve","fltTimeScale","env3Curve","env3TimeScale","env4Curve","env4TimeScale"};
 for(int part=0;part<4;++part)for(int i=0;i<8;++i)envelopeOptionValues[part][i]=state.getRawParameterValue(partId(part,envIds[i]));
 const char*filterIds[]{"filterModEnvProfile","filterModLfoProfile","filterModEnvRes","filterModLfoRes"};
 for(int part=0;part<4;++part)for(int i=0;i<4;++i)filterRouteValues[part][i]=state.getRawParameterValue(partId(part,filterIds[i]));
 // P1 has legacy unprefixed IDs. Use the P2 namespace as the inventory
 // shared by all four sounds. No global or slot controls have that prefix.
 for(auto* param:getParameters()){
  auto* ranged=dynamic_cast<juce::RangedAudioParameter*>(param);
  if(!ranged || !ranged->paramID.startsWith("part2__"))continue;
  const auto base=ranged->paramID.substring(7);
  for(int part=0;part<4;++part){
   auto* control=state.getParameter(partId(part,base));
   jassert(control!=nullptr);
   soundControls[part].push_back(control);
  }
 }
}
bool MemoryLabProcessor::isBusesLayoutSupported(const BusesLayout& b)const{
 return b.getMainInputChannelSet().isDisabled()&&(b.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());
}
MemoryLabProcessor::PartSound MemoryLabProcessor::readSound(int part)const{
 PartSound sound{{},partArps[part].load(),sawBanks[part].load(),playingModes[part].load(),
                 intervalGlideMs[part].load(),motionLanes[part].load(),motionStyles[part].load(),patterns[part].load()};
 sound.values.reserve(soundControls[part].size());
 for(auto* control:soundControls[part])sound.values.push_back(control->getValue());
 return sound;
}
bool MemoryLabProcessor::matchesSound(int part,const PartSound& sound)const{
 if(!(patterns[part].load()==sound.pattern) || partArps[part].load()!=sound.localArp || sawBanks[part].load()!=sound.saws || playingModes[part].load()!=sound.playing
    || intervalGlideMs[part].load()!=sound.interval || motionLanes[part].load()!=sound.motion
    || motionStyles[part].load()!=sound.motionStyle)return false;
 for(size_t i=0;i<sound.values.size();++i)
  if(soundControls[part][i]->getValue()!=sound.values[i])return false;
 return true;
}
void MemoryLabProcessor::writeSound(int part,const PartSound& sound){
 for(size_t i=0;i<sound.values.size();++i){
  auto* control=soundControls[part][i];
  if(control->getValue()==sound.values[i])continue;
  control->beginChangeGesture();
  control->setValueNotifyingHost(sound.values[i]);
  control->endChangeGesture();
 }
 patterns[part].store(sound.pattern);
 partArps[part]=sound.localArp;
 sawBanks[part]=sound.saws;
 playingModes[part]=sound.playing;
 intervalGlideMs[part]=sound.interval;
 motionLanes[part]=sound.motion;
 motionStyles[part]=sound.motionStyle;
}
void MemoryLabProcessor::transferPart(int from,int to,bool swap){
 if(from<0||from>3||to<0||to>3||from==to)return;
 // Capture both sides before touching either. No temporary part is needed.
 auto a=readSound(from),b=readSound(to);
 if(a==b)return;
 lastTransfer={from,to,swap,std::move(a),std::move(b)};
 writeSound(to,lastTransfer.source);
 if(swap)writeSound(from,lastTransfer.destination);
 updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
bool MemoryLabProcessor::canUndoTransfer()const{
 const auto& u=lastTransfer;
 return u.to>=0 && matchesSound(u.to,u.source) && (!u.swap || matchesSound(u.from,u.destination));
}
void MemoryLabProcessor::undoTransfer(){
 if(!canUndoTransfer())return;
 const auto u=std::move(lastTransfer);
 lastTransfer={};
 writeSound(u.to,u.destination);
 if(u.swap)writeSound(u.from,u.source);
 updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
static juce::String sawKey(int p){return "sawBanks"+juce::String(p+1);}
static juce::String partArpKey(int p){return "partArp"+juce::String(p+1);}
void MemoryLabProcessor::setPartArp(int part,int word){
 if(part>=0&&part<4&&memorylab::PartArp::valid(word)&&partArps[part].exchange(word)!=word)
  updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void MemoryLabProcessor::writePartArps(juce::XmlElement& xml)const{
 for(int p=0;p<4;++p){
  xml.setAttribute(partArpKey(p),partArps[p].load());
  auto a=patterns[p].load();
  juce::String text=juce::String(a.length)+","+juce::String(a.swing);
  for(int word:a.steps)text<<","<<word;
  xml.setAttribute("arpPattern"+juce::String(p+1),text);
 }
}
void MemoryLabProcessor::setPattern(int part,const memorylab::ArpPattern& a){
 if(part<0||part>=4||a.length<1||a.length>16||a.swing<0||a.swing>50)return;
 for(int word:a.steps)if(!memorylab::ArpStep::valid(word))return;
 if(patterns[part].load()==a)return;
 patterns[part].store(a);
 updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
bool MemoryLabProcessor::readPatterns(const juce::XmlElement& xml,memorylab::ArpPatterns& out){
 for(int i=0;i<4;++i){
  const auto text=xml.getStringAttribute("arpPattern"+juce::String(i+1));
  if(text.length()>160)return false;
  const auto parts=juce::StringArray::fromTokens(text,",","");
  if(parts.size()!=18)return false;
  for(auto& field:parts)
   if(field.length()>8||juce::String(field.getIntValue())!=field)return false;
  auto& a=out[i];
  a.length=parts[0].getIntValue();a.swing=parts[1].getIntValue();
  if(a.length<1||a.length>16||a.swing<0||a.swing>50)return false;
  for(int j=0;j<16;++j){
   a.steps[j]=parts[j+2].getIntValue();
   if(!memorylab::ArpStep::valid(a.steps[j]))return false;
  }
 }
 return true;
}
bool MemoryLabProcessor::readPartArps(const juce::XmlElement& xml,std::array<int,4>& words){
 for(int p=0;p<4;++p){
  const auto text=xml.getStringAttribute(partArpKey(p));
  if(text.isEmpty()||text.length()>5)return false;
  const int value=text.getIntValue();
  if(text!=juce::String(value)||!memorylab::PartArp::valid(value))return false;
  words[p]=value;
 }
 return true;
}
void MemoryLabProcessor::setSawBanks(int part,int word){
 if(part>=0&&part<4&&word>=0&&word<9&&sawBanks[part].exchange(word)!=word)
  updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void MemoryLabProcessor::writeSawBanks(juce::XmlElement& xml,int skipPart)const{
 for(int p=0;p<4;++p){
  const int word=sawBanks[p].load();
  if(p!=skipPart&&word)xml.setAttribute(sawKey(p),word);
 }
}
bool MemoryLabProcessor::readSawBanks(const juce::XmlElement& xml,std::array<int,4>& words){
 for(int p=0;p<4;++p){
  const auto key=sawKey(p);
  const int value=xml.getIntAttribute(key,0);
  if(value<0||value>=9||xml.getStringAttribute(key,"0")!=juce::String(value))return false;
  words[p]=value;
 }
 return true;
}
static juce::String playingKey(int p){return "playingMode"+juce::String(p+1);}
void MemoryLabProcessor::setPlaying(int part,memorylab::Playing mode){
 const int word=mode.encode();
 if(part>=0&&part<4&&memorylab::Playing::valid(word)&&playingModes[part].exchange(word)!=word)
  updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void MemoryLabProcessor::writePlaying(juce::XmlElement& xml,int skipPart)const{
 for(int p=0;p<4;++p){
  const int word=playingModes[p].load();
  if(p!=skipPart&&word!=defaultPlaying)xml.setAttribute(playingKey(p),word);
 }
}
bool MemoryLabProcessor::readPlaying(const juce::XmlElement& xml,std::array<int,4>& modes){
 for(int p=0;p<4;++p){
  const auto key=playingKey(p);
  modes[p]=xml.getIntAttribute(key,defaultPlaying);
  if(!memorylab::Playing::valid(modes[p])||xml.getStringAttribute(key,juce::String(defaultPlaying))!=juce::String(modes[p]))return false;
 }
 return true;
}
void MemoryLabProcessor::setIntervalGlide(int part,int ms){
 if(part>=0&&part<4&&ms>=0&&ms<=2000&&intervalGlideMs[part].exchange(ms)!=ms)
  updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
static juce::String glideKey(int part){return "osc2GlideMs"+juce::String(part+1);}
void MemoryLabProcessor::writeGlides(juce::XmlElement& xml,int skipPart)const{
 for(int p=0;p<4;++p){
  const int ms=intervalGlideMs[p].load();
  if(p!=skipPart&&ms!=20)xml.setAttribute(glideKey(p),ms);
 }
}
bool MemoryLabProcessor::readGlides(const juce::XmlElement& xml,std::array<int,4>& times){
 for(int p=0;p<4;++p){
  const auto key=glideKey(p);
  const int ms=xml.getIntAttribute(key,20);
  if(ms<0||ms>2000||xml.getStringAttribute(key,"20")!=juce::String(ms))return false;
  times[p]=ms;
 }
 return true;
}
void MemoryLabProcessor::setMotionLane(int part,const memorylab::MotionLane& lane){
 const auto word=lane.encode();
 const int style=lane.style.encode();
 const bool changed=motionLanes[part].exchange(word)!=word;
 if(motionStyles[part].exchange(style)!=style||changed)updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void MemoryLabProcessor::togglePartPlayback(int part){
 disabledParts.fetch_xor(1u<<part);
 updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}
void MemoryLabProcessor::writePartPlayback(juce::XmlElement& xml)const{
 const auto disabled=disabledParts.load();
 if(disabled)xml.setAttribute("disabledParts",int(disabled));
}
bool MemoryLabProcessor::readPartPlayback(const juce::XmlElement& xml,unsigned& disabled){
 const auto raw=xml.getStringAttribute("disabledParts","0");
 const int value=raw.getIntValue();
 if(value<0||value>15||raw!=juce::String(value))return false;
 disabled=unsigned(value);
 return true;
}
void MemoryLabProcessor::writeMotionLanes(juce::XmlElement& xml,int skipPart)const{
 for(int part=0;part<4;++part){
  const int style=motionStyles[part].load();
  if(style&&part!=skipPart)xml.setAttribute("motionStyle"+juce::String(part+1),style);
  const auto word=motionLanes[part].load();
  if(word&&part!=skipPart)xml.setAttribute("motionLane"+juce::String(part+1),juce::String::toHexString(juce::int64(word)));
 }
}
bool MemoryLabProcessor::readMotionStyles(const juce::XmlElement& xml,std::array<int,4>& styles){
 for(int part=0;part<4;++part){
  const auto key="motionStyle"+juce::String(part+1);
  const int value=xml.getIntAttribute(key,0);
  if(!memorylab::MotionStyle::valid(value)||xml.getStringAttribute(key,"0")!=juce::String(value))return false;
  styles[part]=value;
 }
 return true;
}
bool MemoryLabProcessor::readMotionLanes(const juce::XmlElement& xml,std::array<std::uint64_t,4>& lanes){
 lanes.fill(0);
 for(int part=0;part<4;++part){
  const auto key="motionLane"+juce::String(part+1);
  if(!xml.hasAttribute(key))continue;
  const auto value=xml.getStringAttribute(key);
  if(value.isEmpty()||value.length()>16||!value.containsOnly("0123456789abcdefABCDEF"))return false;
  const auto word=std::uint64_t(value.getHexValue64());
  if(!memorylab::MotionLane::valid(word))return false;
  lanes[part]=word;
 }
 return true;
}
void MemoryLabProcessor::updateRouting(){
 std::array<int,6> next{};for(int i=0;i<6;++i)next[i]=int(std::round(routingValues[i]->load()));
 if(next==previousRouting)return;
 memorylab::PartAllocator::Layout layout{};
 for(int p=0;p<4;++p){
  layout[p].voices=reservedPartVoices(next[0],p);
  layout[p].channel=next[p+2]-1;
 }
 if(next[0]==2){layout[0].high=next[1]-1;layout[1].low=next[1];}
 if(synth.configure(layout)){
  previousRouting=next;
  arps.reset();
  if(mpePitch){synth.setMpePitch(true);resetMemberInput();}
 }
}
void MemoryLabProcessor::prepareToPlay(double rate,int){ready=synth.prepare(rate);if(ready)renderSampleRate=rate;arps.reset();for(auto& step:localSteps)step=0;wasPlaying=false;mpePitch=false;resetMemberInput();keyboard.reset();outputPeak=0;voiceCount=0;arpStep=0;previousMpePressure.fill(std::numeric_limits<float>::quiet_NaN());previousMpeTimbre.fill(std::numeric_limits<float>::quiet_NaN());previousEnv3Lfo1.fill(-1);previousExtendedLowPass.fill(-1);previousStereoSpread.fill(-1);previousUnisonSize.fill(-1);previousUnisonDetune.fill(-1);previousPostFilterAmp.fill(-1);for(auto&row:osc1PwmPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:filterRoutePrevious)row.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:envelopeOptionPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:polarityPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());previous.fill(std::numeric_limits<float>::quiet_NaN());for(auto&row:partPrevious)row.fill(std::numeric_limits<float>::quiet_NaN());previousRouting={0,60,0,0,0,0};setLatencySamples(0);}
void MemoryLabProcessor::render(float*left,float*right,int count){
 arps.render(synth,count,renderSampleRate,clockBpm,[&](int offset,int length){
  synth.render(left+offset,std::size_t(length),nullptr,0,right?right+offset:nullptr);
 });
}
juce::AudioProcessorEditor* MemoryLabProcessor::createEditor(){return new MemoryLabEditor(*this);}
void MemoryLabProcessor::resetMemberInput(){
 memberNotes={};
 pendingMemberBend.reset();
 pendingMemberPressure.reset();
 pendingMemberTimbre.reset();
}
void MemoryLabProcessor::trackMemberMessage(int kind,int channel,const juce::uint8* data,int length){
 if(channel==0||length<2||data[1]>=128)return;
 auto& notes=memberNotes[channel];
 if(kind==0xd0){
  if(notes.none())pendingMemberPressure.set(channel);
  return;
 }
 if(length<3||data[2]>=128)return;
 if(kind==0xe0){
  if(notes.none())pendingMemberBend.set(channel);
 }else if(kind==0xb0&&data[1]==74){
  if(notes.none())pendingMemberTimbre.set(channel);
 }else if(kind==0x90&&data[2]!=0){
  if(notes.none()){
   if(!pendingMemberBend[channel])synth.dispatch({0,memorylab::EventKind::PitchBend,0,0,channel});
   if(!pendingMemberPressure[channel])synth.dispatch({0,memorylab::EventKind::ResetMemberPressure,0,0,channel});
   if(!pendingMemberTimbre[channel])synth.dispatch({0,memorylab::EventKind::MemberTimbre,0,0,channel});
  }
  notes.set(data[1]);
  pendingMemberBend.reset(channel);
  pendingMemberPressure.reset(channel);
  pendingMemberTimbre.reset(channel);
 }else if(kind==0x80||kind==0x90){
  notes.reset(data[1]);
 }else if(kind==0xb0&&(data[1]==120||data[1]==123)){
  notes.reset();
  pendingMemberBend.reset(channel);
  pendingMemberPressure.reset(channel);
  pendingMemberTimbre.reset(channel);
 }
}
bool MemoryLabProcessor::managerControl(int controller,int value){
 using memorylab::EventKind;
 if(controller!=64&&controller!=120&&controller!=121&&controller!=123)return false;
 for(int channel=0;channel<16;++channel){
  if(controller==64){
   arps.pedal(synth,channel,value>=64);
  }else if(controller==121){
   arps.pedal(synth,channel,false);
   synth.dispatch({0,EventKind::PitchBend,0,0,channel});
   synth.dispatch({0,EventKind::ChannelPressure,0,0,channel});
   synth.dispatch({0,EventKind::MemberTimbre,0,0,channel});
  }else arps.clearChannel(synth,channel);
 }
 if(controller==120||controller==123){
  synth.dispatch({0,controller==120?EventKind::AllSoundOff:EventKind::AllOff});
  resetMemberInput();
 }else if(controller==121){
  pendingMemberBend.reset();
  pendingMemberPressure.reset();
  pendingMemberTimbre.reset();
 }
 return true;
}
void MemoryLabProcessor::midi(const juce::uint8*data,int length){
 if(length<1)return;const int kind=data[0]&0xf0,channel=data[0]&0xf;using namespace memorylab;
 if(mpePitch){
  if(channel==0&&kind==0xb0&&length>=3&&data[1]<128&&data[2]<128&&managerControl(data[1],data[2]))return;
  trackMemberMessage(kind,channel,data,length);
 }
 auto dispatch=[&](EventKind k,int note,double value){synth.dispatch({0,k,note,value,channel});};
 if((kind==0x80||kind==0x90)&&length>=3&&data[1]<128&&data[2]<128)
  arps.note(synth,channel,data[1],kind==0x80?0.:data[2]/127.);
 else if(kind==0xe0&&length>=3&&data[1]<128&&data[2]<128){const int bend=(data[1]|(data[2]<<7))-8192;dispatch(EventKind::PitchBend,0,bend/double(bend>=0?8191:8192));}
 else if(kind==0xd0&&length>=2&&data[1]<128)dispatch(EventKind::ChannelPressure,0,data[1]/127.);
 else if(kind==0xb0&&length>=3&&data[1]<128&&data[2]<128){
  if(data[1]==74&&mpePitch&&channel!=0){
   const int timbre=int(data[2])-64;
   dispatch(EventKind::MemberTimbre,0,timbre/double(timbre>=0?63:64));
  }else if(data[1]==64)arps.pedal(synth,channel,data[2]>=64);
  else if(data[1]==123||data[1]==120){
   arps.clearChannel(synth,channel);
   dispatch(data[1]==120?EventKind::ChannelAllSoundOff:EventKind::ChannelAllOff,0,0);
  }else if(data[1]==121){arps.pedal(synth,channel,false);dispatch(EventKind::PitchBend,0,0);dispatch(EventKind::ChannelPressure,0,0);if(mpePitch)dispatch(EventKind::MemberTimbre,0,0);}
 }
}
void MemoryLabProcessor::processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& events){
 juce::ScopedNoDenormals noDenormals;audio.clear();if(!ready||audio.getNumChannels()==0){events.clear();return;}
 for(std::size_t i=0;i<specs.size();++i){const float value=values[i]->load();if(value!=previous[i]){
  // APVTS normalised float roundtrips may shift a default by a few ulps.
  // Canonicalise only within a fraction of its displayed control increment.
  const double tolerance=std::max(1e-6,double(specs[i].step)*.001);
  const double nativeValue=std::abs(double(value)-specs[i].initial)<tolerance?specs[i].initial:double(value);
  synth.dispatch({0,memorylab::EventKind::Parameter,0,nativeValue,0,specs[i].parameter});previous[i]=value;
 }}
 for(int part=1;part<4;++part)for(std::size_t i=0;i<specs.size();++i){const float value=partValues[part-1][i]->load();if(value!=partPrevious[part-1][i]){
  const double initial=partInitial[part-1][i];
  const double tolerance=std::max(1e-6,double(specs[i].step)*.001);
  synth.parameter(part,specs[i].parameter,std::abs(double(value)-specs[i].initial)<tolerance?specs[i].initial:std::abs(double(value)-initial)<tolerance?initial:double(value));partPrevious[part-1][i]=value;
 }}
 const memorylab::Param polarityTargets[]{memorylab::Param::LfoUnipolar,memorylab::Param::Lfo2Unipolar,memorylab::Param::Lfo3Unipolar,memorylab::Param::Lfo4Unipolar};
 for(int part=0;part<4;++part)for(int i=0;i<4;++i){const float value=polarityValues[part][i]->load();if(value!=polarityPrevious[part][i]){synth.parameter(part,polarityTargets[i],value);polarityPrevious[part][i]=value;}}
 const memorylab::Param envTargets[]{memorylab::Param::AmpCurve,memorylab::Param::AmpTimeScale,memorylab::Param::FilterCurve,memorylab::Param::FilterTimeScale,memorylab::Param::Env3Curve,memorylab::Param::Env3TimeScale,memorylab::Param::Env4Curve,memorylab::Param::Env4TimeScale};
 for(int part=0;part<4;++part)for(int i=0;i<8;++i){const float value=envelopeOptionValues[part][i]->load();if(value!=envelopeOptionPrevious[part][i]){synth.parameter(part,envTargets[i],value);envelopeOptionPrevious[part][i]=value;}}
 const memorylab::Param filterTargets[]{memorylab::Param::FilterProfileEnv3,memorylab::Param::FilterProfileLfo1,memorylab::Param::FilterResEnv3,memorylab::Param::FilterResLfo1};
 for(int part=0;part<4;++part)for(int i=0;i<4;++i){const float value=filterRouteValues[part][i]->load();if(value!=filterRoutePrevious[part][i]){synth.parameter(part,filterTargets[i],std::abs(value)<1e-6?0.:double(value));filterRoutePrevious[part][i]=value;}}
 for(int part=0;part<4;++part)for(std::size_t i=0;i<osc1PwmSpecs.size();++i){
  const float value=osc1PwmValues[part][i]->load();
  if(value==osc1PwmPrevious[part][i])continue;
  synth.parameter(part,osc1PwmSpecs[i].target,std::abs(value)<1e-6?0.:double(value));
  osc1PwmPrevious[part][i]=value;
 }
 for(int part=0;part<4;++part){
  const int value=postFilterAmpValues[part]->load()>=.5f?1:0;
  if(value==previousPostFilterAmp[part])continue;
  synth.parameter(part,memorylab::Param::PostFilterAmp,double(value));
  previousPostFilterAmp[part]=value;
 }
 for(int part=0;part<4;++part){
  const float value=stereoSpreadValues[part]->load();
  if(value==previousStereoSpread[part])continue;
  synth.parameter(part,memorylab::Param::StereoSpread,double(value));
  previousStereoSpread[part]=value;
 }
 for(int part=0;part<4;++part){
  const auto size=unisonSizeValues[part]->load();
  if(size!=previousUnisonSize[part]){
   synth.setUnisonSize(part,1<<juce::roundToInt(size));
   previousUnisonSize[part]=size;
  }
  const auto detune=unisonDetuneValues[part]->load();
  if(detune!=previousUnisonDetune[part]){
   synth.parameter(part,memorylab::Param::UnisonDetune,detune);
   previousUnisonDetune[part]=detune;
  }
 }
 for(int part=0;part<4;++part){
  for(int osc=0;osc<2;++osc){
   const auto& b=bankValues[part];
   synth.setSawShape(part,osc,{b[osc*3]->load(),b[osc*3+1]->load()*.01,b[osc*3+2]->load()*.01});
  }
  const auto extended=extendedLowPassValues[part]->load();
  if(extended!=previousExtendedLowPass[part]){
   synth.parameter(part,memorylab::Param::ExtendedLowPass,extended);
   previousExtendedLowPass[part]=extended;
  }
  const auto fade=env3Lfo1Values[part]->load();
  if(fade!=previousEnv3Lfo1[part]){
   synth.parameter(part,memorylab::Param::Env3Lfo1Depth,fade);
   previousEnv3Lfo1[part]=fade;
  }
  const auto timbre=mpeTimbreValues[part]->load();
  if(timbre!=previousMpeTimbre[part]){
   synth.parameter(part,memorylab::Param::MpeTimbreDepth,std::abs(timbre)<1e-6?0.:double(timbre));
   previousMpeTimbre[part]=timbre;
  }
  const auto depth=mpePressureValues[part]->load();
  if(depth==previousMpePressure[part])continue;
  synth.parameter(part,memorylab::Param::MpePressureDepth,std::abs(depth)<1e-6?0.:double(depth));
  previousMpePressure[part]=depth;
 }
 const bool lowerZone=mpePitchValue->load()>=.5f;
 if(lowerZone!=mpePitch){
  mpePitch=lowerZone;
  synth.setMpePitch(mpePitch);
  resetMemberInput();
  arps.reset();
 }
 updateRouting();
 synth.setAudition(mutedParts.load(),soloedParts.load(),disabledParts.load());
 const int count=audio.getNumSamples();
 auto* left=audio.getWritePointer(0);
 auto* right=audio.getNumChannels()>1?audio.getWritePointer(1):nullptr;
 int cursor=0;
 std::array<memorylab::PartArp,4> local{};
 for(int p=0;p<4;++p)local[p]=memorylab::PartArp::decode(partArps[p].load());
 memorylab::ArpPatterns rhythms;
 for(int p=0;p<4;++p)if(local[p].mode==memorylab::PartArp::Independent)rhythms[p]=patterns[p].load();
 arps.configure(synth,arpValues[0]->load()>=.5f,
  {memorylab::PartArp::Global,int(arpValues[3]->load()),int(arpValues[4]->load()),
   int(arpValues[5]->load()),int(arpValues[6]->load())},local,rhythms);
 clockBpm=arpValues[2]->load();bool hostTempo=false,playing=false;double hostBpm=0;
 double hostPpq=std::numeric_limits<double>::quiet_NaN();
 if(auto*hostPlayHead=getPlayHead())if(auto position=hostPlayHead->getPosition()){
  playing=position->getIsPlaying();
  if(auto bpm=position->getBpm())if(std::isfinite(*bpm)&&*bpm>=20&&*bpm<=400){hostBpm=*bpm;if(arpValues[1]->load()>=.5f){clockBpm=*bpm;hostTempo=true;}}
  if(playing&&hostBpm>0)if(auto ppq=position->getPpqPosition())hostPpq=*ppq;
 }
 const double motionBpm=hostBpm>0?hostBpm:values[38]->load();lfoTempo=float(motionBpm);lfoHasHostTempo=hostBpm>0;
 synth.dispatch({0,memorylab::EventKind::Parameter,0,motionBpm,0,memorylab::Param::LfoBpm});
 const double secondBpm=hostBpm>0?hostBpm:values[50]->load();lfo2Tempo=float(secondBpm);lfo2HasHostTempo=hostBpm>0;
 synth.dispatch({0,memorylab::EventKind::Parameter,0,secondBpm,0,memorylab::Param::Lfo2Bpm});
 const double fourthBpm=hostBpm>0?hostBpm:values[68]->load();lfo4Tempo=float(fourthBpm);lfo4HasHostTempo=hostBpm>0;
 synth.dispatch({0,memorylab::EventKind::Parameter,0,fourthBpm,0,memorylab::Param::Lfo4Bpm});
 const double thirdBpm=hostBpm>0?hostBpm:values[59]->load();lfo3Tempo=float(thirdBpm);lfo3HasHostTempo=hostBpm>0;
 synth.dispatch({0,memorylab::EventKind::Parameter,0,thirdBpm,0,memorylab::Param::Lfo3Bpm});
 for(int part=1;part<4;++part){
  const std::size_t indices[]{38,50,59,68};const memorylab::Param targets[]{memorylab::Param::LfoBpm,memorylab::Param::Lfo2Bpm,memorylab::Param::Lfo3Bpm,memorylab::Param::Lfo4Bpm};
  for(int i=0;i<4;++i){const float tempo=float(hostBpm>0?hostBpm:partValues[part-1][indices[i]]->load());synth.parameter(part,targets[i],tempo);if(editingPart.load()==part){if(i==0)lfoTempo=tempo;else if(i==1)lfo2Tempo=tempo;else if(i==2)lfo3Tempo=tempo;else lfo4Tempo=tempo;}}
 }
 for(int part=0;part<4;++part){
  const auto lane=motionLane(part);
  const auto fallback=(part==0?values[38]:partValues[part-1][38])->load();
  synth.setSawBanks(part,sawBanks[part].load());
  synth.setPlaying(part,memorylab::Playing::decode(playingModes[part].load()));
  synth.setIntervalGlide(part,intervalGlideMs[part].load());
  synth.setMotionLane(part,lane,hostBpm>0?hostBpm:fallback,hostPpq);
 }
 if(playing!=wasPlaying)arps.transport(synth,playing);
 wasPlaying=playing;arpTempo=float(clockBpm);arpHasHostTempo=hostTempo;
 keyboard.processNextMidiBuffer(events,0,count,true);
 for(const auto metadata:events){const int position=juce::jlimit(cursor,count,metadata.samplePosition);
  if(position>cursor)render(left+cursor,right?right+cursor:nullptr,position-cursor);
  midi(metadata.data,metadata.numBytes);cursor=position;
 }
 if(cursor<count)render(left+cursor,right?right+cursor:nullptr,count-cursor);
 for(int part=0;part<4;++part)motionPositions[part]=synth.layout()[part].voices?float(synth.motionLanePhase(part)):-1.f;
 arpStep=arps.position(0);
 for(int p=0;p<4;++p)localSteps[p]=arps.position(p+1);
 outputPeak.store(count>0?audio.getMagnitude(0,count):0);voiceCount.store(int(synth.activeVoices()));
 events.clear();
}
void MemoryLabProcessor::getStateInformation(juce::MemoryBlock& dest){
 auto copy=state.copyState();copy.setProperty("version",38,nullptr);
 copy.setProperty("patchTitle",patchTitle(),nullptr);
 if(auto xml=copy.createXml()){
  writePartArps(*xml);writeSawBanks(*xml);writePlaying(*xml);writeGlides(*xml);writeMotionLanes(*xml);writePartPlayback(*xml);copyXmlToBinary(*xml,dest);
 }
}
void MemoryLabProcessor::setStateInformation(const void*data,int size){if(size<=0||size>1024*1024)return;if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(state.state.getType())){
 std::array<int,4> styles{};
 if(xml->getIntAttribute("version")>=38&&!readMotionStyles(*xml,styles))return;
 for(int p=0;p<4;++p)xml->removeAttribute("motionStyle"+juce::String(p+1));
 std::array<std::uint64_t,4> lanes{};
 unsigned disabled=0;
 std::array<int,4> times{};
 std::array<int,4> modes{};
 std::array<int,4> banks{};
 std::array<int,4> local{};local.fill(defaultArp);
 memorylab::ArpPatterns rhythms;
 if(xml->getIntAttribute("version")>=36&&!readPatterns(*xml,rhythms))return;
 for(int p=0;p<4;++p)xml->removeAttribute("arpPattern"+juce::String(p+1));
 if(xml->getIntAttribute("version")>=35&&!readPartArps(*xml,local))return;
 for(int p=0;p<4;++p)xml->removeAttribute(partArpKey(p));
 if(xml->getIntAttribute("version")>=34&&!readSawBanks(*xml,banks))return;
 for(int p=0;p<4;++p)xml->removeAttribute(sawKey(p));
 if(!readPlaying(*xml,modes)||!readGlides(*xml,times)||!readMotionLanes(*xml,lanes)||!readPartPlayback(*xml,disabled))return;
 for(int p=0;p<4;++p)xml->removeAttribute(glideKey(p));
 for(int p=0;p<4;++p)xml->removeAttribute(playingKey(p));
 xml->removeAttribute("disabledParts");
 for(int part=0;part<4;++part)xml->removeAttribute("motionLane"+juce::String(part+1));
 const auto title=xml->getStringAttribute("patchTitle","Untitled").substring(0,255).replaceCharacters("\r\n\t","   ");
 xml->removeAttribute("patchTitle");
 auto incoming=juce::ValueTree::fromXml(*xml);
 // A missing new control in a legacy preset must take its original default,
 // rather than retaining a value edited in the current instance.
 for(std::size_t i=16;i<specs.size();++i)if(!incoming.getChildWithProperty("id",specs[i].id).isValid()){
  juce::ValueTree child("PARAM");child.setProperty("id",specs[i].id,nullptr);child.setProperty("value",float(specs[i].initial),nullptr);incoming.appendChild(child,nullptr);
 }
 for(const auto&s:arpSpecs)if(!incoming.getChildWithProperty("id",s.id).isValid()){
  juce::ValueTree child("PARAM");child.setProperty("id",s.id,nullptr);child.setProperty("value",s.initial,nullptr);incoming.appendChild(child,nullptr);
 }
 // Appended part/routing controls take defaults when absent in old host states.
 for(auto*base:getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(!incoming.getChildWithProperty("id",p->paramID).isValid()){
  juce::ValueTree child("PARAM");child.setProperty("id",p->paramID,nullptr);child.setProperty("value",p->convertFrom0to1(p->getDefaultValue()),nullptr);incoming.appendChild(child,nullptr);
 }
 state.replaceState(incoming);
 for(int p=0;p<4;++p)patterns[p].store(rhythms[p]);
 for(int p=0;p<4;++p)partArps[p]=local[p];
 for(int p=0;p<4;++p)sawBanks[p]=banks[p];
 for(int p=0;p<4;++p)playingModes[p]=modes[p];
 for(int part=0;part<4;++part){motionLanes[part]=lanes[part];motionStyles[part]=styles[part];}
 for(int p=0;p<4;++p)intervalGlideMs[p]=times[p];
 disabledParts=disabled;
 setPatchTitle(title.isEmpty()?"Untitled":title);
 ++navigationGeneration;
}}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new MemoryLabProcessor();}
