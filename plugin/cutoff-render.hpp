#pragma once
#include <fstream>

// Offline processor test. Use the saved patch's fallback BPM and no host seek.
void cutoffRender(const char* patch,const char* file,int rate,int block,const std::string& mode){
 check(rate>=44100&&rate<=96000&&block>=1&&block<=2048,"invalid render configuration");
 auto p=std::make_unique<MemoryLabProcessor>();
 p->prepareToPlay(rate,block);
 auto ok=memorylab::patch::load(*p,juce::File(juce::String::fromUTF8(patch)));
 check(ok.wasOk(),ok.getErrorMessage().toRawUTF8());
 const bool knob=mode=="knob",control=mode=="control";
 if(mode=="triangle"||mode=="triangleD"||mode=="lowQ"||mode=="sine"||mode=="noFilterLfo"){
  memorylab::MotionLane lane;
  lane.enabled=true;lane.points={-63,-32,0,32,63,32,0,-32};
  p->motionLanes[0]=lane.encode();
  if(mode=="lowQ")set(*p,"resonance",.9f);
  if(mode=="sine")set(*p,"lfoShape",0);
  if(mode=="noFilterLfo")set(*p,"filterLfo",0);
 }else if(control){
  p->motionLanes[0]=0;
  for(auto id:{"arpOn","filterLfo","filterEnv","vibrato","pwm","detune"})set(*p,id,0);
 }else check(knob||mode=="saved","unknown mode");
 const double start=p->state.getRawParameterValue("cutoff")->load();
 std::ofstream out(file,std::ios::binary);
 juce::AudioBuffer<float> a(2,block);
 juce::MidiBuffer midi;
 for(int pos=0;pos<rate*6;pos+=block){
  const int n=std::min(block,rate*6-pos);
  a.setSize(2,n,false,false,true);a.clear();midi.clear();
  if(!pos){
   if(control)midi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),0);
   else {
    const auto keys=mode=="triangleD"?std::array<int,4>{38,55,57,62}:std::array<int,4>{40,55,59,64};
    for(int key:keys)midi.addEvent(juce::MidiMessage::noteOn(1,key,(juce::uint8)100),0);
   }
  }
  if(knob){
   const double t=pos/double(rate);
   set(*p,"cutoff",float(start*std::exp2(t<1?0.:t<2?-2*(t-1):t<4?2*(t-3):t<5?2*(5-t):0.)));
  }
  p->processBlock(a,midi);
  out.write(reinterpret_cast<const char*>(a.getReadPointer(0)),n*sizeof(float));
 }
 check(bool(out),"cutoff output failed");
 p->releaseResources();
}
