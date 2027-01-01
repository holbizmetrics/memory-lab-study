#include "Processor.hpp"
#include <iostream>
#include <stdexcept>
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
void set(MemoryLabProcessor&p,const char*id,float value){auto*parameter=p.state.getParameter(id);check(parameter,"missing parameter");parameter->setValueNotifyingHost(parameter->convertTo0to1(value));}
double power(const juce::AudioBuffer<float>&b){double sum=0;for(int i=0;i<b.getNumSamples();++i){float v=b.getSample(0,i);check(std::isfinite(v)&&std::abs(v)<1,"bad audio");sum+=v*v;}return sum;}
juce::Component* find(juce::Component&root,const juce::String&id){if(root.getComponentID()==id)return &root;for(auto*child:root.getChildren())if(auto*match=find(*child,id))return match;return nullptr;}
#include "automation-checks.hpp"
#include "uia-lifecycle-checks.hpp"
#include "Patch.hpp"
// Legacy fixtures omit the 24 controls appended in 0.44.
void stripSawShape(juce::XmlElement& root){
 for(int i=root.getNumChildElements()-1;i>=0;--i){
  auto* entry=root.getChildElement(i);
  if(memorylab::patch::isSawShape(entry->getStringAttribute("id")))root.removeChildElement(entry,true);
 }
}
#include "patch-checks.hpp"
#include "navigation-checks.hpp"
#include "voice-drive-checks.hpp"
#include "oscillator-checks.hpp"
#include "noise-checks.hpp"
#include "filter-family-checks.hpp"
#include "motion-checks.hpp"
#include "motion-clock-checks.hpp" // Clock modes, migration, and enabled-state coverage.
#include "tab-switch-checks.hpp" // Includes live host-family enabled-state coverage.
#include "randomizer-checks.hpp" // Section/bypass isolation, protected controls, history and renders.
#include "expression-checks.hpp" // Tracking ratios, independent velocity response and migration.
#include "preset-checks.hpp"
#include "recipe-checks.hpp"
#include "cutoff-render.hpp"
#include "lfo2-checks.hpp"
#include "four-lfo-checks.hpp"
#include "four-envelope-checks.hpp"
#include "routing-checks.hpp"
#include "vco-mix-checks.hpp"
#include "modern-filter-checks.hpp"
#include "part-wrapper-checks.hpp"
#include "part-arp-checks.hpp"
#include "arp-dice-checks.hpp"
#include "linked-knob-checks.hpp"
#include "motion-lane-checks.hpp"
#include "glide-checks.hpp"
#include "playing-checks.hpp"
#include "playback-checks.hpp"
#include "saw-bank-checks.hpp"
#include "integration-checks.hpp"
#include "performance-review.hpp"
#include "polarity-checks.hpp"
#include "envelope-character-checks.hpp"
#include "filter-modulation-checks.hpp"
#include "oscillator-pwm-checks.hpp"
#include "voice-path-checks.hpp"
#include "stereo-spread-checks.hpp"
#include "unison-checks.hpp"
#include "mpe-pitch-checks.hpp"
#include "mpe-cutoff-checks.hpp"
#include "lfo-fade-checks.hpp"
struct TestPlayHead:juce::AudioPlayHead{
 double bpm=137.3;bool playing=true,tempo=true;
 juce::Optional<PositionInfo> getPosition()const override{PositionInfo p;p.setIsPlaying(playing);if(tempo)p.setBpm(bpm);return p;}
};
void arpWrapperTests(){
 TestPlayHead host;
 auto full=std::make_unique<MemoryLabProcessor>(),split=std::make_unique<MemoryLabProcessor>();
 full->setPlayHead(&host);split->setPlayHead(&host);
 for(auto*p:{full.get(),split.get()}){set(*p,"arpOn",1);set(*p,"arpOctaves",2);set(*p,"arpOrder",2);set(*p,"arpGate",37);p->prepareToPlay(48000,512);}
 constexpr int length=48000;juce::AudioBuffer<float>whole(2,length),part(2,127);juce::MidiBuffer events;
 for(int n:{60,64,67})events.addEvent(juce::MidiMessage::noteOn(1,n,(juce::uint8)100),50);
 for(int n:{60,64,67})events.addEvent(juce::MidiMessage::noteOff(1,n),30000);
 full->processBlock(whole,events);check(power(whole)>1e-6,"arp wrapper silent");
 for(int pos=0;pos<length;pos+=127){const int count=std::min(127,length-pos);part.setSize(2,count,false,false,true);juce::MidiBuffer local;
  for(int n:{60,64,67}){if(pos<=50&&50<pos+count)local.addEvent(juce::MidiMessage::noteOn(1,n,(juce::uint8)100),50-pos);if(pos<=30000&&30000<pos+count)local.addEvent(juce::MidiMessage::noteOff(1,n),30000-pos);}
  split->processBlock(part,local);for(int i=0;i<count;++i)check(part.getSample(0,i)==whole.getSample(0,pos+i),"arp wrapper block mismatch");
 }
 check(std::abs(full->arpTempo.load()-137.3f)<.01&&full->arpHasHostTempo.load(),"arp host BPM");
 host.tempo=false;set(*full,"arpBpm",140);events.clear();full->processBlock(part,events);check(full->arpTempo.load()==140&&!full->arpHasHostTempo.load(),"arp tempo fallback");
 host.tempo=true;set(*full,"arpSync",0);full->processBlock(part,events);check(full->arpTempo.load()==140,"arp internal clock ignored");
 set(*full,"arpSync",1);events.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);full->processBlock(part,events);
 host.playing=false;full->processBlock(part,events);for(int i=0;i<500;++i)full->processBlock(part,events);check(power(part)<1e-12,"arp transport stop stuck");
 host.playing=true;events.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);full->processBlock(part,events);set(*full,"arpOn",0);full->processBlock(part,events);check(power(part)==0,"arp disable stuck");
 juce::MemoryBlock data;set(*split,"arpGate",31);split->getStateInformation(data);full->setStateInformation(data.getData(),int(data.getSize()));check(full->state.getRawParameterValue("arpGate")->load()==31,"arp state restore");
 auto legacy=split->state.copyState();for(int i=legacy.getNumChildren()-1;i>=0;--i)if(legacy.getChild(i).getProperty("id").toString().startsWith("arp"))legacy.removeChild(i,nullptr);
 auto xml=legacy.createXml();juce::AudioProcessor::copyXmlToBinary(*xml,data);full->setStateInformation(data.getData(),int(data.getSize()));check(full->state.getRawParameterValue("arpOn")->load()==0,"legacy preset enabled arp");
 full->setPlayHead(nullptr);split->setPlayHead(nullptr);
 std::cout<<"PASS arp wrapper: audio block parity, host BPM/internal/fallback, stop/disable cleanup, state recall and legacy bypass\n";
}
#if defined(_WIN32)
// Windows narrow argv loses characters outside the active code page before
// JUCE sees the path. Keep the same UTF-8 argument contract as other hosts.
int wmain(int argc,wchar_t** wide){
 std::vector<std::string> args;
 for(int i=0;i<argc;++i)args.push_back(juce::String(wide[i]).toStdString());
 std::vector<char*> argv;
 for(auto& arg:args)argv.push_back(arg.data());
 argv.push_back(nullptr);
#else
int main(int argc,char**argv){
#endif
 try{
 if(argc==2&&std::string(argv[1])=="--playback-test"){juce::ScopedJuceInitialiser_GUI gui;playbackChecks::run();return 0;}
 if(argc==7&&std::string(argv[1])=="--cutoff-render"){
  juce::ScopedJuceInitialiser_GUI gui;
  cutoffRender(argv[2],argv[3],std::stoi(argv[4]),std::stoi(argv[5]),argv[6]);return 0;
 }
 if(argc==2&&std::string(argv[1])=="--recipe-test"){juce::ScopedJuceInitialiser_GUI gui;recipeChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--performance-review"){juce::ScopedJuceInitialiser_GUI gui;performanceReview();return 0;}
 if(argc==2&&std::string(argv[1])=="--filter-modulation-test"){juce::ScopedJuceInitialiser_GUI gui;filterModulationChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--oscillator-pwm-test"){juce::ScopedJuceInitialiser_GUI gui;oscillatorPwmChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--voice-path-test"){juce::ScopedJuceInitialiser_GUI gui;voicePathChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--stereo-spread-test"){juce::ScopedJuceInitialiser_GUI gui;stereoSpreadChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--unison-test"){juce::ScopedJuceInitialiser_GUI gui;unisonChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--mpe-pitch-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  auto processor=std::make_unique<MemoryLabProcessor>();
  auto* mode=processor->state.getParameter("mpePitch");
  check(mode==processor->getParameters()[513]&&mode->getDefaultValue()==0,"MPE mode append/default");
  mpePitchAudioChecks(*processor);
  const auto patch=memorylab::patch::encode(*processor);
  auto older=juce::parseXML(patch);
  older->setAttribute("schemaVersion",22);stripSawShape(*older);
  auto* option=older->getChildByAttribute("id","mpePitch");
  check(option!=nullptr,"MPE patch mode");
  older->removeChildElement(option,true);
  for(int i=older->getNumChildElements()-1;i>=0;--i){
   auto* child=older->getChildElement(i);
   if(child->getStringAttribute("id").endsWith("mpePressureDepth")||child->getStringAttribute("id").endsWith("mpeTimbreDepth")||(child->getStringAttribute("id").endsWith("env3Lfo1Depth")||child->getStringAttribute("id").endsWith("extendedLowPass")))older->removeChildElement(child,true);
  }
  check(memorylab::patch::apply(*processor,older->toString()).wasOk()&&mode->getValue()==0,"MPE legacy patch migration");
  check(memorylab::patch::apply(*processor,patch).wasOk()&&mode->getValue()==1,"MPE patch recall");
  juce::MemoryBlock host;
  processor->getStateInformation(host);
  mode->setValueNotifyingHost(0);
  processor->setStateInformation(host.getData(),int(host.getSize()));
  check(mode->getValue()==1,"MPE host recall");
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(processor->createEditor());
  auto* parts=dynamic_cast<juce::Button*>(find(*editor,"partsPage"));
  check(parts&&parts->onClick,"MPE Parts navigation");
  parts->onClick();
  auto* toggle=dynamic_cast<juce::ToggleButton*>(find(*editor,"mpePitch"));
  check(toggle&&toggle->isVisible()&&toggle->getToggleState(),"MPE Parts toggle");
  std::cout<<"PASS MPE pitch, chord/stack isolation, manager sustain and pitch, channel reuse, panic and recall\n";
  return 0;
 }
 if(argc==2&&std::string(argv[1])=="--lfo-fade-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  auto p=std::make_unique<MemoryLabProcessor>();
  for(int part=0;part<4;++part){
   const auto id=MemoryLabProcessor::partId(part,"env3Lfo1Depth");
   auto* parameter=p->state.getParameter(id);
   check(parameter&&parameter==p->getParameters()[522+part]&&parameter->getDefaultValue()==0,"ENV 3 fade append/default");
  }
  lfoFadeAudioChecks(*p);
  set(*p,"env3Lfo1Depth",1);
  set(*p,"part2__env3Lfo1Depth",.55f);
  const auto patch=memorylab::patch::encode(*p);
  auto old=juce::parseXML(patch);
  old->setAttribute("schemaVersion",25);stripSawShape(*old);
  for(int i=old->getNumChildElements()-1;i>=0;--i){
   auto* entry=old->getChildElement(i);
   if((entry->getStringAttribute("id").endsWith("env3Lfo1Depth")||entry->getStringAttribute("id").endsWith("extendedLowPass")))old->removeChildElement(entry,true);
  }
  check(memorylab::patch::apply(*p,old->toString()).wasOk()&&p->state.getRawParameterValue("env3Lfo1Depth")->load()==0,"ENV 3 fade schema 25 migration");
  check(memorylab::patch::apply(*p,patch).wasOk()&&memorylab::patch::encode(*p)==patch,"ENV 3 fade patch recall");
  juce::MemoryBlock host;
  p->getStateInformation(host);
  set(*p,"env3Lfo1Depth",0);
  p->setStateInformation(host.getData(),int(host.getSize()));
  check(memorylab::patch::encode(*p)==patch,"ENV 3 fade host recall");
  p->editingPart=1;
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  auto* motion=dynamic_cast<juce::Button*>(find(*editor,"motionPage"));
  check(motion&&motion->onClick,"ENV 3 fade motion navigation");
  motion->onClick();
  check(find(*editor,"part2__env3Lfo1Depth")!=nullptr,"ENV 3 fade selected-part control");
  std::cout<<"PASS ENV 3 fade endpoints, intermediate depth, tremolo, vibrato, isolation and recall\n";
  return 0;
 }
 if(argc==2&&std::string(argv[1])=="--mpe-pressure-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  auto p=std::make_unique<MemoryLabProcessor>();
  for(int part=0;part<4;++part){
   const auto id=MemoryLabProcessor::partId(part,"mpePressureDepth");
   auto* parameter=p->state.getParameter(id);
   check(parameter&&parameter==p->getParameters()[514+part]&&parameter->getDefaultValue()==.5f,"MPE pressure append/default");
  }
  mpeCutoffAudioChecks(*p,false);
  set(*p,"part2__mpePressureDepth",-1);
  set(*p,"mpePressureDepth",1.5f);
  const auto patch=memorylab::patch::encode(*p);
  auto old=juce::parseXML(patch);
  old->setAttribute("schemaVersion",23);stripSawShape(*old);
  for(int i=old->getNumChildElements()-1;i>=0;--i){
   auto* entry=old->getChildElement(i);
   if(entry->getStringAttribute("id").endsWith("mpePressureDepth")||entry->getStringAttribute("id").endsWith("mpeTimbreDepth")||(entry->getStringAttribute("id").endsWith("env3Lfo1Depth")||entry->getStringAttribute("id").endsWith("extendedLowPass")))old->removeChildElement(entry,true);
  }
  check(memorylab::patch::apply(*p,old->toString()).wasOk()&&p->state.getRawParameterValue("mpePressureDepth")->load()==0&&p->state.getRawParameterValue("mpePitch")->load()==1,"MPE pressure schema 23 migration");
  check(memorylab::patch::apply(*p,patch).wasOk()&&memorylab::patch::encode(*p)==patch,"MPE pressure patch recall");
  juce::MemoryBlock host;
  p->getStateInformation(host);
  set(*p,"mpePressureDepth",0);
  p->setStateInformation(host.getData(),int(host.getSize()));
  check(memorylab::patch::encode(*p)==patch,"MPE pressure host recall");
  p->editingPart=1;
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  auto* expression=dynamic_cast<juce::Button*>(find(*editor,"expressionPage"));
  check(expression&&expression->onClick,"MPE pressure editor navigation");
  expression->onClick();
  check(find(*editor,"part2__mpePressureDepth")!=nullptr,"MPE pressure selected-part editor control");
  std::cout<<"PASS MPE pressure polarity, isolation, smoothing, sustain, reuse and recall\n";
  return 0;
 }
 if(argc==2&&std::string(argv[1])=="--mpe-timbre-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  auto p=std::make_unique<MemoryLabProcessor>();
  for(int part=0;part<4;++part){
   const auto id=MemoryLabProcessor::partId(part,"mpeTimbreDepth");
   auto* parameter=p->state.getParameter(id);
   check(parameter&&parameter==p->getParameters()[518+part]&&parameter->getDefaultValue()==.5f,"MPE timbre append/default");
  }
  mpeCutoffAudioChecks(*p,true);
  set(*p,"mpePressureDepth",1);
  set(*p,"mpeTimbreDepth",1.5f);
  set(*p,"part2__mpeTimbreDepth",-1);
  const auto patch=memorylab::patch::encode(*p);
  auto old=juce::parseXML(patch);
  old->setAttribute("schemaVersion",24);stripSawShape(*old);
  for(int i=old->getNumChildElements()-1;i>=0;--i){
   auto* entry=old->getChildElement(i);
   if(entry->getStringAttribute("id").endsWith("mpeTimbreDepth")||(entry->getStringAttribute("id").endsWith("env3Lfo1Depth")||entry->getStringAttribute("id").endsWith("extendedLowPass")))old->removeChildElement(entry,true);
  }
  check(memorylab::patch::apply(*p,old->toString()).wasOk()&&p->state.getRawParameterValue("mpeTimbreDepth")->load()==0&&p->state.getRawParameterValue("mpePressureDepth")->load()==1,"MPE timbre schema 24 migration");
  check(memorylab::patch::apply(*p,patch).wasOk()&&memorylab::patch::encode(*p)==patch,"MPE timbre patch recall");
  juce::MemoryBlock host;
  p->getStateInformation(host);
  set(*p,"mpeTimbreDepth",0);
  p->setStateInformation(host.getData(),int(host.getSize()));
  check(memorylab::patch::encode(*p)==patch,"MPE timbre host recall");
  p->editingPart=1;
  auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  auto* filter=dynamic_cast<juce::Button*>(find(*editor,"familyPage"));
  check(filter&&filter->onClick,"MPE timbre filter navigation");
  filter->onClick();
  auto* routes=dynamic_cast<juce::Button*>(find(*editor,"filterModRoutesPage"));
  check(routes&&routes->onClick,"MPE timbre routes navigation");
  routes->onClick();
  check(find(*editor,"part2__mpeTimbreDepth")!=nullptr,"MPE timbre selected-part editor control");
  std::cout<<"PASS CC 74 polarity, isolation, sustain, reuse and recall\n";
  return 0;
 }
 if(argc==2&&std::string(argv[1])=="--envelope-character-test"){juce::ScopedJuceInitialiser_GUI gui;envelopeCharacterChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--integration-test"){juce::ScopedJuceInitialiser_GUI gui;integrationChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--polarity-test"){juce::ScopedJuceInitialiser_GUI gui;polarityChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--pattern-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  patternChecks();return 0;
 }
 if(argc==2&&std::string(argv[1])=="--independent-arp-test"){
  juce::ScopedJuceInitialiser_GUI gui;
  independentArpChecks();return 0;
 }
 if(argc==2&&std::string(argv[1])=="--part-test"){juce::ScopedJuceInitialiser_GUI gui;partWrapperChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--playing-test"){juce::ScopedJuceInitialiser_GUI gui;playingChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--saw-bank-test"){juce::ScopedJuceInitialiser_GUI gui;sawBankChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--glide-test"){juce::ScopedJuceInitialiser_GUI gui;glideChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--motion-lane-test"){juce::ScopedJuceInitialiser_GUI gui;motionLaneChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--modern-filter-test"){juce::ScopedJuceInitialiser_GUI gui;modernFilterChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--vco-mix-test"){juce::ScopedJuceInitialiser_GUI gui;vcoMixChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--routing-test"){juce::ScopedJuceInitialiser_GUI gui;routingChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--four-envelope-test"){juce::ScopedJuceInitialiser_GUI gui;fourEnvelopeChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--tab-test"){juce::ScopedJuceInitialiser_GUI gui;tabSwitchChecks();return 0;}
 juce::ScopedJuceInitialiser_GUI gui;
#if JUCE_WINDOWS
 if(argc==2&&std::string(argv[1])=="--uia-lifecycle-test"){uiaLifecycleChecks();return 0;}
#endif
 if(argc==2&&std::string(argv[1])=="--automation-test"){automationChecks();return 0;}
 if(argc==3&&std::string(argv[1])=="--navigation-folder"){checkNavigationFolder(juce::File(juce::String::fromUTF8(argv[2])));return 0;}
 if(argc==2&&std::string(argv[1])=="--navigation-test"){juce::ScopedJuceInitialiser_GUI gui;patchNavigationChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--drop-test"){juce::ScopedJuceInitialiser_GUI gui;patchDropChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--patch-test"){patchChecks();return 0;}
 if(argc==3&&std::string(argv[1])=="--check-patch-file"){
  auto p=std::make_unique<MemoryLabProcessor>();
  auto result=memorylab::patch::load(*p,juce::File(juce::String::fromUTF8(argv[2])));
  if(result.failed())throw std::runtime_error(result.getErrorMessage().toStdString());
  auto recalled=std::make_unique<MemoryLabProcessor>();
  check(memorylab::patch::apply(*recalled,memorylab::patch::encode(*p)).wasOk(),"loaded patch cannot roundtrip");
  check(memorylab::patch::encode(*recalled)==memorylab::patch::encode(*p),"loaded patch values changed on roundtrip");
  std::cout<<"PASS read-only patch file validation and recall roundtrip\n";return 0;
 }
 if(argc==2&&std::string(argv[1])=="--motion-test"){motionChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--motion-clock-test"){motionClockChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--randomizer-test"){randomizerChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--arp-dice-test"){juce::ScopedJuceInitialiser_GUI gui;arpDiceChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--linked-knobs-test"){juce::ScopedJuceInitialiser_GUI gui;linkedKnobChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--expression-test"){expressionChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--preset-test"){presetChecks();return 0;}
 if(argc==2&&std::string(argv[1])=="--lfo2-test"){lfo2Checks();return 0;}
 if(argc==2&&std::string(argv[1])=="--four-lfo-test"){fourLfoChecks();return 0;}
 if(argc==3&&std::string(argv[1])=="--factory-patches"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();check(folder.isDirectory(),"factory patch export folder");
  auto p=std::make_unique<MemoryLabProcessor>();
  for(int i=0;i<int(memorylab::presets::bank().size());++i){check(memorylab::presets::load(*p,i),"factory patch load");check(memorylab::patch::save(*p,folder.getChildFile(juce::String(i+1)+".mlpatch")).wasOk(),"factory patch export");}return 0;
 }
 if(argc==3&&std::string(argv[1])=="--filter-modulation-previews"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();auto p=std::make_unique<MemoryLabProcessor>();auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  set(*p,"filterModEnvProfile",.7f);set(*p,"filterModLfoRes",2);set(*p,"resonance",1);set(*p,"modernProfile",.3f);auto*page=dynamic_cast<juce::Button*>(find(*editor,"filterModRoutesPage"));check(page&&bool(page->onClick),"filter mod preview page");
  for(int mode:{0,1}){set(*p,"modernEnabled",float(mode));set(*p,"filterFamily",mode==0?1.f:0.f);page->onClick();for(int width:{1040,832}){editor->setSize(width,width==1040?740:592);juce::Timer::callPendingTimersSynchronously();auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1);auto stream=folder.getChildFile("routes-"+juce::String(mode)+"-"+juce::String(width)+".png").createOutputStream();check(bool(stream),"filter route preview stream");stream->setPosition(0);stream->truncate();juce::PNGImageFormat png;check(png.writeImageToStream(image,*stream),"filter route preview encode");}}
  return 0;
 }
 if(argc==3&&std::string(argv[1])=="--envelope-character-previews"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();auto p=std::make_unique<MemoryLabProcessor>();auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  const char*prefixes[]{"amp","flt","env3","env4"};const char*pages[]{"ampEnvelopePage","filterEnvelopePage","env3Page","env4Page"};
  for(int source=0;source<4;++source){const juce::String prefix(prefixes[source]);set(*p,(prefix+"Attack").toRawUTF8(),1000);set(*p,(prefix+"Curve").toRawUTF8(),1);set(*p,(prefix+"TimeScale").toRawUTF8(),.5f);
   auto*page=dynamic_cast<juce::Button*>(find(*editor,pages[source]));check(page&&bool(page->onClick),"envelope preview page");page->onClick();
   for(int width:{1040,832}){editor->setSize(width,width==1040?740:592);juce::Timer::callPendingTimersSynchronously();auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1);auto stream=folder.getChildFile(prefix+"-"+juce::String(width)+".png").createOutputStream();check(bool(stream),"envelope preview stream");stream->setPosition(0);stream->truncate();juce::PNGImageFormat png;check(png.writeImageToStream(image,*stream),"envelope preview encode");}
  }return 0;
 }
 if(argc==3&&std::string(argv[1])=="--polarity-previews"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();
  auto p=std::make_unique<MemoryLabProcessor>();auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
  for(int source=1;source<=4;++source){const auto prefix=source==1?juce::String("lfo"):"lfo"+juce::String(source);set(*p,(prefix+"Rate").toRawUTF8(),1);set(*p,(prefix+"Unipolar").toRawUTF8(),1);
   auto*page=dynamic_cast<juce::Button*>(find(*editor,source==1?"motionClockPage":"motion"+juce::String(source)+"ClockPage"));check(page&&bool(page->onClick),"polarity preview page");page->onClick();
   for(int width:{1040,832}){editor->setSize(width,width==1040?740:592);juce::Timer::callPendingTimersSynchronously();auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1);auto stream=folder.getChildFile("clock"+juce::String(source)+"-"+juce::String(width)+".png").createOutputStream();check(bool(stream),"preview stream");stream->setPosition(0);stream->truncate();juce::PNGImageFormat png;check(png.writeImageToStream(image,*stream),"polarity preview encode");}
  }return 0;
 }
 if(argc==3&&std::string(argv[1])=="--integration-patches"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();check(folder.isDirectory(),"integration patch folder");
  for(int i=0;i<3;++i){auto p=std::make_unique<MemoryLabProcessor>();integrationSetup(*p,i);if(i==0)for(int part=1;part<=4;++part)set(*p,("part"+juce::String(part)+"Channel").toRawUTF8(),0);if(i==1)set(*p,"splitNote",55);check(memorylab::patch::save(*p,folder.getChildFile("context-"+juce::String(i)+".mlpatch")).wasOk(),"integration patch export");}return 0;
 }
 if(argc==3&&std::string(argv[1])=="--dice-patches"){
  juce::File folder(juce::String::fromUTF8(argv[2]));folder.createDirectory();check(folder.isDirectory(),"dice patch export folder");
  for(unsigned seed=0;seed<4;++seed){auto p=std::make_unique<MemoryLabProcessor>();set(*p,"drive",0);set(*p,"depth",0);check(memorylab::randomizer::roll(*p,seed),"dice sample generation");check(memorylab::patch::save(*p,folder.getChildFile("seed-"+juce::String(seed)+".mlpatch")).wasOk(),"dice sample save");}
  std::cout<<"PASS: four seeded random patches saved; both drives bypassed for listening fixtures\n";return 0;
 }
 if(argc==2){
  check(std::string(argv[1]).rfind("--",0)!=0,"unknown smoke test option");
  auto processor=std::make_unique<MemoryLabProcessor>();auto editor=std::unique_ptr<juce::AudioProcessorEditor>(processor->createEditor());
  const juce::File folder{juce::String::fromUTF8(argv[1])};folder.createDirectory();check(folder.isDirectory(),"snapshot folder");
  processor->setPatchTitle("Joyful Riffing Patch");
  auto snapshot=[&](const char*name){juce::Thread::sleep(40);juce::Timer::callPendingTimersSynchronously();auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1);auto stream=folder.getChildFile(name).createOutputStream();check(bool(stream),"snapshot stream");stream->setPosition(0);stream->truncate();juce::PNGImageFormat png;check(png.writeImageToStream(image,*stream),"snapshot encoding");};
  auto*sounds=dynamic_cast<juce::Button*>(find(*editor,"presetPage"));check(sounds&&bool(sounds->onClick),"SOUNDS page missing");sounds->onClick();snapshot("presets.png");editor->setSize(832,592);snapshot("presets-compact.png");editor->setSize(1040,740);
  auto*dice=dynamic_cast<juce::Button*>(find(*editor,"dicePage"));check(dice&&bool(dice->onClick),"dice navigation missing");dice->onClick();snapshot("dice.png");
  auto*lock=dynamic_cast<juce::ToggleButton*>(find(*editor,"lockMotion"));check(lock&&bool(lock->onClick),"dice motion lock missing");lock->setToggleState(true,juce::dontSendNotification);lock->onClick();
  auto*roll=dynamic_cast<juce::Button*>(find(*editor,"rollPatch"));check(roll&&bool(roll->onClick),"dice roll missing");roll->onClick();snapshot("dice-rolled.png");editor->setSize(832,592);snapshot("dice-compact.png");editor->setSize(1040,740);
  auto*bypass=dynamic_cast<juce::ToggleButton*>(find(*editor,"diceBypassDrives"));check(bypass&&bool(bypass->onClick),"dice bypass checkbox missing");bypass->setToggleState(true,juce::dontSendNotification);bypass->onClick();roll->onClick();snapshot("dice-bypass.png");editor->setSize(832,592);snapshot("dice-bypass-compact.png");editor->setSize(1040,740);
  auto*init=dynamic_cast<juce::Button*>(find(*editor,"initPatch"));check(init&&bool(init->onClick),"INIT missing on dice");init->onClick();auto*voice=dynamic_cast<juce::Button*>(find(*editor,"voicePage"));check(voice&&bool(voice->onClick),"voice navigation missing");voice->onClick();
  snapshot("voice.png");auto*parts=dynamic_cast<juce::Button*>(find(*editor,"partsPage"));check(parts&&bool(parts->onClick),"PARTS navigation missing");parts->onClick();snapshot("parts-single.png");set(*processor,"partMode",2);set(*processor,"splitNote",60);snapshot("parts-split.png");editor->setSize(832,592);snapshot("parts-compact.png");editor->setSize(1040,740);set(*processor,"partMode",3);snapshot("parts-layer4.png");auto*editSecond=dynamic_cast<juce::Button*>(find(*editor,"editPart2"));check(editSecond&&bool(editSecond->onClick),"part2 selection missing");editSecond->onClick();set(*processor,"part2__cutoff",300);snapshot("part2-voice.png");init->onClick();voice->onClick();
  auto*expression=dynamic_cast<juce::Button*>(find(*editor,"expressionPage"));check(expression&&bool(expression->onClick),"expression page missing");expression->onClick();snapshot("expression.png");set(*processor,"ampVelocity",0);set(*processor,"filterVelocity",.5f);snapshot("expression-velocity.png");set(*processor,"keyTrack",1);snapshot("expression-tracking.png");editor->setSize(832,592);snapshot("expression-compact.png");editor->setSize(1040,740);init->onClick();voice->onClick();
  auto*cutoff=dynamic_cast<juce::Slider*>(find(*editor,"cutoff"));check(cutoff,"cutoff control missing");cutoff->setValue(2000,juce::sendNotificationSync);check(std::abs(processor->state.getRawParameterValue("cutoff")->load()-2000)<1,"cutoff attachment");
  expression->onClick();set(*processor,"stereoSpread",.75f);snapshot("stereo-spread.png");editor->setSize(832,592);snapshot("stereo-spread-compact.png");editor->setSize(1040,740);set(*processor,"stereoSpread",0);
  auto*motion=dynamic_cast<juce::Button*>(find(*editor,"motionPage"));check(motion&&bool(motion->onClick),"motion page missing");motion->onClick();snapshot("motion.png");auto*secondPage=dynamic_cast<juce::Button*>(find(*editor,"motion2Page"));check(secondPage&&bool(secondPage->onClick),"LFO 2 page missing");secondPage->onClick();snapshot("motion2.png");set(*processor,"lfo2Cutoff",1);snapshot("motion2-active.png");auto*secondClock=dynamic_cast<juce::Button*>(find(*editor,"motion2ClockPage"));check(secondClock&&bool(secondClock->onClick),"CLOCK 2 missing");secondClock->onClick();snapshot("motion2-clock.png");editor->setSize(832,592);snapshot("motion2-compact.png");editor->setSize(1040,740);set(*processor,"lfo2Cutoff",0);motion->onClick();for(int source:{3,4}){auto*sourcePage=dynamic_cast<juce::Button*>(find(*editor,"motion"+juce::String(source)+"Page"));check(sourcePage&&bool(sourcePage->onClick),"new LFO page missing");sourcePage->onClick();const auto normalName="motion"+std::to_string(source)+".png";snapshot(normalName.c_str());auto*clockPage=dynamic_cast<juce::Button*>(find(*editor,"motion"+juce::String(source)+"ClockPage"));check(clockPage&&bool(clockPage->onClick),"new clock missing");clockPage->onClick();const auto clockName="motion"+std::to_string(source)+"-clock.png";snapshot(clockName.c_str());editor->setSize(832,592);const auto compactName="motion"+std::to_string(source)+"-compact.png";snapshot(compactName.c_str());editor->setSize(1040,740);}motion->onClick();
  set(*processor,"lfoShape",1);snapshot("motion-triangle.png");set(*processor,"lfoShape",2);snapshot("motion-saw.png");set(*processor,"lfoShape",3);snapshot("motion-pulse.png");set(*processor,"lfoShape",0);
  auto*clock=dynamic_cast<juce::Button*>(find(*editor,"motionClockPage"));check(clock&&bool(clock->onClick),"motion clock page missing");clock->onClick();snapshot("motion-clock.png");set(*processor,"lfoSync",1);set(*processor,"lfoRetrigger",0);snapshot("motion-clock-sync.png");editor->setSize(832,592);snapshot("motion-clock-compact.png");editor->setSize(1040,740);set(*processor,"lfoSync",0);set(*processor,"lfoRetrigger",1);motion->onClick();
  auto*vibrato=dynamic_cast<juce::Slider*>(find(*editor,"vibrato"));check(vibrato,"vibrato control missing");vibrato->setValue(8,juce::sendNotificationSync);check(std::abs(processor->state.getRawParameterValue("vibrato")->load()-8)<.01,"vibrato attachment");
  auto*envelopes=dynamic_cast<juce::Button*>(find(*editor,"envelopePage"));check(envelopes&&bool(envelopes->onClick),"envelope page missing");envelopes->onClick();snapshot("amplitude.png");
  auto*attack=dynamic_cast<juce::Slider*>(find(*editor,"ampAttack"));check(attack,"amplitude attack control missing");attack->setValue(500,juce::sendNotificationSync);check(std::abs(processor->state.getRawParameterValue("ampAttack")->load()-500)<1,"amplitude attack attachment");snapshot("amplitude-edited.png");
  auto*filter=dynamic_cast<juce::Button*>(find(*editor,"filterEnvelopePage"));check(filter&&bool(filter->onClick),"filter envelope page missing");filter->onClick();snapshot("filter-envelope.png");
  auto*hold=dynamic_cast<juce::Slider*>(find(*editor,"fltHold"));check(hold,"filter hold control missing");hold->setValue(250,juce::sendNotificationSync);check(std::abs(processor->state.getRawParameterValue("fltHold")->load()-250)<1,"filter hold attachment");
  editor->setSize(832,592);snapshot("compact.png");
  auto*arpPage=dynamic_cast<juce::Button*>(find(*editor,"arpPage"));check(arpPage&&bool(arpPage->onClick),"arp page missing");arpPage->onClick();snapshot("arp-compact.png");
  auto*gate=dynamic_cast<juce::Slider*>(find(*editor,"arpGate"));check(gate,"arp gate missing");gate->setValue(30,juce::sendNotificationSync);check(processor->state.getRawParameterValue("arpGate")->load()==30,"arp gate attachment");
  auto*on=dynamic_cast<juce::Slider*>(find(*editor,"arpOn"));check(on,"arp on missing");on->setValue(1,juce::sendNotificationSync);
  for(int source:{3,4}){auto*b=dynamic_cast<juce::Button*>(find(*editor,"env"+juce::String(source)+"Page"));b->onClick();snapshot(("env"+std::to_string(source)+".png").c_str());editor->setSize(832,592);snapshot(("env"+std::to_string(source)+"-compact.png").c_str());editor->setSize(1040,740);}
  {auto*b=dynamic_cast<juce::Button*>(find(*editor,"envelopeRoutesPage"));b->onClick();snapshot("envelope-routes.png");editor->setSize(832,592);snapshot("envelope-routes-compact.png");editor->setSize(1040,740);}
  {auto*b=dynamic_cast<juce::Button*>(find(*editor,"oscMixPage"));b->onClick();snapshot("osc-mix.png");editor->setSize(832,592);snapshot("osc-mix-compact.png");editor->setSize(1040,740);}
  {
   const auto before=memorylab::patch::encode(*processor);
   auto* b=dynamic_cast<juce::Button*>(find(*editor,"sawPage"));
   check(b&&b->isVisible(),"saw page");
   b->onClick();processor->setSawBanks(0,0);
   const auto title=processor->patchTitle();
   processor->setPatchTitle("082 - 01 Slipstream - Focus");
   snapshot("single-saws.png");
   processor->setPatchTitle(title);
   processor->setSawBanks(0,7);
   set(*processor,"osc2SawLevel",.35f);set(*processor,"sawLevel",.45f);
   set(*processor,"bank1Spacing",55);set(*processor,"bank2Detune",34);
   set(*processor,"bank2Spacing",-45);set(*processor,"bank2Balance",-60);
   snapshot("saw-banks.png");editor->setSize(832,592);snapshot("saw-banks-compact.png");
   editor->setSize(1040,740);check(memorylab::patch::apply(*processor,before).wasOk(),"preview restore");
  }
  {auto*b=dynamic_cast<juce::Button*>(find(*editor,"osc1PwmPage"));check(b&&bool(b->onClick),"OSC 1 PWM preview page");b->onClick();snapshot("osc1-pwm.png");editor->setSize(832,592);snapshot("osc1-pwm-compact.png");editor->setSize(1040,740);}
  arpPage->onClick();processor->prepareToPlay(48000,512);for(int note:{60,63,67})processor->keyboard.noteOn(1,note,.8f);
  juce::AudioBuffer<float>arpAudio(2,512);juce::MidiBuffer arpMidi;double arpEnergy=0;
  for(int block=0;block<8;++block){processor->processBlock(arpAudio,arpMidi);arpEnergy+=power(arpAudio);}
  if(arpEnergy<=1e-6)throw std::runtime_error("arp screen keyboard silent: energy="+std::to_string(arpEnergy)+" on="+std::to_string(processor->state.getRawParameterValue("arpOn")->load())+" voices="+std::to_string(processor->voiceCount.load()));
  check(processor->arpStep.load()==0,"arp did not use prepared sample rate");
  editor->setSize(1040,740);snapshot("arp.png");
  {
   auto original=memorylab::patch::encode(*processor);
   fourPartArpExample(*processor);
   renderArpExample(folder);
   auto* page=dynamic_cast<juce::Button*>(find(*editor,"partArpPage"));
   check(page&&bool(page->onClick),"arp parts preview");
   page->onClick();snapshot("part-arps.png");
   editor->setSize(832,592);snapshot("part-arps-compact.png");editor->setSize(1040,740);
   crosswindExample(*processor);
   renderArpExample(folder,true);
   auto* edit=dynamic_cast<juce::Button*>(find(*editor,"localArpEdit1"));
   check(edit&&bool(edit->onClick),"pattern preview");
   edit->onClick();snapshot("rhythm.png");
   editor->setSize(832,592);snapshot("rhythm-compact.png");editor->setSize(1040,740);
   dice->onClick();
   auto* arpDice=dynamic_cast<juce::Button*>(find(*editor,"diceArpTab"));
   check(arpDice&&bool(arpDice->onClick),"ARP Dice preview");
   processor->setPatchTitle("Crosswind");
   arpDice->onClick();
   for(auto id:{"lockArpOrder","lockArpRhythm","lockArpGate","lockArpOctaves","lockArpDivision"}){
    auto* control=dynamic_cast<juce::Button*>(find(*editor,id));
    check(control&&bool(control->onClick),"ARP Dice preview lock");
    control->setToggleState(true,juce::dontSendNotification);control->onClick();
   }
   snapshot("dice-arp.png");
   editor->setSize(832,592);snapshot("dice-arp-compact.png");editor->setSize(1040,740);
   check(memorylab::randomizer::roll(*processor,42),"ARP velocity preview");
   check(memorylab::patch::save(*processor,folder.getChildFile("Crosswind - P1 Velocity.mlpatch")).wasOk(),"ARP Dice export");
   check(memorylab::patch::apply(*processor,original).wasOk(),"restore preview");
  }
  {
   const auto before=memorylab::patch::encode(*processor);
   const auto name=processor->patchTitle();
   crosswindExample(*processor);
   processor->setPatchTitle("Crosswind");
   voice->onClick();
   auto* mode=dynamic_cast<juce::ComboBox*>(find(*editor,"linkMode"));
   check(mode,"link preview");
   mode->setSelectedId(MemoryLabProcessor::LinkSession::Relative,juce::sendNotificationSync);
   for(auto id:{"linkPart2","linkPart3","linkPart4","linkDirection2","linkDirection4","linkWrap"}){
    auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
    check(b&&bool(b->onClick),"link preview button");
    b->setToggleState(true,juce::dontSendNotification);b->onClick();
   }
   processor->navigation.current=folder.getChildFile("Crosswind.mlpatch");
   processor->navigation.before=before;
   processor->navigation.title=name;
   processor->navigation.previous=folder.getChildFile("Joyful Riffing Patch.mlpatch");
   snapshot("linked-knobs.png");
   editor->setSize(832,592);snapshot("linked-knobs-compact.png");editor->setSize(1040,740);
   mode->setSelectedId(MemoryLabProcessor::LinkSession::Off,juce::sendNotificationSync);
   check(memorylab::patch::apply(*processor,before).wasOk(),"restore link preview");
   processor->navigation={};
   processor->setPatchTitle(name);
  }
  {
   auto before=memorylab::patch::encode(*processor);
   auto* parts=dynamic_cast<juce::Button*>(find(*editor,"partsPage"));
   auto* sequence=dynamic_cast<juce::Button*>(find(*editor,"motionLanePage"));
   check(parts&&sequence,"motion navigation");
   memorylab::MotionLane lane;lane.enabled=true;lane.style={memorylab::MotionShape::sine,72};
   processor->setMotionLane(0,lane);parts->onClick();sequence->onClick();snapshot("motion-sine.png");
   lane.style={memorylab::MotionShape::sawDown,80,false,false,true};
   processor->setMotionLane(0,lane);parts->onClick();sequence->onClick();
   editor->setSize(832,592);snapshot("motion-saw-compact.png");editor->setSize(1040,740);
   check(memorylab::patch::apply(*processor,before).wasOk(),"restore after motion previews");
   voice->onClick();
  }
  auto*drivePage=dynamic_cast<juce::Button*>(find(*editor,"drivePage"));check(drivePage&&bool(drivePage->onClick),"drive page missing");drivePage->onClick();snapshot("drive.png");
  set(*processor,"postFilterAmp",1);snapshot("voice-path.png");editor->setSize(832,592);snapshot("voice-path-compact.png");editor->setSize(1040,740);set(*processor,"postFilterAmp",0);
  auto*voiceDrive=dynamic_cast<juce::Slider*>(find(*editor,"voiceDrive"));check(voiceDrive,"voice drive knob missing");voiceDrive->setValue(24,juce::sendNotificationSync);check(processor->state.getRawParameterValue("voiceDrive")->load()==24,"voice drive attachment");
  editor->setSize(832,592);snapshot("drive-compact.png");auto*oscPage=dynamic_cast<juce::Button*>(find(*editor,"oscPage"));check(oscPage&&bool(oscPage->onClick),"oscillator page missing");oscPage->onClick();snapshot("osc-compact.png");editor->setSize(1040,740);snapshot("osc.png");set(*processor,"noiseLevel",.35f);set(*processor,"sawLevel",0);set(*processor,"pulseLevel",0);snapshot("noise.png");editor->setSize(832,592);snapshot("noise-compact.png");auto*familyPage=dynamic_cast<juce::Button*>(find(*editor,"familyPage"));check(familyPage&&bool(familyPage->onClick),"family page missing");familyPage->onClick();editor->setSize(1040,740);snapshot("filter-classic.png");set(*processor,"filterFamily",1);snapshot("filter-lp4.png");set(*processor,"filterFamily",2);snapshot("filter-bp4.png");set(*processor,"filterFamily",3);snapshot("filter-blend.png");editor->setSize(832,592);snapshot("filter-compact.png");auto*modern=dynamic_cast<juce::Button*>(find(*editor,"modernFilterPage"));check(modern&&bool(modern->onClick),"modern page missing");modern->onClick();set(*processor,"modernEnabled",1);set(*processor,"modernProfile",0);set(*processor,"modernBandwidth",.25f);set(*processor,"cutoff",1800);set(*processor,"resonance",1);editor->setSize(1040,740);snapshot("modern-bp4.png");set(*processor,"modernBandwidth",4);snapshot("modern-wide.png");set(*processor,"modernProfile",1);snapshot("modern-lp4.png");editor->setSize(832,592);snapshot("modern-compact.png");set(*processor,"modernEnabled",0);
  std::cout<<"PASS: Voice/Motion/Amplitude/Filter/ARP editor pages, parameter attachments, arp keyboard audio and compact snapshots; previews "<<folder.getFullPathName()<<"\n";return 0;
 }
 auto p=std::make_unique<MemoryLabProcessor>();
 check(p->state.getRawParameterValue("drive")->load()==0,"fresh instance starts driven");
 check(memorylab::presets::load(*p,8),"original starting sound unavailable");
 p->setPlayConfigDetails(0,2,48000,512);p->prepareToPlay(48000,512);
 juce::AudioBuffer<float>a(2,512);juce::MidiBuffer midi;
 midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),127);p->processBlock(a,midi);
 check(power(a)>1e-6,"note silent");for(int i=0;i<127;++i)check(a.getSample(0,i)==0,"note started early");
 for(int i=0;i<512;++i)check(a.getSample(0,i)==a.getSample(1,i),"stereo mismatch");check(midi.isEmpty(),"MIDI leaked out");
 // Original Start must preserve the historical native default sound exactly.
 auto native=std::make_unique<memorylab::Synth>();native->prepare(48000);float reference[512]{};
 memorylab::Event note{127,memorylab::EventKind::NoteOn,60,100/127.};native->render(reference,512,&note,1);
 for(int i=0;i<512;++i)check(reference[i]==a.getSample(0,i),"wrapper default differs from native");
 // Channel 2 notes survive CC120 (all sound off) on channel 1.
 p->prepareToPlay(48000,512);midi.addEvent(juce::MidiMessage::noteOn(2,60,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::controllerEvent(1,120,0),200);p->processBlock(a,midi);check(power(a)>1e-6,"CC120 leaked across channels");
 midi.addEvent(juce::MidiMessage::controllerEvent(2,120,0),0);p->processBlock(a,midi);check(power(a)==0,"CC120 failed silence");
 // Sustain note-off mapping and pedal release.
 p->prepareToPlay(48000,512);midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::controllerEvent(1,64,127),100);midi.addEvent(juce::MidiMessage::noteOff(1,60),200);p->processBlock(a,midi);
 for(int i=0;i<80;++i)p->processBlock(a,midi);check(power(a)>1e-6,"sustain did not hold");
 midi.addEvent(juce::MidiMessage::controllerEvent(1,64,0),0);p->processBlock(a,midi);for(int i=0;i<120;++i)p->processBlock(a,midi);check(power(a)<1e-12,"sustain release stuck");
 // Full state serialization; no factory-preset requirement for this first build.
 set(*p,"drive",9);set(*p,"profile",.5f);set(*p,"pressure",1);juce::MemoryBlock state;p->getStateInformation(state);
 auto restored=std::make_unique<MemoryLabProcessor>();restored->setStateInformation(state.getData(),int(state.getSize()));
 check(std::abs(restored->state.getRawParameterValue("drive")->load()-9)<1e-5,"drive state restore");check(std::abs(restored->state.getRawParameterValue("profile")->load()-.5f)<1e-5,"profile state restore");
 check(restored->state.getRawParameterValue("pressure")->load()==1,"pressure state restore");
 // New envelope values survive state recall; legacy state resets absent stages.
 set(*p,"ampAttack",750);set(*p,"fltHold",250);p->getStateInformation(state);restored->setStateInformation(state.getData(),int(state.getSize()));
 check(std::abs(restored->state.getRawParameterValue("ampAttack")->load()-750)<1,"envelope state recall");
 check(std::abs(restored->state.getRawParameterValue("fltHold")->load()-250)<1,"filter hold state recall");
 auto legacy=p->state.copyState();for(int i=legacy.getNumChildren()-1;i>=0;--i){const auto id=legacy.getChild(i).getProperty("id").toString();if(id.startsWith("amp")||id.startsWith("flt"))legacy.removeChild(i,nullptr);}
 legacy.setProperty("version",1,nullptr);auto xml=legacy.createXml();juce::AudioProcessor::copyXmlToBinary(*xml,state);restored->setStateInformation(state.getData(),int(state.getSize()));
 check(std::abs(restored->state.getRawParameterValue("ampAttack")->load()-12)<.01,"legacy amp default migration");check(restored->state.getRawParameterValue("fltHold")->load()==0,"legacy filter default migration");
 check(std::abs(restored->state.getRawParameterValue("drive")->load()-9)<.01,"legacy old parameter lost");
 // Restore defaults before testing core mapping below.
 set(*p,"ampAttack",12);set(*p,"fltHold",0);
 // Raw controller mapping compared sample-for-sample with the same core events.
 for(int type=0;type<2;++type){p->prepareToPlay(48000,512);set(*p,"drive",5);set(*p,"profile",1);set(*p,"pressure",type?1.f:0.f);
  native->reset();native->dispatch({0,memorylab::EventKind::Parameter,0,type?1.:0.,0,memorylab::Param::PressureDepth});
  midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
  if(type)midi.addEvent(juce::MidiMessage::channelPressureChange(1,127),128);else midi.addEvent(juce::MidiMessage::pitchWheel(1,16383),128);
  p->processBlock(a,midi);memorylab::Event events[]={{0,memorylab::EventKind::NoteOn,60,100/127.},{128,type?memorylab::EventKind::ChannelPressure:memorylab::EventKind::PitchBend,0,1}};
  native->render(reference,512,events,2);for(int i=0;i<512;++i)check(reference[i]==a.getSample(0,i),"controller mapping parity");
 }
 // Block-size independence through the JUCE MIDI adapter.
 auto full=std::make_unique<MemoryLabProcessor>(),split=std::make_unique<MemoryLabProcessor>();full->prepareToPlay(48000,4096);split->prepareToPlay(48000,127);
 juce::AudioBuffer<float>large(2,4096),chunk(2,127);juce::MidiBuffer events;events.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),50);events.addEvent(juce::MidiMessage::pitchWheel(1,16383),500);events.addEvent(juce::MidiMessage::noteOff(1,60),2000);full->processBlock(large,events);
 for(int pos=0;pos<4096;pos+=127){int n=std::min(127,4096-pos);chunk.setSize(2,n,false,false,true);juce::MidiBuffer local;
  if(pos<=50&&50<pos+n)local.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),50-pos);
  if(pos<=500&&500<pos+n)local.addEvent(juce::MidiMessage::pitchWheel(1,16383),500-pos);
  if(pos<=2000&&2000<pos+n)local.addEvent(juce::MidiMessage::noteOff(1,60),2000-pos);
  split->processBlock(chunk,local);for(int i=0;i<n;++i)check(chunk.getSample(0,i)==large.getSample(0,pos+i),"wrapper block mismatch");
 }
 auto screen=std::make_unique<MemoryLabProcessor>();screen->prepareToPlay(48000,512);screen->keyboard.noteOn(1,60,.8f);double screenEnergy=0;
 for(int i=0;i<4;++i){midi.clear();screen->processBlock(a,midi);screenEnergy+=power(a);}check(screenEnergy>1e-6,"on-screen keyboard silent");screen->keyboard.noteOff(1,60,0);
 for(int i=0;i<140;++i){midi.clear();screen->processBlock(a,midi);}check(power(a)<1e-12,"on-screen keyboard stuck note");
 arpWrapperTests();voiceDriveChecks();oscillatorChecks();noiseChecks();filterFamilyChecks();
 std::cout<<"PASS: JUCE/native default parity, MIDI sample offsets, stereo, channel CC120 isolation, sustain, bend/pressure mapping, state recall, MIDI block partitioning and on-screen keyboard audio/release\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
