#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "filter-family.hpp"
#include "modern-filter.hpp"
#include "motion-lane.hpp"
#include "playing.hpp"

namespace memorylab {
constexpr double pi=3.14159265358979323846;
// Bipolar, note-retriggered modulation waveforms. Sine keeps the original math.
inline double lfoSample(double phase,int shape){
 phase-=std::floor(phase);
 switch(shape){
  case 1:return 1-4*std::abs(phase-.5); // triangle: -1, +1, -1
  case 2:return 2*phase-1; // rising saw; intentional reset at wrap
  case 3:return phase<.5?1.:-1.; // 50% pulse; intentional stepped modulation
  default:return std::sin(2*pi*phase);
 }
}
inline double syncedLfoHz(double bpm,int division){
 constexpr double beats[]{1.,.5,.25,.125,1./3,1./6};
 return std::clamp(bpm,20.,400.)/(60*beats[std::clamp(division,0,5)]);
}
struct EnvelopeSettings {double delay=0,attack=.02,hold=0,decay=.35,sustain=.15,release=.4;int curve=0;double timeScale=1;};
// Optional original contour model, not a measured CEM3310/Relic transfer law.
inline double envelopeCurveTail(double x){
 if(x<=0)return 1;if(x>=1)return 0;
 constexpr double floor=.006737946999085467;return (std::exp(-5*x)-floor)/(1-floor);
}
inline EnvelopeSettings effectiveEnvelopeSettings(EnvelopeSettings s){
 if(std::abs(s.timeScale-1)<1e-6)s.timeScale=1; // Canonical host-default roundtrip.
 if(s.timeScale!=1){auto scale=[&](double t){return t==0?0:std::clamp(t*s.timeScale,.0001,100.);};
  s.delay=scale(s.delay);s.attack=scale(s.attack);s.hold=scale(s.hold);s.decay=scale(s.decay);s.release=scale(s.release);
 }s.timeScale=1;return s;
}
inline double envelopeReleaseLevel(double start,double elapsed,const EnvelopeSettings&s){
 if(s.release<=0)return 0;
 return s.curve?start*envelopeCurveTail(elapsed/s.release):std::max(0.,start*(1-elapsed/s.release));
}
inline double envelopeLevel(double elapsed,const EnvelopeSettings&s){
 const double t=elapsed-s.delay;if(t<0)return 0;
 if(s.attack>0&&t<s.attack)return s.curve?-1.3*std::expm1(-1.466337068793427*t/s.attack):t/s.attack;
 if(t<s.attack+s.hold)return 1;
 if(s.decay>0&&t<s.attack+s.hold+s.decay){if(s.curve)return s.sustain+(1-s.sustain)*envelopeCurveTail((t-s.attack-s.hold)/s.decay);return 1-(1-s.sustain)*(t-s.attack-s.hold)/s.decay;}
 return s.sustain;
}
inline double lfoPolarity(double bipolar,double amount){return amount==0?bipolar:bipolar+(1-bipolar)*(.5*amount);}
// Zero-depth route leaves the original value/arithmetic untouched.
inline double filterRouteValue(double base,double envDepth,double lfoDepth,double env,double lfo,double low,double high,double motion=0){
 if(envDepth==0&&lfoDepth==0&&motion==0)return base;
 double offset=0;if(envDepth!=0)offset+=envDepth*env;if(lfoDepth!=0)offset+=lfoDepth*lfo;
 if(motion!=0)offset+=motion;
 return std::clamp(base+offset,low,high);
}
struct Parameters {
 std::array<double,4> filterRoutes{};
 std::array<double,4> lfoUnipolar{};
 std::array<double,6> osc1PwmDepth{};
 bool postFilterAmp=false;
 double stereoSpread=0,unisonDetune=12;
 double drive=5,depth=.8,recovery=250,detune=7,pulseWidth=.43,cutoff=1450,q=2.4,volume=.25,profile=1;
 bool retrigger=true;
 double lfoRate=4.5,pitchLfo=0,pwmLfo=0,cutoffLfo=0,filterEnvelope=0;
 double keyTrack=0,ampVelocity=1,filterVelocity=1;
 double pressureDepth=0,mpePressureDepth=0,mpeTimbreDepth=0,env3Lfo1Depth=0,voiceDrive=0,sawLevel=.42,pulseLevel=.28,osc2Interval=0,noiseLevel=0;
 int filterFamily=0,lfoShape=0,lfoDivision=2;
 bool lfoSync=false,lfoRetrigger=true;double lfoBpm=130;
 double lfo2Rate=.7,lfo2Pitch=0,lfo2Pwm=0,lfo2Cutoff=0,lfo2Bpm=130;
 int lfo2Shape=0,lfo2Division=2;bool lfo2Sync=false,lfo2Retrigger=true;
 double lfo3Rate=.35,lfo3Pitch=0,lfo3Pwm=0,lfo3Cutoff=0,lfo3Bpm=130;
 int lfo3Shape=0,lfo3Division=2;bool lfo3Sync=false,lfo3Retrigger=true;
 double lfo4Rate=1.1,lfo4Pitch=0,lfo4Pwm=0,lfo4Cutoff=0,lfo4Bpm=130;
 int lfo4Shape=0,lfo4Division=2;bool lfo4Sync=false,lfo4Retrigger=true;
 double modernEnabled=0,modernProfile=.5,modernBandwidth=1,extendedLowPass=0;
 double osc1PulseLevel=0,osc2SawLevel=0,osc1Width=.5;
 double lfoAmp=0,lfo2Amp=0,lfo3Amp=0,lfo4Amp=0,ampPitch=0,fltPitch=0,env3Pwm=0,env4Pwm=0;
 EnvelopeSettings env3Shape{0,.5,0,.35,.5,.5},env4Shape{0,.5,0,.35,.5,.5};
 double env3Pitch=0,env3Cutoff=0,env4Pitch=0,env4Cutoff=0;
 EnvelopeSettings ampEnvelope{0,.012,0,.18,.65,.5},filterEnvelopeShape{};
};
class MemoryDrive {
 double sr=48000,env=0,previous=0,dcX=0,dcY=0,d=5,dep=.8,rel=250;
public:
 void prepare(double rate){sr=rate;reset();}
 void reset(){env=previous=dcX=dcY=0;d=5;dep=.8;rel=250;}
 void clearSignal(){env=previous=dcX=dcY=0;}
 void prime(const Parameters&p){clearSignal();d=p.drive;dep=p.depth;rel=p.recovery;}
 double tick(double input,const Parameters& p){
  const double s=1-std::exp(-1/(sr*.02));
  d+=(p.drive-d)*s;dep+=(p.depth-dep)*s;rel+=(p.recovery-rel)*s;
  double out=0;
  for(int k=1;k<=4;++k){
   const double u=previous+(input-previous)*k/4,level=std::abs(u)/.25;
   const double c=std::exp(-1/(sr*4*(level>env?.005:rel*.001)));
   env=c*env+(1-c)*level;
   const double t=std::min(1.,d/2),fade=t*t*(3-2*t),v=u/(1+dep*fade*env);
   out+=d<1e-7?v:std::tanh(d*v)/d;
  }
  previous=input;out/=4;
  const double y=out-dcX+std::exp(-2*pi*8/sr)*dcY;dcX=out;dcY=y;
  return y;
 }
};
enum class EventKind {NoteOn,NoteOff,AllOff,Parameter,Sustain,PitchBend,ChannelPressure,AllSoundOff,ChannelAllOff,ChannelAllSoundOff,ResetMemberPressure,MemberTimbre};
enum class Param {Drive,Depth,Recovery,Detune,PulseWidth,Cutoff,Q,Volume,Retrigger,Profile,LfoRate,PitchLfo,PwmLfo,CutoffLfo,FilterEnvelope,PressureDepth,AmpDelay,AmpAttack,AmpHold,AmpDecay,AmpSustain,AmpRelease,FilterDelay,FilterAttack,FilterHold,FilterDecay,FilterSustain,FilterRelease,VoiceDrive,SawLevel,PulseLevel,Osc2Interval,NoiseLevel,FilterFamily,LfoShape,LfoSync,LfoDivision,LfoRetrigger,LfoBpm,KeyTrack,AmpVelocity,FilterVelocity,Lfo2Rate,Lfo2Pitch,Lfo2Pwm,Lfo2Cutoff,Lfo2Shape,Lfo2Sync,Lfo2Division,Lfo2Retrigger,Lfo2Bpm,Lfo3Rate,Lfo3Pitch,Lfo3Pwm,Lfo3Cutoff,Lfo3Shape,Lfo3Sync,Lfo3Division,Lfo3Retrigger,Lfo3Bpm,Lfo4Rate,Lfo4Pitch,Lfo4Pwm,Lfo4Cutoff,Lfo4Shape,Lfo4Sync,Lfo4Division,Lfo4Retrigger,Lfo4Bpm,Env3Delay,Env3Attack,Env3Hold,Env3Decay,Env3Sustain,Env3Release,Env3Pitch,Env3Cutoff,Env4Delay,Env4Attack,Env4Hold,Env4Decay,Env4Sustain,Env4Release,Env4Pitch,Env4Cutoff,LfoAmp,Lfo2Amp,Lfo3Amp,Lfo4Amp,AmpPitch,FltPitch,Env3Pwm,Env4Pwm,Osc1PulseLevel,Osc2SawLevel,Osc1Width,ModernEnabled,ModernProfile,ModernBandwidth,LfoUnipolar,Lfo2Unipolar,Lfo3Unipolar,Lfo4Unipolar,AmpCurve,AmpTimeScale,FilterCurve,FilterTimeScale,Env3Curve,Env3TimeScale,Env4Curve,Env4TimeScale,FilterProfileEnv3,FilterProfileLfo1,FilterResEnv3,FilterResLfo1,Osc1Lfo1Pwm,Osc1Lfo2Pwm,Osc1Lfo3Pwm,Osc1Lfo4Pwm,Osc1Env3Pwm,Osc1Env4Pwm,PostFilterAmp,StereoSpread,UnisonDetune,MpePressureDepth,MpeTimbreDepth,Env3Lfo1Depth,ExtendedLowPass};
struct Event {std::size_t offset=0;EventKind kind=EventKind::AllOff;int note=60;double value=0;int channel=0;Param parameter=Param::Drive;};
class ClassicFilter {
 double ic1=0,ic2=0;
public:
 void reset(){ic1=ic2=0;}
 double tick(double x,double sr,double cutoff,double q,double profile){
  const double g=std::tan(pi*cutoff/sr),k=1/q;
  const double hp=(x-ic2-(k+g)*ic1)/(1+g*(g+k));
  const double bp=g*hp+ic1,lp=g*bp+ic2;
  ic1=2*bp-ic1;ic2=2*lp-ic2;
  // Linear HP -> (HP+LP) notch -> LP blend. Shared state, no path restart.
  const double highWeight=profile<=.5?1:2-2*profile;
  const double lowWeight=profile<=.5?2*profile:1;
  return highWeight*hp+lowWeight*lp;
 }
};
class FilterEnvelope {
 bool gate=false;double time=0,value=0,step=0,releaseStart=0,releaseElapsed=0;
 EnvelopeSettings settings{};
public:
 void noteOn(const EnvelopeSettings& next=EnvelopeSettings{}){settings=effectiveEnvelopeSettings(next);gate=true;time=value=step=releaseStart=releaseElapsed=0;}
 void noteOff(double sr){gate=false;releaseStart=value;releaseElapsed=0;if(settings.release==0){value=step=0;}else step=value/(sr*settings.release);}
 double tick(double sr){
  if(gate){time+=1/sr;value=envelopeLevel(time,settings);}
  else if(settings.curve){releaseElapsed+=1/sr;value=envelopeReleaseLevel(releaseStart,releaseElapsed,settings);}
  else value=std::max(0.,value-step);
  return value;
 }
};
inline double blep(double t,double dt){
 if(t<dt){t/=dt;return t+t-t*t-1;}
 if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}
 return 0;
}
inline double sawSample(double phase,double dt){return 2*phase-1-blep(phase,dt);}
inline double pulseSample(double phase,double dt,double width){
 double shifted=phase-width;if(shifted<0)shifted+=1;
 return (phase<width?1.:-1.)+blep(phase,dt)-blep(shifted,dt)-(2*width-1);
}
// Original Fourier mip bank. Construct during prepare, never on the audio thread.
class OscillatorBank {
 static constexpr int size=4096,levels=10;
 std::array<std::array<float,size>,levels> tables{};
 bool ready=false;
 double lookup(int level,double phase)const{
  phase-=std::floor(phase);const double index=phase*size;const int i=int(index);const double t=index-i;
  return tables[level][i]*(1-t)+tables[level][(i+1)%size]*t;
 }
public:
 void prepare(){if(ready)return;
  for(int i=0;i<size;++i){double sum=0;int level=0;
   for(int h=1;h<=512;++h){sum-=2*std::sin(2*pi*h*i/size)/(pi*h);
    if(h==(1<<level)){tables[level][i]=float(sum);++level;}
   }
  }ready=true;
 }
 double saw(double phase,double dt)const{
  const double allowed=std::max(1.,.45/dt),octave=std::log2(allowed);
  const int level=std::min(levels-1,int(octave));
  if(level==0)return lookup(0,phase);
  const double blend=std::clamp(octave-level,0.,1.);
  // Both banks used are below the frequency guard. Blend continuously across
  // harmonic-count boundaries; highest bank stays fixed after its fade-in.
  return lookup(level-1,phase)*(1-blend)+lookup(level,phase)*blend;
 }
 // Study path only. Keep the prepared bank alive and stationary. Refresh
 // the view whenever dt changes. The caller wraps phase into [0,1).
 struct FixedSaw {
  const float* low;
  const float* high;
  double blend;
  double sample(double phase)const{
   const double index=phase*size;
   const int i=int(index),j=(i+1)%size;
   const double t=index-i,u=1-t;
   const double a=low[i]*u+low[j]*t;
   const double b=high[i]*u+high[j]*t;
   return a*(1-blend)+b*blend;
  }
 };
 FixedSaw fixedSaw(double dt)const & {
  const double octave=std::log2(std::max(1.,.45/dt));
  const int level=std::min(levels-1,int(octave));
  const auto* high=tables[level].data();
  if(level==0)return {high,high,0};
  return {tables[level-1].data(),high,std::clamp(octave-level,0.,1.)};
 }
 FixedSaw fixedSaw(double)const && = delete;
 double pulse(double phase,double dt,double width)const{return saw(phase-width,dt)-saw(phase,dt);}
};
// The central saw retains the original phase. Satellites use a symmetric
// +/-18-cent spread. Cache only identical increments; pitch remains audio-rate.
// Shape is independent of the 1/7/9 count, which is latched at note-on.
struct SawShape {
 double width=18,balance=0,curve=0;
 double cents(int pair,int pairs)const{
  const double x=double(pair)/pairs;
  return width*(x-curve*x*(1-x));
 }
};
struct SawStack {
 double balance=0,targetBalance=0,balanceStep=0;
 int remaining=0;
 int extra=0;
 double lastStep=-1;
 const OscillatorBank* owner=nullptr;
 std::array<double,8> phases{},steps{},ratios{};
 std::array<OscillatorBank::FixedSaw,8> views{};
 void tune(SawShape shape){
  lastStep=-1;
  for(int i=0;i<extra;++i){
   const double octaves=(i%2?1.:-1.)*shape.cents(1+i/2,extra/2)/1200;
   ratios[i]=std::exp2(octaves);
  }
 }
 void reshape(SawShape shape,double rate,bool retune){
  if(!extra)return;
  if(retune)tune(shape);
  if(targetBalance!=shape.balance){
   targetBalance=shape.balance;
   remaining=std::max(1,int(.005*rate));
   balanceStep=(targetBalance-balance)/remaining;
  }
 }
 void start(int code,double phase,SawShape shape={}){
  extra=code==1?6:code==2?8:0;
  balance=targetBalance=shape.balance;
  remaining=0;
  tune(shape);
  for(int i=0;i<extra;++i){
   const double p=phase+(i+1)*.61803398875;
   phases[i]=p-std::floor(p);
  }
 }
 double sample(const OscillatorBank& bank,double phase,double dt){
  double sum=bank.saw(phase,dt);
  if(!extra)return sum;
  if(dt!=lastStep||owner!=&bank){
   lastStep=dt;owner=&bank;
   for(int i=0;i<extra;++i){
    steps[i]=std::min(.45,dt*ratios[i]);
    views[i]=bank.fixedSaw(steps[i]);
   }
  }
  const double middle=sum;
  for(int i=0;i<extra;++i){
   sum+=views[i].sample(phases[i]);
   phases[i]+=steps[i];if(phases[i]>=1)phases[i]-=1;
  }
  if(remaining>0){
   balance+=balanceStep;
   if(--remaining==0)balance=targetBalance;
  }
  const double equal=sum/(extra+1);
  if(balance==0)return equal;
  if(balance==1)return middle;
  // Crossfade toward the centre or the mean of all side saws.
  const double end=balance>0?middle:(sum-middle)/extra;
  return equal+std::abs(balance)*(end-equal);
 }
};
struct Voice {
 SawStack saw1,saw2;
 double keyPitch=0,keyStep=0;
 int keySamples=0;
 double stackPosition=0,stackGain=1,releasedMemberBend=0,releasedMemberPressure=0,releasedMemberTimbre=0;
 std::uint32_t noiseState=1;
 bool active=false,gate=false,postFilterAmp=false;int note=0,channel=0;std::uint64_t age=0;
 double phase1=0,phase2=.17,env=0,velocity=0,elapsed=0,releaseStep=0;
 ClassicFilter filter;
 FilterFamily extendedFilter;
 ModernFilter modernFilter;bool modernRunning=false;
#if MEMORYLAB_EXPERIMENTAL_FILTER_FAMILY
 StudyFilterFamily studyFilter;
#endif
 FilterEnvelope filterEnv,ampEnv,env3,env4;double lfoPhase=0,lfo2Phase=0,lfo3Phase=0,lfo4Phase=0;
 bool keyDown=false;double lastOutput=0,transitionValue=0;int transitionLeft=0;
};
class Synth {
 int sawBanks=0;
 std::array<SawShape,2> sawShapes{};
 MotionLane motionLane;
 int intervalGlideMs=20;
 double intervalStep=1;
 double motionPhase=0,motionIncrement=0,motionValue=0;
 bool motionWaiting=false;
#if MEMORYLAB_EXPERIMENTAL_FILTER_FAMILY
 int studyFilterMode=0;
#endif
#if MEMORYLAB_EXPERIMENTAL_NOISE
 double studyNoiseLevel=0;bool studyNoiseSolo=false;
#endif
#if MEMORYLAB_EXPERIMENTAL_OSCILLATOR_MIX
 double studySawLevel=.42,studyPulseLevel=.28,studyInterval=0;
#endif
#if MEMORYLAB_EXPERIMENTAL_VOICE_DRIVE
 bool studyDriveEnabled=false;double studyDriveGain=1;std::uint64_t studyClipped=0;
#endif
 double sr=48000,freeLfoPhase=0,freeLfo2Phase=0,freeLfo3Phase=0,freeLfo4Phase=0;std::uint64_t clock=0;std::array<Voice,8> voices{};MemoryDrive memory,wideLeft,wideRight;
 bool wideRunning=false;
 bool needsStartup=true;
 void clearMix(){memory.clearSignal();wideRunning=false;}
 Parameters target{},current{};OscillatorBank bank;
 double voiceDriveGain=1,voiceDriveMix=0;
 std::array<double,3> filterWeights{};
 std::array<bool,16> sustain{};
 bool mpePitch=false;
 std::array<double,16> bend{},bendTarget{},pressure{},pressureTarget{};
 std::array<double,16> memberPressure{},memberPressureTarget{},memberTimbre{},memberTimbreTarget{};
 void release(Voice& v){v.gate=false;v.ampEnv.noteOff(sr);v.filterEnv.noteOff(sr);v.env3.noteOff(sr);v.env4.noteOff(sr);}
 void apply(const Event& e){
  if(e.kind==EventKind::Parameter){
   if(!std::isfinite(e.value))return;
   switch(e.parameter){
    case Param::Drive:target.drive=std::clamp(e.value,0.,12.);break;
    case Param::Depth:target.depth=std::clamp(e.value,0.,1.5);break;
    case Param::Recovery:target.recovery=std::clamp(e.value,50.,400.);break;
    case Param::Detune:target.detune=std::clamp(e.value,-30.,30.);break;
    case Param::PulseWidth:target.pulseWidth=std::clamp(e.value,.1,.9);break;
    case Param::Cutoff:target.cutoff=std::clamp(e.value,30.,std::min(18000.,sr*.4));break;
    case Param::Q:target.q=std::clamp(e.value,.5,8.);break;
    case Param::Volume:target.volume=std::clamp(e.value,0.,.8);break;
    case Param::Retrigger:target.retrigger=e.value>=.5;break;
    case Param::Profile:target.profile=std::clamp(e.value,0.,1.);break;
    case Param::LfoRate:target.lfoRate=std::clamp(e.value,.05,20.);break;
    case Param::PitchLfo:target.pitchLfo=std::clamp(e.value,-50.,50.);break;
    case Param::PwmLfo:target.pwmLfo=std::clamp(e.value,-.35,.35);break;
    case Param::CutoffLfo:target.cutoffLfo=std::clamp(e.value,-2.,2.);break;
    case Param::FilterEnvelope:target.filterEnvelope=std::clamp(e.value,-4.,4.);break;
    case Param::Env3Lfo1Depth:target.env3Lfo1Depth=std::clamp(e.value,0.,1.);break;
    case Param::MpeTimbreDepth:target.mpeTimbreDepth=std::clamp(e.value,-2.,2.);break;
    case Param::MpePressureDepth:target.mpePressureDepth=std::clamp(e.value,-2.,2.);break;
    case Param::PressureDepth:target.pressureDepth=std::clamp(e.value,-2.,2.);break;
    case Param::Osc1PulseLevel:target.osc1PulseLevel=std::clamp(e.value,0.0,1.0);break;
    case Param::Osc2SawLevel:target.osc2SawLevel=std::clamp(e.value,0.0,1.0);break;
    case Param::ModernEnabled:target.modernEnabled=e.value>=.5?1.:0.;break;
    case Param::ModernProfile:target.modernProfile=std::clamp(e.value,0.,1.);break;
    case Param::ModernBandwidth:target.modernBandwidth=std::clamp(e.value,.25,4.);break;
    case Param::ExtendedLowPass:target.extendedLowPass=e.value>=.5?1.:0.;break;
    case Param::Osc1Width:target.osc1Width=std::clamp(e.value,0.1,0.9);break;
    case Param::LfoAmp:target.lfoAmp=std::clamp(e.value,-1.,1.);break;
    case Param::Lfo2Amp:target.lfo2Amp=std::clamp(e.value,-1.,1.);break;
    case Param::Lfo3Amp:target.lfo3Amp=std::clamp(e.value,-1.,1.);break;
    case Param::Lfo4Amp:target.lfo4Amp=std::clamp(e.value,-1.,1.);break;
    case Param::AmpPitch:target.ampPitch=std::clamp(e.value,-1200.,1200.);break;
    case Param::FltPitch:target.fltPitch=std::clamp(e.value,-1200.,1200.);break;
    case Param::Env3Pwm:target.env3Pwm=std::clamp(e.value,-0.35,0.35);break;
    case Param::Env4Pwm:target.env4Pwm=std::clamp(e.value,-0.35,0.35);break;
    case Param::Env3Delay:target.env3Shape.delay=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::Env3Attack:target.env3Shape.attack=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env3Hold:target.env3Shape.hold=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::Env3Decay:target.env3Shape.decay=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env3Sustain:target.env3Shape.sustain=std::clamp(e.value,0.,1.);break;
    case Param::Env3Release:target.env3Shape.release=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env3Pitch:target.env3Pitch=std::clamp(e.value,-1200.,1200.);break;
    case Param::Env3Cutoff:target.env3Cutoff=std::clamp(e.value,-4.,4.);break;
    case Param::Env4Delay:target.env4Shape.delay=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::Env4Attack:target.env4Shape.attack=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env4Hold:target.env4Shape.hold=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::Env4Decay:target.env4Shape.decay=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env4Sustain:target.env4Shape.sustain=std::clamp(e.value,0.,1.);break;
    case Param::Env4Release:target.env4Shape.release=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::Env4Pitch:target.env4Pitch=std::clamp(e.value,-1200.,1200.);break;
    case Param::Env4Cutoff:target.env4Cutoff=std::clamp(e.value,-4.,4.);break;
    case Param::AmpDelay:target.ampEnvelope.delay=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::AmpAttack:target.ampEnvelope.attack=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::AmpHold:target.ampEnvelope.hold=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::AmpDecay:target.ampEnvelope.decay=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::AmpSustain:target.ampEnvelope.sustain=std::clamp(e.value,0.,1.);break;
    case Param::AmpRelease:target.ampEnvelope.release=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::FilterDelay:target.filterEnvelopeShape.delay=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::FilterAttack:target.filterEnvelopeShape.attack=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::FilterHold:target.filterEnvelopeShape.hold=std::clamp(e.value,0.,5000.)/1000.;break;
    case Param::FilterDecay:target.filterEnvelopeShape.decay=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::FilterSustain:target.filterEnvelopeShape.sustain=std::clamp(e.value,0.,1.);break;
    case Param::FilterRelease:target.filterEnvelopeShape.release=std::clamp(e.value,0.,10000.)/1000.;break;
    case Param::VoiceDrive:target.voiceDrive=std::clamp(e.value,0.,24.);break;
    case Param::SawLevel:target.sawLevel=std::clamp(e.value,0.,1.);break;
    case Param::PulseLevel:target.pulseLevel=std::clamp(e.value,0.,1.);break;
    case Param::Osc2Interval:target.osc2Interval=std::clamp(std::round(e.value),-24.,24.);break;
    case Param::NoiseLevel:target.noiseLevel=std::clamp(e.value,0.,1.);break;
    case Param::FilterFamily:target.filterFamily=int(std::clamp(std::round(e.value),0.,3.));break;
    case Param::FilterProfileEnv3:target.filterRoutes[0]=std::clamp(e.value,-1.,1.);break;
    case Param::FilterProfileLfo1:target.filterRoutes[1]=std::clamp(e.value,-1.,1.);break;
    case Param::FilterResEnv3:target.filterRoutes[2]=std::clamp(e.value,-7.5,7.5);break;
    case Param::FilterResLfo1:target.filterRoutes[3]=std::clamp(e.value,-7.5,7.5);break;
    case Param::Osc1Lfo1Pwm:case Param::Osc1Lfo2Pwm:case Param::Osc1Lfo3Pwm:
    case Param::Osc1Lfo4Pwm:case Param::Osc1Env3Pwm:case Param::Osc1Env4Pwm:
     target.osc1PwmDepth[static_cast<int>(e.parameter)-static_cast<int>(Param::Osc1Lfo1Pwm)]=
      std::clamp(e.value,-.35,.35);
     break;
    case Param::PostFilterAmp:target.postFilterAmp=e.value>=.5;break;
    case Param::UnisonDetune:target.unisonDetune=std::clamp(e.value,0.,50.);break;
    case Param::StereoSpread:target.stereoSpread=std::clamp(e.value,0.,1.);break;
    case Param::AmpCurve:target.ampEnvelope.curve=e.value>=.5?1:0;break;
    case Param::AmpTimeScale:target.ampEnvelope.timeScale=std::clamp(e.value,.01,20.);break;
    case Param::FilterCurve:target.filterEnvelopeShape.curve=e.value>=.5?1:0;break;
    case Param::FilterTimeScale:target.filterEnvelopeShape.timeScale=std::clamp(e.value,.01,20.);break;
    case Param::Env3Curve:target.env3Shape.curve=e.value>=.5?1:0;break;
    case Param::Env3TimeScale:target.env3Shape.timeScale=std::clamp(e.value,.01,20.);break;
    case Param::Env4Curve:target.env4Shape.curve=e.value>=.5?1:0;break;
    case Param::Env4TimeScale:target.env4Shape.timeScale=std::clamp(e.value,.01,20.);break;
    case Param::LfoUnipolar:target.lfoUnipolar[0]=e.value>=.5?1.:0.;break;
case Param::Lfo2Unipolar:target.lfoUnipolar[1]=e.value>=.5?1.:0.;break;
case Param::Lfo3Unipolar:target.lfoUnipolar[2]=e.value>=.5?1.:0.;break;
case Param::Lfo4Unipolar:target.lfoUnipolar[3]=e.value>=.5?1.:0.;break;
    case Param::LfoShape:target.lfoShape=int(std::clamp(std::round(e.value),0.,3.));break;
    case Param::LfoSync:target.lfoSync=e.value>=.5;break;
    case Param::LfoDivision:target.lfoDivision=int(std::clamp(std::round(e.value),0.,5.));break;
    case Param::LfoRetrigger:target.lfoRetrigger=e.value>=.5;break;
    case Param::LfoBpm:target.lfoBpm=std::clamp(e.value,20.,400.);break;
    case Param::KeyTrack:target.keyTrack=std::clamp(e.value,0.,1.);break;
    case Param::AmpVelocity:target.ampVelocity=std::clamp(e.value,0.,1.);break;
    case Param::FilterVelocity:target.filterVelocity=std::clamp(e.value,0.,1.);break;
    case Param::Lfo2Rate:target.lfo2Rate=std::clamp(e.value,.05,20.);break;
    case Param::Lfo2Pitch:target.lfo2Pitch=std::clamp(e.value,-50.,50.);break;
    case Param::Lfo2Pwm:target.lfo2Pwm=std::clamp(e.value,-.35,.35);break;
    case Param::Lfo2Cutoff:target.lfo2Cutoff=std::clamp(e.value,-2.,2.);break;
    case Param::Lfo2Shape:target.lfo2Shape=int(std::clamp(std::round(e.value),0.,3.));break;
    case Param::Lfo2Sync:target.lfo2Sync=e.value>=.5;break;
    case Param::Lfo2Division:target.lfo2Division=int(std::clamp(std::round(e.value),0.,5.));break;
    case Param::Lfo2Retrigger:target.lfo2Retrigger=e.value>=.5;break;
    case Param::Lfo2Bpm:target.lfo2Bpm=std::clamp(e.value,20.,400.);break;
    case Param::Lfo3Rate:target.lfo3Rate=std::clamp(e.value,.05,20.);break;
    case Param::Lfo3Pitch:target.lfo3Pitch=std::clamp(e.value,-50.,50.);break;
    case Param::Lfo3Pwm:target.lfo3Pwm=std::clamp(e.value,-.35,.35);break;
    case Param::Lfo3Cutoff:target.lfo3Cutoff=std::clamp(e.value,-2.,2.);break;
    case Param::Lfo3Shape:target.lfo3Shape=int(std::clamp(std::round(e.value),0.,3.));break;
    case Param::Lfo3Sync:target.lfo3Sync=e.value>=.5;break;
    case Param::Lfo3Division:target.lfo3Division=int(std::clamp(std::round(e.value),0.,5.));break;
    case Param::Lfo3Retrigger:target.lfo3Retrigger=e.value>=.5;break;
    case Param::Lfo3Bpm:target.lfo3Bpm=std::clamp(e.value,20.,400.);break;
    case Param::Lfo4Rate:target.lfo4Rate=std::clamp(e.value,.05,20.);break;
    case Param::Lfo4Pitch:target.lfo4Pitch=std::clamp(e.value,-50.,50.);break;
    case Param::Lfo4Pwm:target.lfo4Pwm=std::clamp(e.value,-.35,.35);break;
    case Param::Lfo4Cutoff:target.lfo4Cutoff=std::clamp(e.value,-2.,2.);break;
    case Param::Lfo4Shape:target.lfo4Shape=int(std::clamp(std::round(e.value),0.,3.));break;
    case Param::Lfo4Sync:target.lfo4Sync=e.value>=.5;break;
    case Param::Lfo4Division:target.lfo4Division=int(std::clamp(std::round(e.value),0.,5.));break;
    case Param::Lfo4Retrigger:target.lfo4Retrigger=e.value>=.5;break;
    case Param::Lfo4Bpm:target.lfo4Bpm=std::clamp(e.value,20.,400.);break;
   }return;
  }
  if(e.kind==EventKind::AllOff){sustain.fill(false);for(auto& v:voices)if(v.active){liftKey(v);release(v);}return;}
  if(e.kind==EventKind::AllSoundOff){voices={};sustain.fill(false);clearMix();return;}
  if(e.channel<0||e.channel>15||!std::isfinite(e.value))return;
  if(e.kind==EventKind::ChannelAllOff){sustain[e.channel]=false;for(auto&v:voices)if(v.active&&v.channel==e.channel){liftKey(v);release(v);}return;}
  if(e.kind==EventKind::ChannelAllSoundOff){sustain[e.channel]=false;bool any=false;for(auto&v:voices){if(v.channel==e.channel)v=Voice{};any|=v.active;}if(!any)clearMix();return;}
  if(e.kind==EventKind::Sustain){const bool down=e.value>=.5;sustain[e.channel]=down;
   if(!down)for(auto&v:voices)if(v.active&&v.channel==e.channel&&!v.keyDown&&v.gate)release(v);return;}
  if(e.kind==EventKind::PitchBend){bendTarget[e.channel]=std::clamp(e.value,-1.,1.);return;}
  if(e.kind==EventKind::MemberTimbre){
   if(mpePitch&&e.channel!=0)memberTimbreTarget[e.channel]=std::clamp(e.value,-1.,1.);
   return;
  }
  if(e.kind==EventKind::ResetMemberPressure){memberPressureTarget[e.channel]=0;return;}
  if(e.kind==EventKind::ChannelPressure){
   pressureTarget[e.channel]=std::clamp(e.value,0.,1.);
   if(mpePitch&&e.channel!=0)memberPressureTarget[e.channel]=pressureTarget[e.channel];
   return;
  }
  if(e.kind!=EventKind::NoteOn&&e.kind!=EventKind::NoteOff)return;
  if(e.note<0||e.note>127||e.channel<0||e.channel>15||!std::isfinite(e.value))return;
  if(e.kind==EventKind::NoteOff||(e.kind==EventKind::NoteOn&&e.value<=0)){
   for(auto& v:voices)if(v.active&&v.note==e.note&&v.channel==e.channel&&v.keyDown){liftKey(v);if(!sustain[e.channel])release(v);}return;
  }
  Voice* chosen=nullptr;
  for(auto& v:voices)if(v.active&&v.note==e.note&&v.channel==e.channel){chosen=&v;break;}
  if(!chosen)for(auto& v:voices)if(!v.active){chosen=&v;break;}
  if(!chosen)for(auto&v:voices)if(!v.gate&&(!chosen||v.env<chosen->env))chosen=&v;
  if(!chosen)chosen=&*std::min_element(voices.begin(),voices.end(),[](const Voice&a,const Voice&b){return a.age<b.age;});
  startVoice(chosen,e);
 }
 void liftKey(Voice& voice){
  if(mpePitch&&voice.keyDown){
   voice.releasedMemberBend=bend[voice.channel];
   voice.releasedMemberPressure=memberPressure[voice.channel];
   voice.releasedMemberTimbre=memberTimbre[voice.channel];
  }
  voice.keyDown=false;
 }
 // An edit after a note-on is live even when both events share sample zero.
 void beginPlayback(){
  if(needsStartup){primeParameters(true);needsStartup=false;}
 }
 void startVoice(Voice* chosen,const Event&e){
  beginPlayback();
  if(motionLane.enabled&&motionLane.restartOnNote){motionPhase=0;motionWaiting=false;}
  if(mpePitch&&e.channel!=0&&heldVoices(e.channel)==0){
   bend[e.channel]=bendTarget[e.channel];
   memberPressure[e.channel]=memberPressureTarget[e.channel];
   memberTimbre[e.channel]=memberTimbreTarget[e.channel];
  }
  const double phase1=chosen->phase1,phase2=chosen->phase2;
  const bool replacing=chosen->active;const double oldOutput=chosen->lastOutput;
  *chosen=Voice{};chosen->active=chosen->gate=true;chosen->note=e.note;chosen->keyPitch=e.note;chosen->channel=e.channel;
  chosen->postFilterAmp=target.postFilterAmp;
  chosen->velocity=std::clamp(e.value,0.,1.);chosen->age=++clock;
  chosen->noiseState=std::uint32_t(chosen->age)*747796405u+std::uint32_t(e.note+128*e.channel+1)*2891336453u;
  if(!chosen->noiseState)chosen->noiseState=1;
  chosen->filterEnv.noteOn(target.filterEnvelopeShape);chosen->ampEnv.noteOn(target.ampEnvelope);chosen->env3.noteOn(target.env3Shape);chosen->env4.noteOn(target.env4Shape);
  chosen->keyDown=true;if(replacing){chosen->transitionLeft=int(sr*.005);chosen->transitionValue=oldOutput;}
  if(!target.retrigger){chosen->phase1=phase1;chosen->phase2=phase2;}
  chosen->saw1.start(sawBanks%3,chosen->phase1,sawShapes[0]);
  chosen->saw2.start(sawBanks/3,chosen->phase2,sawShapes[1]);
 }
 double voiceTick(Voice& v){
  const double phase=target.lfoRetrigger?v.lfoPhase:freeLfoPhase;
  const double rawLfo=target.lfoShape==0?std::sin(2*pi*phase):lfoSample(phase,target.lfoShape),filterEnv=v.filterEnv.tick(sr);
  const double env3=v.env3.tick(sr);
  const double lfo1Gain=1-current.env3Lfo1Depth*(1-std::clamp(env3,0.,1.));
  const double lfo=lfoPolarity(rawLfo,current.lfoUnipolar[0])*lfo1Gain;
  v.lfoPhase+=(target.lfoSync?syncedLfoHz(target.lfoBpm,target.lfoDivision):current.lfoRate)/sr;v.lfoPhase-=std::floor(v.lfoPhase);
  const double phase2=target.lfo2Retrigger?v.lfo2Phase:freeLfo2Phase;
  const bool active2=current.lfo2Pitch!=0||current.lfo2Pwm!=0||current.lfo2Cutoff!=0||current.lfo2Amp!=0||current.osc1PwmDepth[1]!=0;
  const double rawLfo2=active2?lfoSample(phase2,target.lfo2Shape):0;
  const double lfo2=active2?lfoPolarity(rawLfo2,current.lfoUnipolar[1]):0;
  v.lfo2Phase+=(target.lfo2Sync?syncedLfoHz(target.lfo2Bpm,target.lfo2Division):current.lfo2Rate)/sr;v.lfo2Phase-=std::floor(v.lfo2Phase);
  const double phase3=target.lfo3Retrigger?v.lfo3Phase:freeLfo3Phase;
  const bool active3=current.lfo3Pitch!=0||current.lfo3Pwm!=0||current.lfo3Cutoff!=0||current.lfo3Amp!=0||current.osc1PwmDepth[2]!=0;
  const double rawLfo3=active3?lfoSample(phase3,target.lfo3Shape):0;
  const double lfo3=active3?lfoPolarity(rawLfo3,current.lfoUnipolar[2]):0;
  v.lfo3Phase+=(target.lfo3Sync?syncedLfoHz(target.lfo3Bpm,target.lfo3Division):current.lfo3Rate)/sr;v.lfo3Phase-=std::floor(v.lfo3Phase);
  const double phase4=target.lfo4Retrigger?v.lfo4Phase:freeLfo4Phase;
  const bool active4=current.lfo4Pitch!=0||current.lfo4Pwm!=0||current.lfo4Cutoff!=0||current.lfo4Amp!=0||current.osc1PwmDepth[3]!=0;
  const double rawLfo4=active4?lfoSample(phase4,target.lfo4Shape):0;
  const double lfo4=active4?lfoPolarity(rawLfo4,current.lfoUnipolar[3]):0;
  v.lfo4Phase+=(target.lfo4Sync?syncedLfoHz(target.lfo4Bpm,target.lfo4Division):current.lfo4Rate)/sr;v.lfo4Phase-=std::floor(v.lfo4Phase);
  const double env4=v.env4.tick(sr),ampContour=v.ampEnv.tick(sr);
  double pitch=current.pitchLfo*lfo+200*bend[v.channel];
  if(mpePitch&&v.channel!=0){
   const double memberBend=v.keyDown?bend[v.channel]:v.releasedMemberBend;
   pitch=current.pitchLfo*lfo+200*bend[0]+4800*memberBend;
  }
  if(current.lfo2Pitch!=0)pitch+=current.lfo2Pitch*lfo2;if(current.lfo3Pitch!=0)pitch+=current.lfo3Pitch*lfo3;if(current.lfo4Pitch!=0)pitch+=current.lfo4Pitch*lfo4;
  if(current.env3Pitch!=0)pitch+=current.env3Pitch*env3;
  if(current.env4Pitch!=0)pitch+=current.env4Pitch*env4;
  if(current.ampPitch!=0)pitch+=current.ampPitch*ampContour;
  if(current.fltPitch!=0)pitch+=current.fltPitch*filterEnv;
  if(v.stackPosition!=0)pitch+=v.stackPosition*current.unisonDetune;
  if(v.keySamples>0){
   if(--v.keySamples==0)v.keyPitch=v.note;
   else v.keyPitch+=v.keyStep;
  }
  const double f=440*std::exp2((v.keyPitch-69)/12.)*std::exp2(pitch/1200),dt=std::min(.45,f/sr);
#if MEMORYLAB_EXPERIMENTAL_OSCILLATOR_MIX
  const double dt2=std::min(.45,f*std::exp2(studyInterval/12.+current.detune/1200)/sr);
#else
  const double dt2=std::min(.45,f*std::exp2(current.osc2Interval/12.+current.detune/1200)/sr);
#endif
  double saw=v.saw1.sample(bank,v.phase1,dt);
  double width=current.pulseWidth+current.pwmLfo*lfo;if(current.lfo2Pwm!=0)width+=current.lfo2Pwm*lfo2;if(current.lfo3Pwm!=0)width+=current.lfo3Pwm*lfo3;if(current.lfo4Pwm!=0)width+=current.lfo4Pwm*lfo4;
  if(current.env3Pwm!=0)width+=current.env3Pwm*env3;
  if(current.env4Pwm!=0)width+=current.env4Pwm*env4;
  double pulse=bank.pulse(v.phase2,dt2,std::clamp(width,.1,.9));
  double pulse1=0;
  if(current.osc1PulseLevel>0){
   const std::array<double,6> sources{lfo,lfo2,lfo3,lfo4,env3,env4};
   double width1=current.osc1Width;
   for(std::size_t route=0;route<sources.size();++route)
    if(current.osc1PwmDepth[route]!=0)width1+=current.osc1PwmDepth[route]*sources[route];
   pulse1=bank.pulse(v.phase1,dt,std::clamp(width1,.1,.9));
  }
  const double saw2=(current.osc2SawLevel>0||v.saw2.extra)?v.saw2.sample(bank,v.phase2,dt2):0;
  v.phase1+=dt;v.phase1-=std::floor(v.phase1);v.phase2+=dt2;v.phase2-=std::floor(v.phase2);
  v.env=ampContour;if(!v.gate&&v.env<1e-8){v.active=false;return 0;}
  const double ampVelocity=current.ampVelocity==1?v.velocity:1-current.ampVelocity+current.ampVelocity*v.velocity;
  const double filterVelocity=current.filterVelocity==1?v.velocity:1-current.filterVelocity+current.filterVelocity*v.velocity;
  const double sourceEnvelope=v.postFilterAmp?1.:v.env;
  const double sourceVelocity=v.postFilterAmp?1.:ampVelocity;
#if MEMORYLAB_EXPERIMENTAL_OSCILLATOR_MIX
  double x=(studySawLevel*saw+studyPulseLevel*pulse)*sourceEnvelope*sourceVelocity;
#else
  double x=(current.sawLevel*saw+current.pulseLevel*pulse)*sourceEnvelope*sourceVelocity;
#endif
  if(current.osc1PulseLevel>0)x+=current.osc1PulseLevel*pulse1*sourceEnvelope*sourceVelocity;
  if(current.osc2SawLevel>0)x+=current.osc2SawLevel*saw2*sourceEnvelope*sourceVelocity;
#if MEMORYLAB_EXPERIMENTAL_NOISE
  const double noiseLevel=studyNoiseLevel;if(studyNoiseSolo)x=0;
#else
  const double noiseLevel=current.noiseLevel;
#endif
  if(noiseLevel>0){auto&state=v.noiseState;state^=state<<13;state^=state>>17;state^=state<<5;
   const double noise=double(state)/2147483648.-1.;
   x+=noiseLevel*noise*sourceEnvelope*sourceVelocity;
  }
  double cutoffExponent=current.cutoffLfo*lfo+current.filterEnvelope*filterEnv*filterVelocity+current.pressureDepth*pressure[v.channel];
  if(mpePitch&&v.channel!=0&&current.mpePressureDepth!=0){
   const double amount=v.keyDown?memberPressure[v.channel]:v.releasedMemberPressure;
   cutoffExponent+=current.mpePressureDepth*amount;
  }
  if(mpePitch&&v.channel!=0&&current.mpeTimbreDepth!=0){
   const double amount=v.keyDown?memberTimbre[v.channel]:v.releasedMemberTimbre;
   cutoffExponent+=current.mpeTimbreDepth*amount;
  }
  if(current.lfo2Cutoff!=0)cutoffExponent+=current.lfo2Cutoff*lfo2;
  if(current.lfo3Cutoff!=0)cutoffExponent+=current.lfo3Cutoff*lfo3;
  if(current.lfo4Cutoff!=0)cutoffExponent+=current.lfo4Cutoff*lfo4;
  if(current.env3Cutoff!=0)cutoffExponent+=current.env3Cutoff*env3;
  if(current.env4Cutoff!=0)cutoffExponent+=current.env4Cutoff*env4;
  if(current.keyTrack!=0)cutoffExponent+=current.keyTrack*(v.keyPitch-60)/12.;
  if(motionLane.destination==MotionDestination::cutoff&&motionValue!=0)cutoffExponent+=2*motionValue;
  const double cutoff=std::clamp(current.cutoff*std::exp2(cutoffExponent),30.,std::min(18000.,sr*.4));
  const double resonanceMotion=motionLane.destination==MotionDestination::resonance?2*motionValue:0;
  const double routedQ=filterRouteValue(current.q,current.filterRoutes[2],current.filterRoutes[3],env3,lfo,.5,8.,resonanceMotion);
  const bool profileRoutesActive=target.modernEnabled>=.5||target.filterFamily==0;
  const double envProfile=profileRoutesActive?current.filterRoutes[0]:0,lfoProfile=profileRoutesActive?current.filterRoutes[1]:0;
  const double profileMotion=motionLane.destination==MotionDestination::profile?.5*motionValue:0;
  const double classicProfile=filterRouteValue(current.profile,envProfile,lfoProfile,env3,lfo,0.,1.,profileMotion);
  const double modernProfile=filterRouteValue(current.modernProfile,envProfile,lfoProfile,env3,lfo,0.,1.,profileMotion);
  double output=v.filter.tick(x,sr,cutoff,routedQ,classicProfile);
  const auto extended=v.extendedFilter.tickAll(x,sr,cutoff,routedQ);
  const double modern=filterWeights[0]+filterWeights[1]+filterWeights[2];
  if(modern>0)output=output*std::max(0.,1-modern)+extended[0]*filterWeights[0]+extended[1]*filterWeights[1]+extended[2]*filterWeights[2];
if(current.modernEnabled>0){
   if(!v.modernRunning){v.modernFilter.reset();v.modernRunning=true;}
   const double swept=v.modernFilter.tick(x,sr,cutoff,routedQ,current.modernBandwidth,modernProfile,current.extendedLowPass);
   output+=(swept-output)*current.modernEnabled;
  }else v.modernRunning=false;
#if MEMORYLAB_EXPERIMENTAL_FILTER_FAMILY
  if(studyFilterMode)output=v.studyFilter.tick(x,sr,cutoff,routedQ,studyFilterMode);
#endif
  // A post-filter VCA shapes the filtered signal before the existing clip stage.
  if(v.postFilterAmp)output=output*v.env*ampVelocity;
  auto tremolo=[](double depth,double wave){return 1-std::abs(depth)*(.5+.5*(depth<0?-wave:wave));};
  if(current.lfoAmp!=0)output*=tremolo(current.lfoAmp*lfo1Gain,rawLfo);
  if(current.lfo2Amp!=0)output*=tremolo(current.lfo2Amp,rawLfo2);
  if(current.lfo3Amp!=0)output*=tremolo(current.lfo3Amp,rawLfo3);
  if(current.lfo4Amp!=0)output*=tremolo(current.lfo4Amp,rawLfo4);
  // Bypass is exact. Fade in over the first dB so turning the stage on cannot
  // suddenly truncate a high-resonance signal already above the clip threshold.
#ifdef MEMORYLAB_DRIVE_PROBE
  if(voiceDriveMix>0 && driveProbe)output=driveProbe(output,voiceDriveGain);
  else
#endif
  if(voiceDriveMix>0)output+=(std::clamp(output*voiceDriveGain,-1.,1.)-output)*voiceDriveMix;
#if MEMORYLAB_EXPERIMENTAL_VOICE_DRIVE
  if(studyDriveEnabled){output*=studyDriveGain;if(std::abs(output)>1)++studyClipped;output=std::clamp(output,-1.,1.);}
#endif
  if(v.stackGain!=1)output*=v.stackGain;
  if(v.transitionLeft>0){const double weight=double(v.transitionLeft--)/int(sr*.005);output=output*(1-weight)+v.transitionValue*weight;}
  v.lastOutput=output;return output;
 }
public:
#if MEMORYLAB_EXPERIMENTAL_FILTER_FAMILY
 bool setStudyFilter(int mode){if(mode<0||mode>3)return false;studyFilterMode=mode;return true;}
#endif
#if MEMORYLAB_EXPERIMENTAL_NOISE
 bool setStudyNoise(double level,bool solo){if(!std::isfinite(level)||level<0||level>1)return false;studyNoiseLevel=level;studyNoiseSolo=solo;return true;}
#endif
#if MEMORYLAB_EXPERIMENTAL_OSCILLATOR_MIX
 // Offline configuration only. No live control or smoothing contract yet.
 bool setStudyOscillators(double sawLevel,double pulseLevel,double interval){
  if(!std::isfinite(sawLevel)||!std::isfinite(pulseLevel)||!std::isfinite(interval)||sawLevel<0||sawLevel>1||pulseLevel<0||pulseLevel>1||interval<-24||interval>24)return false;
  studySawLevel=sawLevel;studyPulseLevel=pulseLevel;studyInterval=interval;return true;
 }
#endif
#if MEMORYLAB_EXPERIMENTAL_VOICE_DRIVE
 // Offline experiment only: not compiled into the plugin or standard native core.
 // Configure between renders, never concurrently with the audio thread.
 bool setStudyVoiceDrive(bool enabled,double db){
  if(!std::isfinite(db)||db<0||db>24)return false;
  studyDriveEnabled=enabled;studyDriveGain=std::pow(10.,db/20.);studyClipped=0;return true;
 }
 std::uint64_t studyClippedVoiceSamples()const{return studyClipped;}
#endif
 bool prepare(double rate){if(!std::isfinite(rate)||rate<44100||rate>192000)return false;sr=rate;bank.prepare();reset();return true;}
 void setMpePitch(bool enabled){mpePitch=enabled;bend={};bendTarget={};memberPressure={};memberPressureTarget={};memberTimbre={};memberTimbreTarget={};}
 void reset(){needsStartup=true;intervalGlideMs=20;setMpePitch(false);voices={};clock=0;freeLfoPhase=freeLfo2Phase=freeLfo3Phase=freeLfo4Phase=0;target=current=Parameters{};voiceDriveGain=1;voiceDriveMix=0;filterWeights={};memory.prepare(sr);wideRunning=false;sustain.fill(false);pressure={};pressureTarget={};motionLane={};motionPhase=motionIncrement=motionValue=0;motionWaiting=false;}
 // Called after block parameter dispatch. A custom glide starts from the
 // sounding pitch, never from a stale patch interval on an idle instrument.
 void setSawShape(int osc,SawShape shape){
  if(osc<0||osc>1)return;
  auto& old=sawShapes[osc];
  const bool retune=old.width!=shape.width||old.curve!=shape.curve;
  if(!retune&&old.balance==shape.balance)return;
  old=shape;
  for(auto& v:voices)if(v.active)(osc?v.saw2:v.saw1).reshape(shape,sr,retune);
 }
 void setSawBanks(int word){if(word>=0&&word<9)sawBanks=word;}
 void setIntervalGlide(int ms){
  ms=std::clamp(ms,0,2000);
  if(intervalGlideMs!=ms){
   intervalGlideMs=ms;
   intervalStep=ms==0?1.:1.-std::exp(-1000./(sr*ms));
  }
  if(ms!=20&&current.osc2Interval!=target.osc2Interval&&activeVoices()==0)
   current.osc2Interval=target.osc2Interval;
 }
 double soundingInterval()const{return current.osc2Interval;}
 void setMotionLane(const MotionLane& next,double bpm,double ppq){
  if(!next.enabled){motionLane={};motionValue=0;return;}
  if(!motionLane.enabled||motionLane.restartOnNote!=next.restartOnNote){
   motionPhase=0;motionWaiting=next.restartOnNote;
  }
  motionLane=next;
  motionIncrement=bpm/(60*sr*next.beats());
  if(!next.restartOnNote&&std::isfinite(ppq)){
   const auto phase=ppq/next.beats();
   motionPhase=phase-std::floor(phase);
  }
 }
 double motionLanePhase()const{return motionLane.enabled&&!motionWaiting?motionPhase:-1.;}
#ifdef MEMORYLAB_DRIVE_PROBE
 double (*driveProbe)(double,double)=nullptr; // Single held voice, fully wet only.
#endif
#ifdef MEMORYLAB_QUALITY_PROBE
 double studyBaseCutoff()const{return current.cutoff;}
#endif
 std::size_t activeVoices()const{std::size_t n=0;for(const auto&v:voices)n+=v.active;return n;}
 void primeParameters(bool preserveFreeClocks=false){
  // Free LFOs integrate the rate even during silence. Removing the original
  // rate ramp permanently shifts their phase in existing arrangements.
  const double rate1=current.lfoRate,rate2=current.lfo2Rate,rate3=current.lfo3Rate,rate4=current.lfo4Rate;
  current=target;
  if(preserveFreeClocks){
   if(!target.lfoRetrigger)current.lfoRate=rate1;
   if(!target.lfo2Retrigger)current.lfo2Rate=rate2;
   if(!target.lfo3Retrigger)current.lfo3Rate=rate3;
   if(!target.lfo4Retrigger)current.lfo4Rate=rate4;
  }
  memory.prime(target);wideRunning=false;
  for(int i=0;i<3;++i)filterWeights[i]=target.filterFamily==i+1?1.:0.;
 }
 std::size_t heldVoices(int channel=-1)const{std::size_t n=0;for(const auto&v:voices)if(v.active&&v.keyDown&&(channel<0||v.channel==channel))++n;return n;}
 bool sounding(int note,int channel)const{for(const auto&v:voices)if(v.active&&v.note==note&&v.channel==channel)return true;return false;}
 // Explicit slot assignment for the separate multi-part allocator. The normal
 // single-part note-on path above retains its existing allocation decisions.
 bool assignVoice(int index,const Event&e,std::uint32_t noiseSalt=0,int stackSize=1,int member=0){
  if((stackSize!=1&&stackSize!=2&&stackSize!=4)||member<0||member>=stackSize)return false;
  if(index<0||index>=8||e.kind!=EventKind::NoteOn||e.note<0||e.note>127||e.channel<0||e.channel>15||!std::isfinite(e.value)||e.value<=0)return false;
  auto&voice=voices[std::size_t(index)];startVoice(&voice,e);
  if(stackSize>1){voice.stackPosition=2.*member/(stackSize-1)-1.;voice.stackGain=1./stackSize;}
  if(noiseSalt){voice.noiseState^=noiseSalt*2654435761u;if(!voice.noiseState)voice.noiseState=1;}
  return true;
 }
 double keyPitch(int slot)const{return voices[slot].keyPitch;}
 // Select once per chord member group, before replacing any voice.
 double glideSource(Playing mode,double previous)const{
  if(mode.glide==Playing::Off)return -1;
  const Voice* latest=nullptr;
  for(const auto&v:voices)if(v.active&&v.keyDown&&(!latest||v.age>latest->age))latest=&v;
  return latest?latest->keyPitch:mode.glide==Playing::Always?previous:-1;
 }
 void playKey(int slot,const Event&e,int salt,int size,int member,Playing mode,double source,bool overlap){
  auto&v=voices[slot];
  if(mode.mono&&mode.legato&&overlap&&v.active&&v.keyDown){
   if(mpePitch&&e.channel!=0&&e.channel!=v.channel){
    bend[e.channel]=bendTarget[e.channel];
    memberPressure[e.channel]=memberPressureTarget[e.channel];
    memberTimbre[e.channel]=memberTimbreTarget[e.channel];
   }
   // Keep the original attack velocity, phases and envelopes through the phrase.
   v.note=e.note;v.channel=e.channel;v.age=++clock;
  }else assignVoice(slot,e,salt,size,member);
  v.keyPitch=e.note;v.keySamples=0;
  if(source>=0&&source!=e.note){
   const double distance=e.note-source;
   const double duration=mode.ms*(mode.rate?std::abs(distance)/12.:1.);
   v.keySamples=std::max(1,int(std::round(sr*duration*.001)));
   v.keyPitch=source;v.keyStep=distance/v.keySamples;
  }
 }
 struct VoiceStatus{bool active;double level;};
 VoiceStatus voiceStatus(int index)const{
  if(index<0||index>=8)return {false,0};
  const auto&v=voices[std::size_t(index)];return {v.active,v.env};
 }
 // Audio-thread-only event dispatch for a wrapper that renders between events.
 void dispatch(const Event& event){apply(event);}
 // Events must be sorted, with offsets in [0,frames). Invalid blocks are silent,
 // return false and leave state unchanged. Caller retains ownership of buffers.
 bool render(float* output,std::size_t frames,const Event* events=nullptr,std::size_t count=0,float* right=nullptr){
  if(!output)return false;
  auto silence=[&]{std::fill_n(output,frames,0.f);if(right)std::fill_n(right,frames,0.f);};
  if(count&&!events){silence();return false;}
  for(std::size_t j=0;j<count;++j)if(events[j].offset>=frames||(j&&events[j].offset<events[j-1].offset)){silence();return false;}
  std::size_t j=0;const double smooth=1-std::exp(-1/(sr*.02));
  const double intervalSmooth=intervalGlideMs==20?smooth:intervalStep;
  for(std::size_t i=0;i<frames;++i){
   while(j<count&&events[j].offset==i)apply(events[j++]);
   if(i==0)beginPlayback();
   if(motionLane.enabled){
    motionValue=motionLane.sample(motionPhase);
    if(!motionWaiting){
     motionPhase+=motionIncrement;
     if(motionPhase>=1)motionPhase-=1;
    }
   }
   current.detune+=(target.detune-current.detune)*smooth;current.pulseWidth+=(target.pulseWidth-current.pulseWidth)*smooth;
   current.cutoff+=(target.cutoff-current.cutoff)*smooth;current.q+=(target.q-current.q)*smooth;current.volume+=(target.volume-current.volume)*smooth;
   current.profile+=(target.profile-current.profile)*smooth;
   current.lfoRate+=(target.lfoRate-current.lfoRate)*smooth;current.pitchLfo+=(target.pitchLfo-current.pitchLfo)*smooth;
   current.pwmLfo+=(target.pwmLfo-current.pwmLfo)*smooth;current.cutoffLfo+=(target.cutoffLfo-current.cutoffLfo)*smooth;
   current.lfo2Rate+=(target.lfo2Rate-current.lfo2Rate)*smooth;
   current.lfo2Pitch+=(target.lfo2Pitch-current.lfo2Pitch)*smooth;current.lfo2Pwm+=(target.lfo2Pwm-current.lfo2Pwm)*smooth;current.lfo2Cutoff+=(target.lfo2Cutoff-current.lfo2Cutoff)*smooth;
   if(target.lfo2Pitch==0&&std::abs(current.lfo2Pitch)<1e-8)current.lfo2Pitch=0;
   if(target.lfo2Pwm==0&&std::abs(current.lfo2Pwm)<1e-8)current.lfo2Pwm=0;
   if(target.lfo2Cutoff==0&&std::abs(current.lfo2Cutoff)<1e-8)current.lfo2Cutoff=0;
   current.lfo3Rate+=(target.lfo3Rate-current.lfo3Rate)*smooth;
   current.lfo3Pitch+=(target.lfo3Pitch-current.lfo3Pitch)*smooth;current.lfo3Pwm+=(target.lfo3Pwm-current.lfo3Pwm)*smooth;current.lfo3Cutoff+=(target.lfo3Cutoff-current.lfo3Cutoff)*smooth;
   if(target.lfo3Pitch==0&&std::abs(current.lfo3Pitch)<1e-8)current.lfo3Pitch=0;
   if(target.lfo3Pwm==0&&std::abs(current.lfo3Pwm)<1e-8)current.lfo3Pwm=0;
   if(target.lfo3Cutoff==0&&std::abs(current.lfo3Cutoff)<1e-8)current.lfo3Cutoff=0;
   current.lfo4Rate+=(target.lfo4Rate-current.lfo4Rate)*smooth;
   current.lfo4Pitch+=(target.lfo4Pitch-current.lfo4Pitch)*smooth;current.lfo4Pwm+=(target.lfo4Pwm-current.lfo4Pwm)*smooth;current.lfo4Cutoff+=(target.lfo4Cutoff-current.lfo4Cutoff)*smooth;
   if(target.lfo4Pitch==0&&std::abs(current.lfo4Pitch)<1e-8)current.lfo4Pitch=0;
   if(target.lfo4Pwm==0&&std::abs(current.lfo4Pwm)<1e-8)current.lfo4Pwm=0;
   if(target.lfo4Cutoff==0&&std::abs(current.lfo4Cutoff)<1e-8)current.lfo4Cutoff=0;
   current.env3Pitch+=(target.env3Pitch-current.env3Pitch)*smooth;
   if(target.env3Pitch==0&&std::abs(current.env3Pitch)<1e-8)current.env3Pitch=0;
   current.env3Cutoff+=(target.env3Cutoff-current.env3Cutoff)*smooth;
   if(target.env3Cutoff==0&&std::abs(current.env3Cutoff)<1e-8)current.env3Cutoff=0;
   current.env4Pitch+=(target.env4Pitch-current.env4Pitch)*smooth;
   if(target.env4Pitch==0&&std::abs(current.env4Pitch)<1e-8)current.env4Pitch=0;
   current.env4Cutoff+=(target.env4Cutoff-current.env4Cutoff)*smooth;
   if(target.env4Cutoff==0&&std::abs(current.env4Cutoff)<1e-8)current.env4Cutoff=0;
   current.osc1PulseLevel+=(target.osc1PulseLevel-current.osc1PulseLevel)*smooth;
   if(target.osc1PulseLevel==0&&current.osc1PulseLevel<1e-8)current.osc1PulseLevel=0;
   current.osc2SawLevel+=(target.osc2SawLevel-current.osc2SawLevel)*smooth;
   if(target.osc2SawLevel==0&&current.osc2SawLevel<1e-8)current.osc2SawLevel=0;
   current.osc1Width+=(target.osc1Width-current.osc1Width)*smooth;
   current.lfoAmp+=(target.lfoAmp-current.lfoAmp)*smooth;
   if(target.lfoAmp==0&&std::abs(current.lfoAmp)<1e-8)current.lfoAmp=0;
   current.lfo2Amp+=(target.lfo2Amp-current.lfo2Amp)*smooth;
   if(target.lfo2Amp==0&&std::abs(current.lfo2Amp)<1e-8)current.lfo2Amp=0;
   current.lfo3Amp+=(target.lfo3Amp-current.lfo3Amp)*smooth;
   if(target.lfo3Amp==0&&std::abs(current.lfo3Amp)<1e-8)current.lfo3Amp=0;
   current.lfo4Amp+=(target.lfo4Amp-current.lfo4Amp)*smooth;
   if(target.lfo4Amp==0&&std::abs(current.lfo4Amp)<1e-8)current.lfo4Amp=0;
   current.ampPitch+=(target.ampPitch-current.ampPitch)*smooth;
   if(target.ampPitch==0&&std::abs(current.ampPitch)<1e-8)current.ampPitch=0;
   current.fltPitch+=(target.fltPitch-current.fltPitch)*smooth;
   if(target.fltPitch==0&&std::abs(current.fltPitch)<1e-8)current.fltPitch=0;
   current.env3Pwm+=(target.env3Pwm-current.env3Pwm)*smooth;
   if(target.env3Pwm==0&&std::abs(current.env3Pwm)<1e-8)current.env3Pwm=0;
   current.env4Pwm+=(target.env4Pwm-current.env4Pwm)*smooth;
   if(target.env4Pwm==0&&std::abs(current.env4Pwm)<1e-8)current.env4Pwm=0;
   current.filterEnvelope+=(target.filterEnvelope-current.filterEnvelope)*smooth;
   current.env3Lfo1Depth+=(target.env3Lfo1Depth-current.env3Lfo1Depth)*smooth;
   current.mpeTimbreDepth+=(target.mpeTimbreDepth-current.mpeTimbreDepth)*smooth;
   current.mpePressureDepth+=(target.mpePressureDepth-current.mpePressureDepth)*smooth;
   current.pressureDepth+=(target.pressureDepth-current.pressureDepth)*smooth;
   current.keyTrack+=(target.keyTrack-current.keyTrack)*smooth;
   current.ampVelocity+=(target.ampVelocity-current.ampVelocity)*smooth;current.filterVelocity+=(target.filterVelocity-current.filterVelocity)*smooth;
   if(target.keyTrack==0&&current.keyTrack<1e-8)current.keyTrack=0;
   if(std::abs(current.ampVelocity-target.ampVelocity)<1e-8)current.ampVelocity=target.ampVelocity;
   if(std::abs(current.filterVelocity-target.filterVelocity)<1e-8)current.filterVelocity=target.filterVelocity;
   current.voiceDrive+=(target.voiceDrive-current.voiceDrive)*smooth;
   current.sawLevel+=(target.sawLevel-current.sawLevel)*smooth;current.pulseLevel+=(target.pulseLevel-current.pulseLevel)*smooth;
   current.osc2Interval+=(target.osc2Interval-current.osc2Interval)*intervalSmooth;
   if(target.sawLevel==0&&current.sawLevel<1e-8)current.sawLevel=0;
   if(target.pulseLevel==0&&current.pulseLevel<1e-8)current.pulseLevel=0;
   current.modernEnabled+=(target.modernEnabled-current.modernEnabled)*smooth;
   if(std::abs(current.modernEnabled-target.modernEnabled)<1e-8)current.modernEnabled=target.modernEnabled;
   for(int source=0;source<4;++source)current.lfoUnipolar[source]+=(target.lfoUnipolar[source]-current.lfoUnipolar[source])*smooth;
   for(int route=0;route<4;++route){current.filterRoutes[route]+=(target.filterRoutes[route]-current.filterRoutes[route])*smooth;if(target.filterRoutes[route]==0&&std::abs(current.filterRoutes[route])<1e-8)current.filterRoutes[route]=0;}
   for(std::size_t route=0;route<current.osc1PwmDepth.size();++route){
    auto& depth=current.osc1PwmDepth[route];
    const auto requested=target.osc1PwmDepth[route];
    depth+=(requested-depth)*smooth;
    if(requested==0&&std::abs(depth)<1e-8)depth=0;
   }
   current.modernProfile+=(target.modernProfile-current.modernProfile)*smooth;
   current.modernBandwidth+=(target.modernBandwidth-current.modernBandwidth)*smooth;
   current.extendedLowPass+=(target.extendedLowPass-current.extendedLowPass)*smooth;
   current.noiseLevel+=(target.noiseLevel-current.noiseLevel)*smooth;
   for(int mode=0;mode<3;++mode){const double destination=target.filterFamily==mode+1?1.:0.;filterWeights[mode]+=(destination-filterWeights[mode])*smooth;if(destination==0&&filterWeights[mode]<1e-8)filterWeights[mode]=0;}
   if(target.noiseLevel==0&&current.noiseLevel<1e-8)current.noiseLevel=0;
   if(target.voiceDrive==0&&current.voiceDrive<1e-6)current.voiceDrive=0;
   voiceDriveMix=std::min(1.,current.voiceDrive);
   voiceDriveGain=voiceDriveMix>0?std::pow(10.,current.voiceDrive/20.):1;
   if(mpePitch)for(int channel=1;channel<16;++channel){
    memberPressure[channel]+=(memberPressureTarget[channel]-memberPressure[channel])*smooth;
    memberTimbre[channel]+=(memberTimbreTarget[channel]-memberTimbre[channel])*smooth;
   }
   for(int channel=0;channel<16;++channel){bend[channel]+=(bendTarget[channel]-bend[channel])*smooth;pressure[channel]+=(pressureTarget[channel]-pressure[channel])*smooth;}
   current.unisonDetune+=(target.unisonDetune-current.unisonDetune)*smooth;
   current.stereoSpread+=(target.stereoSpread-current.stereoSpread)*smooth;
   if(target.stereoSpread==0&&current.stereoSpread<1e-8)current.stereoSpread=0;
   if(right&&current.stereoSpread>0){
    // Fixed slots keep a voice in place through sustain and release.
    constexpr std::array<double,8> pans{-.8,.8,-.45,.45,-1,1,-.65,.65};
    double sum=0,side=0;
    for(std::size_t slot=0;slot<voices.size();++slot)if(voices[slot].active){
     const auto value=voiceTick(voices[slot]);
     sum+=value;side+=pans[slot]*value;
    }
    if(!wideRunning){wideLeft=wideRight=memory;wideRunning=true;}
    const auto centre=memory.tick(sum,target);
    const auto left=wideLeft.tick(sum-side,target);
    const auto rightSample=wideRight.tick(sum+side,target);
    output[i]=static_cast<float>((centre+current.stereoSpread*(left-centre))*current.volume);
    right[i]=static_cast<float>((centre+current.stereoSpread*(rightSample-centre))*current.volume);
   }else{
    double sum=0;for(auto&v:voices)if(v.active)sum+=voiceTick(v);
    output[i]=static_cast<float>(memory.tick(sum,target)*current.volume);
    if(right)right[i]=output[i];
    wideRunning=false;
   }
   freeLfoPhase+=(target.lfoSync?syncedLfoHz(target.lfoBpm,target.lfoDivision):current.lfoRate)/sr;freeLfoPhase-=std::floor(freeLfoPhase);
   freeLfo2Phase+=(target.lfo2Sync?syncedLfoHz(target.lfo2Bpm,target.lfo2Division):current.lfo2Rate)/sr;freeLfo2Phase-=std::floor(freeLfo2Phase);
   freeLfo3Phase+=(target.lfo3Sync?syncedLfoHz(target.lfo3Bpm,target.lfo3Division):current.lfo3Rate)/sr;freeLfo3Phase-=std::floor(freeLfo3Phase);
   freeLfo4Phase+=(target.lfo4Sync?syncedLfoHz(target.lfo4Bpm,target.lfo4Division):current.lfo4Rate)/sr;freeLfo4Phase-=std::floor(freeLfo4Phase);
  }return true;
 }
};
}
