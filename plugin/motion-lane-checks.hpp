#pragma once

void motionLaneRangeChecks(){
 using namespace memorylab;
 struct Clock:juce::AudioPlayHead {
  double bpm=120,ppq=0;
  bool playing=true,tempo=true;
  juce::Optional<PositionInfo> getPosition()const override{
   PositionInfo position;
   if(tempo)position.setBpm(bpm);
   position.setPpqPosition(ppq);position.setIsPlaying(playing);
   return position;
  }
 } host;
 int contexts=0;
 for(double sr:{44100.,48000.,96000.,192000.})
 for(int block:{17,127,512})
 for(auto destination:{MotionDestination::cutoff,MotionDestination::profile,MotionDestination::resonance})
 for(bool modern:{false,true}){
  host=Clock{};
  auto active=std::make_unique<MemoryLabProcessor>();
  auto reference=std::make_unique<MemoryLabProcessor>();
  for(auto* p:{active.get(),reference.get()}){
   p->setPlayHead(&host);p->prepareToPlay(sr,block);
   set(*p,"partMode",3);set(*p,"part2__cutoff",700);
   set(*p,"part2__profile",.5f);
   set(*p,"part2__modernEnabled",modern?1.f:0.f);
   set(*p,"part2__lfoBpm",90);
   p->disabledParts=13; // Hear only part 2 while all four parts keep running.
  }
  MotionLane lane;lane.enabled=true;lane.destination=destination;
  lane.points={-63,-32,0,32,63,32,0,-32};
  active->setMotionLane(1,lane);
  juce::AudioBuffer<float> a(2,block),b(2,block);
  juce::MidiBuffer ma,mb;
  ma.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);mb=ma;
  double difference=0,energy=0;
  for(int frame=0;frame<4096;frame+=block){
   host.ppq=2+frame*2/sr;
   active->processBlock(a,ma);reference->processBlock(b,mb);
   for(int ch=0;ch<2;++ch)for(int i=0;i<block;++i){
    const double x=a.getSample(ch,i),y=b.getSample(ch,i);
    check(std::isfinite(x)&&std::isfinite(y),"motion destination produced nonfinite audio");
    difference+=std::abs(x-y);energy+=x*x;
   }
  }
  if(energy<=1e-8||difference<=1e-8)
   std::cerr<<"motion context sr="<<sr<<" block="<<block<<" destination="<<int(destination)<<" modern="<<modern<<" energy="<<energy<<" difference="<<difference<<"\n";
  check(energy>1e-8&&difference>1e-8,"motion destination did not affect active part");
  auto phase=[&]{return double(active->motionPositions[1].load());};
  auto verifyPhase=[&](double expected){
   expected-=std::floor(expected);
   check(std::abs(phase()-expected)<2e-6,"motion transport or tempo phase mismatch");
  };
  host.ppq=-1;host.bpm=180;
  active->processBlock(a,ma);verifyPhase(.75+block*180/(60*sr*4));
  host.ppq=17.5;host.bpm=60;
  active->processBlock(a,ma);verifyPhase(.375+block*60/(60*sr*4));
  host.playing=false;
  double before=phase();active->processBlock(a,ma);
  verifyPhase(before+block*60/(60*sr*4));
  host.tempo=false;
  before=phase();active->processBlock(a,ma);
  verifyPhase(before+block*90/(60*sr*4));
  host.playing=true;host.tempo=true;host.bpm=120;host.ppq=0;
  active->processBlock(a,ma);verifyPhase(block*120/(60*sr*4));
  for(const char* id:{"part2__cutoff","part2__profile","part2__modernProfile","part2__resonance"})
   check(active->state.getRawParameterValue(id)->load()==reference->state.getRawParameterValue(id)->load(),"motion changed base parameter");
  ++contexts;
 }
 std::cout<<"PASS motion range: "<<contexts<<" rate/block/destination/filter contexts, Play isolation, finite audio, tempo changes, negative/backward/forward transport, stopped continuation and fallback\n";
}

void motionWaveChecks(){
 using namespace memorylab;
 using Shape=MotionShape;
 MotionLane l;
 check(l.style.encode()==0,"legacy motion style");
 l.points={-63,17,-25,51,0,-32,19,11};
 const auto raw=l.encode();
 for(auto shape:{Shape::drawn,Shape::triangle,Shape::sine,Shape::sawUp,Shape::sawDown,Shape::square}){
  for(int flags=0;flags<8;++flags)for(int depth:{0,37,100}){
   l.style={shape,depth,bool(flags&1),bool(flags&2),bool(flags&4)};
   const auto word=l.style.encode();
   check(MotionStyle::valid(word)&&MotionStyle::decode(word).encode()==word&&l.encode()==raw,"motion style damaged points");
   for(int n=0;n<=512;++n){
    const auto x=l.sample(n/512.);
    check(std::isfinite(x)&&std::abs(x)<=.01*depth+1e-12,"motion depth bounds");
   }
  }
 }
 l.style={Shape::sine};
 check(std::abs(l.sample(.0625)-std::sin(3.141592653589793/8))<1e-12&&l.sample(.25)==1,"sine interpolated");
 l.style={Shape::triangle};
 check(l.sample(0)==-1&&l.sample(.5)==1&&l.sample(.875)==-.5,"triangle");
 l.style={Shape::sawUp};
 check(l.sample(0)==-1&&l.sample(.999)>.997&&l.sample(1)==-1,"ramp reset");
 l.style.reversed=true;
 check(l.sample(0)==1&&l.sample(.75)==-.5,"reverse saw");
 l.style={Shape::sawDown,40,true};
 check(l.sample(0)==-.4&&l.sample(.75)==.2,"inverted saw");
 l.style={Shape::square};
 check(l.sample(.49999)==1&&l.sample(.5)==-1&&l.sample(.99999)==-1&&l.sample(1)==1,"square duty");
 for(auto shape:{Shape::sawUp,Shape::sawDown,Shape::square}){
  l.style={shape,100,false,false,true};
  check(std::abs(l.sample(.999999)-l.sample(0))<.001&&std::abs(l.sample(.499999)-l.sample(.5))<.001,"smoothed edge");
 }
 l.style={Shape::drawn,50,true,true};
 check(l.sample(.125)==-.5*11./63.&&l.sample(0)==.5,"reverse drawn");
}
void motionLaneChecks(){
 motionWaveChecks();
 using namespace memorylab;
 struct PlayHead:juce::AudioPlayHead {
  double ppq=0;
  juce::Optional<PositionInfo> getPosition()const override{
   PositionInfo position;
   position.setBpm(120);position.setPpqPosition(ppq);position.setIsPlaying(true);
   return position;
  }
 } host;
 auto active=std::make_unique<MemoryLabProcessor>();
 auto reference=std::make_unique<MemoryLabProcessor>();
 for(auto* p:{active.get(),reference.get()}){
  p->setPlayHead(&host);
  p->prepareToPlay(48000,512);
  set(*p,"partMode",3);
  set(*p,"part2__cutoff",700);
 }
 const auto cleanPatch=patch::encode(*active);
 MotionLane lane;
 lane.enabled=true;
 lane.points={-63,-32,0,32,63,32,0,-32};
 check(MotionLane{}.encode()==0&&MotionLane::valid(lane.encode()),"motion lane encoding");
 check(lane.sample(0)==-1&&lane.sample(.5)==1&&std::abs(lane.sample(.9375)+.754)<.002,"motion curve playback");
 active->setMotionLane(1,lane);
 const auto encoded=patch::encode(*active);
 check(patch::apply(*reference,encoded).wasOk()&&reference->motionLanes[1].load()==lane.encode(),"motion patch recall");
 juce::MemoryBlock state;
 active->getStateInformation(state);
 reference->motionLanes[1]=0;
 reference->setStateInformation(state.getData(),int(state.getSize()));
 check(reference->motionLanes[1].load()==lane.encode(),"motion project state recall");
 auto broken=juce::parseXML(encoded);
 broken->setAttribute("motionLane2","ffffffffffffffff");
 check(patch::apply(*reference,broken->toString()).failed()&&patch::encode(*reference)==encoded,"invalid motion patch changed state");
 auto legacy=juce::parseXML(cleanPatch);legacy->setAttribute("schemaVersion",27);stripSawShape(*legacy);
 check(patch::apply(*reference,legacy->toString()).wasOk()&&reference->motionLanes[1].load()==0,"legacy patch kept a lane");

 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(active->createEditor());
 auto click=[&](const char* id){
  auto* button=dynamic_cast<juce::Button*>(find(*editor,id));check(button&&button->onClick,"motion button missing");button->onClick();
 };
 click("partsPage");click("motionLanePage");
 auto* parts=dynamic_cast<juce::ComboBox*>(find(*editor,"motionLanePart"));
 check(parts&&parts->isVisible(),"motion sequence editor missing");
 parts->setSelectedId(3,juce::sendNotificationSync);
 auto* inactive=dynamic_cast<juce::Label*>(find(*editor,"motionLaneInactivePart"));
 check(inactive&&!inactive->isVisible(),"four-layer part was marked inactive");
 set(*active,"partMode",1);click("partsPage");click("motionLanePage");
 check(inactive->isVisible()&&inactive->getText().startsWith("Part 3 is inactive"),"two-layer mode did not explain the inactive part");
 set(*active,"partMode",3);click("partsPage");click("motionLanePage");
 check(!inactive->isVisible(),"inactive part message survived the return to four layers");
 auto* shape=dynamic_cast<juce::ComboBox*>(find(*editor,"motionLaneShape"));
 auto* depth=dynamic_cast<juce::Slider*>(find(*editor,"motionLaneDepth"));
 check(shape&&depth&&shape->getNumItems()==6,"motion shape controls missing");
 auto toggle=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));check(b&&b->isEnabled(),"missing motion toggle");
  b->setToggleState(!b->getToggleState(),juce::dontSendNotification);click(id);
 };
 const auto old=active->motionLane(2);
 shape->setSelectedId(2,juce::sendNotificationSync);
 check(active->editingPart.load()==2&&active->motionLane(2).style.shape==MotionShape::triangle&&active->motionLanes[1].load()==lane.encode(),"motion editor changed the wrong part");
 shape->setSelectedId(4,juce::sendNotificationSync);
 toggle("motionLaneInvert");toggle("motionLaneReverse");toggle("motionLaneSmooth");
 depth->setValue(43,juce::sendNotificationSync);
 const auto updated=active->motionLane(2);
 check(updated.style.depth==43&&updated.style.inverted&&updated.style.reversed&&updated.style.smooth&&updated.encode()==old.encode(),"motion edit");
 {
  auto recalled=std::make_unique<MemoryLabProcessor>();
  const auto serial=patch::encode(*active);
  check(patch::apply(*recalled,serial).wasOk()&&patch::encode(*recalled)==serial,"motion style patch recall");
  auto bad=juce::parseXML(serial);
  for(auto text:{"-1","6","7","6464","3x","0.5"}){
   bad->setAttribute("motionStyle3",text);
   check(patch::apply(*recalled,bad->toString()).failed()&&patch::encode(*recalled)==serial,"invalid style accepted");
  }
  juce::MemoryBlock block;active->getStateInformation(block);
  patch::initialise(*recalled);
  check(recalled->motionStyles[2].load()==0,"init kept style");
  recalled->setStateInformation(block.getData(),int(block.getSize()));
  check(patch::encode(*recalled)==serial,"motion style project recall");
  auto older=juce::parseXML(serial);older->setAttribute("schemaVersion",35);older->removeAttribute("motionStyle3");
  check(patch::apply(*recalled,older->toString()).wasOk()&&recalled->motionStyles[2].load()==0,"legacy style migration");
 }
 shape->setSelectedId(1,juce::sendNotificationSync);
 check(active->motionLane(2).points==old.points,"drawn points overwritten");
 click("motionLaneFlatten");
 check(active->motionLanes[2].load()==0&&active->motionStyles[2].load()==0,"flatten did not clear curve");

 juce::AudioBuffer<float> a(2,512),b(2,512);
 juce::MidiBuffer ma,mb;
 auto process=[&](int noteOffset=-1){
  if(noteOffset>=0){
   ma.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),noteOffset);
   mb=ma;
  }
  active->processBlock(a,ma);reference->processBlock(b,mb);
 };
 auto sameAudio=[&]{
  for(int ch=0;ch<2;++ch)if(!std::equal(a.getReadPointer(ch),a.getReadPointer(ch)+512,b.getReadPointer(ch)))return false;
  return true;
 };
 active->soloedParts=reference->soloedParts=1;
 host.ppq=2;
 process(0);process();
 check(sameAudio()&&power(a)>1e-8,"part 2 lane affected soloed part 1");
 check(std::abs(active->motionPositions[1].load()-(.5+512./96000))<1e-6,"motion not aligned to host beats");
 active->soloedParts=reference->soloedParts=2;
 process();process();
 check(!sameAudio()&&power(a)>1e-8&&power(b)>1e-8,"motion did not change soloed part 2 audio");
 check(std::abs(active->state.getRawParameterValue("part2__cutoff")->load()-700)<.01,"lane changed base host parameter");

 lane.restartOnNote=true;active->setMotionLane(1,lane);
 process();
 check(active->motionPositions[1].load()<0,"restart lane moved before the note");
 process(128);
 check(std::abs(active->motionPositions[1].load()-384./96000)<1e-6,"restart did not follow the MIDI sample position");
 motionLaneRangeChecks();
 std::cout<<"PASS motion sequence: host PPQ, sample-offset restart, edit and audio isolation, patch/project recall and migration\n";
}
