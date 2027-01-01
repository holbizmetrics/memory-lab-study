#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../native/part-synth.hpp"
#include "../native/part-arps.hpp"
#include "RandomizerSession.hpp"
#include "PresetSession.hpp"
#include <array>
#include <bitset>
#include <limits>
#include <map>
#include <vector>

class MemoryLabProcessor final:public juce::AudioProcessor {
public:
 MemoryLabProcessor();
 void prepareToPlay(double,int)override;
 void releaseResources()override{}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 bool isBusesLayoutSupported(const BusesLayout&)const override;
 const juce::String getName()const override{return "Memory Lab Study";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 101;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return "Study baseline";}
 void changeProgramName(int,const juce::String&)override{}
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock&)override;
 void setStateInformation(const void*,int)override;
 // Display metadata only. Host state may be restored off the message thread.
 juce::String patchTitle()const{
  const juce::ScopedLock lock(titleLock);
  return currentTitle;
 }
 void setPatchTitle(juce::String title){
  const juce::ScopedLock lock(titleLock);
  currentTitle=std::move(title);
 }
 juce::AudioProcessorValueTreeState state;
 // Navigation belongs to this open instance. Only the message thread
 // touches paths and snapshots. A host restore invalidates them by generation.
 struct PatchNavigation {
  juce::File current,previous;
  juce::String before,title;
  unsigned generation=0;
  juce::File failedFile;
  int failedDirection=0;
 } navigation;
 std::atomic<unsigned> navigationGeneration{0};
 memorylab::RandomizerSession randomizerSession;
 memorylab::PresetSession presetSession;
 // Editor-only. Host state and patch recall carry the resulting knob values.
 struct LinkSession {
  enum Mode { Off=1,Absolute,Relative };
  int mode=Off;
  unsigned mask=0;
  unsigned negativeMask=0; // Opposite signs move apart, regardless of which part leads.
  bool wrap=false;
  struct Positions {
   int leader=-1;
   std::array<float,4> origin{},last{};
  };
  std::map<juce::String,Positions> positions;
 } links;
 // Message-thread reference, local to this instance and outside saved state.
 juce::StringArray recipeReference;
 std::atomic<int> editingPart{0}; // editor selection, not a sound/host parameter
 std::atomic<unsigned> mutedParts{0},soloedParts{0}; // temporary audition controls
 std::atomic<unsigned> disabledParts{0}; // saved playback selection
 void togglePartPlayback(int part);
 void writePartPlayback(juce::XmlElement&)const;
 static bool readPartPlayback(const juce::XmlElement&,unsigned&);
 std::array<std::atomic<std::uint64_t>,4> motionLanes{{0,0,0,0}};
 std::array<std::atomic<int>,4> motionStyles{{0,0,0,0}};
 memorylab::MotionLane motionLane(int part)const{
  auto lane=memorylab::MotionLane::decode(motionLanes[part].load());
  lane.style=memorylab::MotionStyle::decode(motionStyles[part].load());
  return lane;
 }
 static bool readMotionStyles(const juce::XmlElement&,std::array<int,4>&);
 std::array<std::atomic<float>,4> motionPositions{{-1.f,-1.f,-1.f,-1.f}};
 std::array<std::atomic<int>,4> intervalGlideMs{{20,20,20,20}};
 // Base three: OSC 1 is the low digit, OSC 2 the high digit (1/7/9 saws).
 std::array<std::atomic<int>,4> sawBanks{{0,0,0,0}};
 void setSawBanks(int part,int word);
 void writeSawBanks(juce::XmlElement&,int skipPart=-1)const;
 static bool readSawBanks(const juce::XmlElement&,std::array<int,4>&);
 static constexpr int defaultPlaying=memorylab::Playing{}.encode();
 std::array<std::atomic<int>,4> playingModes{{defaultPlaying,defaultPlaying,defaultPlaying,defaultPlaying}};
 void setPlaying(int part,memorylab::Playing mode);
 void writePlaying(juce::XmlElement&,int skipPart=-1)const;
 static bool readPlaying(const juce::XmlElement&,std::array<int,4>&);
 void setIntervalGlide(int part,int ms);
 void writeGlides(juce::XmlElement&,int skipPart=-1)const;
 static bool readGlides(const juce::XmlElement&,std::array<int,4>&);
 void setMotionLane(int part,const memorylab::MotionLane& lane);
 void writeMotionLanes(juce::XmlElement&,int skipPart=-1)const;
 static bool readMotionLanes(const juce::XmlElement&,std::array<std::uint64_t,4>&);
 int partAllocation()const{return int(std::round(routingValues[0]->load()));}
 static int reservedPartVoices(int allocation,int part){
  if(allocation==0)return part==0?8:0;
  if(allocation==3)return 2;
  return part<2?4:0;
 }
 static juce::String partId(int part,const juce::String&base){return part==0||base.startsWith("arp")?base:"part"+juce::String(part+1)+"__"+base;}
 juce::String editId(const juce::String&base)const{return partId(editingPart.load(),base);}
 // Editor actions only. Routing and audition controls belong to the slot.
 void copyPart(int from,int to){transferPart(from,to,false);}
 void swapParts(int a,int b){transferPart(a,b,true);}
 bool canUndoTransfer()const;
 void undoTransfer();
 juce::MidiKeyboardState keyboard;
 std::atomic<float> outputPeak{0};
 std::atomic<int> voiceCount{0};
 std::atomic<float> arpTempo{130};
 std::atomic<float> lfoTempo{130},lfo2Tempo{130},lfo3Tempo{130},lfo4Tempo{130};
 std::atomic<bool> lfo2HasHostTempo{false},lfo3HasHostTempo{false},lfo4HasHostTempo{false};
 std::atomic<bool> lfoHasHostTempo{false};
 std::atomic<int> arpStep{0};
 static constexpr int defaultArp=memorylab::PartArp{}.encode();
 std::array<std::atomic<int>,4> partArps{{defaultArp,defaultArp,defaultArp,defaultArp}};
 std::array<std::atomic<int>,4> localSteps{{0,0,0,0}};
 std::array<memorylab::AtomicPattern,4> patterns;
 void setPattern(int part,const memorylab::ArpPattern&);
 static bool readPatterns(const juce::XmlElement&,memorylab::ArpPatterns&);
 void setPartArp(int part,int word);
 void writePartArps(juce::XmlElement&)const;
 static bool readPartArps(const juce::XmlElement&,std::array<int,4>&);
 std::atomic<bool> arpHasHostTempo{false};
private:
 mutable juce::CriticalSection titleLock;
 juce::String currentTitle{"Init"};
 struct PartSound {
  std::vector<float> values;
  int localArp,saws,playing,interval;
  std::uint64_t motion;
  int motionStyle;
  memorylab::ArpPattern pattern;
  bool operator==(const PartSound& s)const{
   return pattern==s.pattern && values==s.values && localArp==s.localArp && saws==s.saws && playing==s.playing
       && interval==s.interval && motion==s.motion && motionStyle==s.motionStyle;
  }
 };
 struct TransferUndo {
  int from=-1,to=-1;
  bool swap=false;
  PartSound source{},destination{};
 } lastTransfer;
 std::array<std::vector<juce::RangedAudioParameter*>,4> soundControls;
 PartSound readSound(int part)const;
 bool matchesSound(int part,const PartSound&)const;
 void writeSound(int part,const PartSound&);
 void transferPart(int from,int to,bool swap);
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 void midi(const juce::uint8*,int);
 memorylab::PartSynth synth;
 memorylab::PartArps arps;
 std::array<std::atomic<float>*,7> arpValues{};
 bool wasPlaying=false;
 bool mpePitch=false;
 std::atomic<float>* mpePitchValue=nullptr;
 std::array<std::bitset<128>,16> memberNotes{};
 std::bitset<16> pendingMemberBend,pendingMemberPressure,pendingMemberTimbre;
 void resetMemberInput();
 void trackMemberMessage(int kind,int channel,const juce::uint8* data,int length);
 bool managerControl(int controller,int value);
 void render(float*,float*,int);
 double clockBpm=130;
 double renderSampleRate=48000;
 bool ready=false;
 static constexpr std::size_t parameterCount=99;
 std::array<std::atomic<float>*,parameterCount> values{};
 std::array<float,parameterCount> previous{};
 std::array<std::array<std::atomic<float>*,parameterCount>,3> partValues{};
 std::array<std::array<float,parameterCount>,3> partPrevious{};
 std::array<std::array<double,parameterCount>,3> partInitial{};
 std::array<std::atomic<float>*,6> routingValues{};
 std::array<int,6> previousRouting{{0,60,0,0,0,0}};
 std::array<std::array<std::atomic<float>*,4>,4> polarityValues{};
 std::array<std::array<float,4>,4> polarityPrevious{};
 std::array<std::array<std::atomic<float>*,8>,4> envelopeOptionValues{};
 std::array<std::array<float,8>,4> envelopeOptionPrevious{};
 std::array<std::array<std::atomic<float>*,4>,4> filterRouteValues{};
 std::array<std::array<float,4>,4> filterRoutePrevious{};
 std::array<std::array<std::atomic<float>*,6>,4> osc1PwmValues{};
 std::array<std::array<float,6>,4> osc1PwmPrevious{};
 std::array<std::atomic<float>*,4> postFilterAmpValues{};
 std::array<int,4> previousPostFilterAmp{{-1,-1,-1,-1}};
 std::array<std::atomic<float>*,4> mpePressureValues{},mpeTimbreValues{},env3Lfo1Values{},extendedLowPassValues{};
 std::array<std::array<std::atomic<float>*,6>,4> bankValues{};
 std::array<float,4> previousMpePressure{},previousMpeTimbre{},previousEnv3Lfo1{},previousExtendedLowPass{};
 std::array<std::atomic<float>*,4> unisonSizeValues{},unisonDetuneValues{};
 std::array<float,4> previousUnisonSize{},previousUnisonDetune{};
 std::array<std::atomic<float>*,4> stereoSpreadValues{};
 std::array<float,4> previousStereoSpread{{-1,-1,-1,-1}};
 void updateRouting();
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MemoryLabProcessor)
};
