#pragma once
inline void crosswindExample(MemoryLabProcessor& p){
 using namespace memorylab;
 fourPartArpExample(p);
 p.setPartArp(0,PartArp{PartArp::Independent,2,1,2,34}.encode());
 p.setPartArp(1,PartArp{PartArp::Independent,2,0,1,62}.encode());
 p.setPartArp(2,PartArp{PartArp::Independent,2,2,2,29}.encode());
 ArpPattern lead,bass,pluck;
 lead.swing=9;
 for(int i:{1,4,7,9,12,14})lead.steps[i]=ArpStep{ArpStep::Rest}.encode();
 for(int i:{0,6,10})lead.steps[i]=ArpStep{ArpStep::Accent}.encode();
 lead.steps[3]=ArpStep{ArpStep::Hit,80,100,2}.encode();
 lead.steps[11]=ArpStep{ArpStep::Tie}.encode();
 lead.steps[15]=ArpStep{ArpStep::Hit,82,75,2,12}.encode();
 bass.length=15;
 bass.steps.fill(ArpStep{ArpStep::Rest}.encode());
 for(int i:{0,3,6,8,11,14})bass.steps[i]=ArpStep{ArpStep::Hit,100,100,1,i==14?12:0}.encode();
 bass.steps[1]=ArpStep{ArpStep::Tie}.encode();
 pluck.length=12;
 pluck.steps.fill(ArpStep{ArpStep::Rest}.encode());
 for(int i:{2,5,7,10})pluck.steps[i]=ArpStep{ArpStep::Hit,94,100,i==10?3:1,i==7?12:0}.encode();
 p.setPattern(0,lead);p.setPattern(1,bass);p.setPattern(2,pluck);
}

inline void patternChecks(){
 using namespace memorylab;
 ArpPattern pat;
 pat.length=4;pat.swing=25;
 pat.steps[0]=ArpStep{ArpStep::Accent,80,100,2,12}.encode();
 pat.steps[1]=ArpStep{ArpStep::Tie}.encode();
 pat.steps[2]=ArpStep{ArpStep::Rest}.encode();
 pat.steps[3]=ArpStep{ArpStep::Hit,75,100,1,-12}.encode();
 struct Trace{
  std::vector<int> on,off,keys;
  std::vector<double> levels;
 };
 auto run=[](const ArpPattern& pattern,int size,int frames){
  Arpeggiator clock;
  Trace trace;
  int now=0;
  auto emit=[&](EventKind k,int n,double v,int ch){
   check(ch==2,"arp channel changed");
   if(k==EventKind::NoteOn){
    trace.on.push_back(now);trace.keys.push_back(n);trace.levels.push_back(v);
   }else trace.off.push_back(now);
  };
  clock.note(2,60,.5,emit);clock.note(2,64,.5,emit);
  while(now<frames)clock.render(std::min(size,frames-now),48000.,120.,2,0,1,.5,emit,
   [&](int,int length){now+=length;},pattern,1);
  clock.clearChannel(2,emit);
  check(trace.on.size()==trace.off.size(),"unbalanced pattern notes");
  return trace;
 };
 auto events=run(pat,97,24000);
 check(events.on==std::vector<int>({0,3750,19500})&&events.off==std::vector<int>({1875,9750,21750}),"swing/tie/gate or ratchet");
 check(events.keys==std::vector<int>({72,72,52})&&events.levels==std::vector<double>({.5,.5,.375}),"transpose or velocity");
 pat.length=3;pat.swing=50;
 pat.steps.fill(ArpStep{ArpStep::Hit,150,100,4}.encode());
 auto odd=run(pat,1,36000);
 check(odd.on.size()==24&&odd.on[12]==21000&&odd.on[16]==24000&&odd.on[23]==35250,"odd length swing drift");
 pat.steps.fill(ArpStep{ArpStep::Hit,100,0}.encode());
 check(run(pat,113,36000).on.empty(),"zero chance");
 pat.steps.fill(ArpStep{ArpStep::Hit,100,50,3}.encode());
 const auto many=run(pat,113,480000);
 check(many.on.size()>30&&many.on.size()<210&&many.on==run(pat,480000,480000).on,"probability changed with buffer size");
 pat.steps.fill(ArpStep{ArpStep::Tie}.encode());
 check(run(pat,256,36000).on.empty(),"orphan tie");
 // Edit the first part while the second one is still running.
 struct Sink{
  PartAllocator::Layout zones{};
  int now=0;
  std::array<std::vector<int>,4> times;
  const auto& layout()const{return zones;}
  void resetPartInput(int){}
  void dispatch(const Event& e,unsigned mask,bool=false){
   if(e.kind==EventKind::NoteOn)for(int i=0;i<4;++i)if(mask&(1u<<i))times[i].push_back(now);
  }
 } sink;
 for(auto& z:sink.zones)z.voices=2;
 auto clocks=std::make_unique<PartArps>();
 std::array<PartArp,4> local{};
 local.fill({PartArp::Independent});
 ArpPatterns patterns;
 patterns[1].length=15;patterns[2].length=12;
 clocks->configure(sink,false,{},local,patterns);
 clocks->note(sink,0,60,.5);
 auto play=[&](int n){clocks->render(sink,n,48000.,120.,[&](int,int count){sink.now+=count;});};
 play(12500);
 patterns[0].steps.fill(ArpStep{ArpStep::Rest}.encode());
 clocks->configure(sink,false,{},local,patterns);
 play(83501);
 check(sink.times[0].size()==3&&sink.times[1].size()==17&&sink.times[1].back()==96000,"live edit interrupted clocks");
 check(clocks->position(1)==0&&clocks->position(2)==1&&clocks->position(3)==4,"loop positions");
 auto p=std::make_unique<MemoryLabProcessor>();
 crosswindExample(*p);
 const auto saved=patch::encode(*p);
 auto lead=p->patterns[0].load(),bass=p->patterns[1].load();
 p->swapParts(0,1);
 check(p->patterns[1].load()==lead&&p->patterns[0].load()==bass,"pattern swap");
 p->undoTransfer();check(patch::encode(*p)==saved,"pattern undo");
 p->copyPart(0,3);check(p->patterns[3].load()==lead,"pattern copy");
 p->setPattern(3,bass);check(!p->canUndoTransfer(),"stale pattern undo");
 check(patch::apply(*p,saved).wasOk()&&patch::encode(*p)==saved,"pattern reload");
 auto xml=juce::parseXML(saved);
 for(auto bad:{"0","-1","17","012","1x","1234567890"}){
  auto text=xml->getStringAttribute("arpPattern1");
  xml->setAttribute("arpPattern1",juce::String(bad)+text.substring(text.indexOfChar(',')));
  check(patch::apply(*p,xml->toString()).failed()&&patch::encode(*p)==saved,"invalid pattern length");
 }
 xml->setAttribute("arpPattern1","16,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");
 check(patch::apply(*p,xml->toString()).failed()&&patch::encode(*p)==saved,"invalid step data");
 juce::MemoryBlock host;
 p->getStateInformation(host);
 auto other=std::make_unique<MemoryLabProcessor>();
 other->setStateInformation(host.getData(),int(host.getSize()));
 check(patch::encode(*other)==saved,"pattern host reload");
 auto old=juce::AudioProcessor::getXmlFromBinary(host.getData(),int(host.getSize()));
 old->removeAttribute("arpPattern4");juce::AudioProcessor::copyXmlToBinary(*old,host);
 other->setPattern(2,bass);
 other->setStateInformation(host.getData(),int(host.getSize()));
 check(other->patterns[2].load()==bass,"partial host state applied");
 old->setAttribute("version",35);juce::AudioProcessor::copyXmlToBinary(*old,host);
 other->setStateInformation(host.getData(),int(host.getSize()));
 xml->setAttribute("schemaVersion",33);stripSawShape(*xml);
 check(patch::apply(*p,xml->toString()).wasOk()&&patch::encode(*p)==patch::encode(*other),"old pattern migration");
 for(auto& a:p->patterns)check(a.load()==ArpPattern{},"legacy rhythm not straight");
 crosswindExample(*p);
 // Repeat the same MIDI with different block boundaries, including a pedal release.
 check(patch::apply(*other,saved).wasOk(),"pattern restore for render");
 auto render=[](MemoryLabProcessor& proc,int size){
  constexpr int frames=144000;
  proc.prepareToPlay(48000,size);
  std::vector<float> samples(frames*2);
  for(int now=0;now<frames;now+=size){
   const int n=std::min(size,frames-now);
   juce::AudioBuffer<float> audio(2,n);
   juce::MidiBuffer midi;
   auto add=[&](int pos,juce::MidiMessage msg){if(pos>=now&&pos<now+n)midi.addEvent(msg,pos-now);};
   for(int key:{52,55,59}){
    add(8,juce::MidiMessage::noteOn(1,key,(juce::uint8)100));
    add(97031,juce::MidiMessage::noteOff(1,key));
   }
   add(94711,juce::MidiMessage::controllerEvent(1,64,127));
   add(123019,juce::MidiMessage::controllerEvent(1,64,0));
   proc.processBlock(audio,midi);
   for(int ch=0;ch<2;++ch)std::copy_n(audio.getReadPointer(ch),n,samples.data()+frames*ch+now);
  }
  return samples;
 };
 auto audio=render(*p,127);
 check(*std::max_element(audio.begin(),audio.end())>.001&&audio==render(*other,512),"pattern audio block dependence");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto click=[&](const char* id){
  auto* button=dynamic_cast<juce::Button*>(find(*editor,id));
  check(button&&button->isVisible()&&bool(button->onClick),"pattern navigation");button->onClick();
 };
 click("arpPage");click("partArpPage");click("localArpEdit1");
 click("rhythmREST");
 check(p->patterns[0].load().at(0).kind==ArpStep::Rest&&p->patterns[1].load()==bass,"rest scope");
 click("rhythmReset");
 auto* slider=dynamic_cast<juce::Slider*>(find(*editor,"rhythmPitch"));
 check(slider&&slider->isEnabled(),"pattern pitch unavailable");
 slider->setValue(-7,juce::sendNotificationSync);
 check(p->patterns[0].load().at(0).transpose==-7,"pitch ignored");
 click("rhythmBack");
 patch::initialise(*p);
 for(auto& a:p->patterns)check(a.load()==ArpPattern{},"init rhythm");
 std::cout<<"PASS pattern timing, edits, odds, recall, migration and controls\n";
}
