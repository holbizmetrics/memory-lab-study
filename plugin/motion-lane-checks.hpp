#pragma once

void motionLaneChecks(){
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
 auto legacy=juce::parseXML(cleanPatch);legacy->setAttribute("schemaVersion",27);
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
 click("motionLaneTriangle");
 check(active->editingPart.load()==2&&active->motionLanes[2].load()!=0&&active->motionLanes[1].load()==lane.encode(),"motion editor changed the wrong part");
 click("motionLaneFlatten");
 check(active->motionLanes[2].load()==0,"flatten did not clear curve");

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
 std::cout<<"PASS motion sequence: host PPQ, sample-offset restart, edit and audio isolation, patch/project recall and migration\n";
}
