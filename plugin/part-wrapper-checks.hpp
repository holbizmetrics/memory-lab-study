#pragma once
void transferChecks(){
 using namespace memorylab;
 auto p=std::make_unique<MemoryLabProcessor>();
 set(*p,"partMode",2);set(*p,"splitNote",57);set(*p,"arpOn",1);
 set(*p,"part1Channel",1);set(*p,"part2Channel",8);
 p->editingPart=2;p->mutedParts=1;p->soloedParts=2;p->disabledParts=8;
 // A different prefix from the implementation supplies the test inventory.
 juce::StringArray ids;
 for(auto* control:p->getParameters()){
  auto id=dynamic_cast<juce::RangedAudioParameter*>(control)->paramID;
  if(id.startsWith("part4__"))ids.add(id.substring(7));
 }
 check(ids.size()==135,"part control inventory changed");
 auto param=[&](int part,const juce::String& id){
  return p->state.getParameter(MemoryLabProcessor::partId(part,id));
 };
 std::array<std::vector<float>,4> original;
 for(int i=0;i<4;++i){
  for(auto& id:ids){
   auto* control=param(i,id);
   control->setValueNotifyingHost(i/3.f);
   original[i].push_back(control->getValue());
  }
  p->setSawBanks(i,i*2);
  p->setIntervalGlide(i,20+10*i);
  p->setPlaying(i,Playing{true,true,false,Playing::Always,30+i});
  MotionLane lane;lane.enabled=true;lane.points={-60,-30,0,30,60,30,0,-30};
  lane.points[0]+=i;lane.style={MotionShape(i+1),35+10*i,i==2,i==1,i==3};p->setMotionLane(i,lane);
 }
 const auto start=patch::encode(*p);
 auto ref=std::make_unique<MemoryLabProcessor>();
 check(patch::apply(*ref,start).wasOk(),"transfer reference patch");
 auto verify=[&](int a,int b,bool swap){
  for(int i=0;i<4;++i){
   const int old=i==b?a:(swap&&i==a?b:i);
   for(int j=0;j<ids.size();++j){
    const auto actual=param(i,ids[j])->getValue();
    if(actual!=original[old][j]){
     std::cerr<<"P"<<i+1<<" "<<ids[j]<<" got "<<actual<<" expected "<<original[old][j]<<" from P"<<old+1<<'\n';
     check(false,"wrong part control");
    }
   }
   check(p->playingModes[i].load()==ref->playingModes[old].load()
      && p->motionLanes[i].load()==ref->motionLanes[old].load()
      && p->motionStyles[i].load()==ref->motionStyles[old].load()
      && p->sawBanks[i].load()==ref->sawBanks[old].load()
      && p->intervalGlideMs[i].load()==ref->intervalGlideMs[old].load(),"lost part extras");
  }
  check(p->partAllocation()==2&&p->disabledParts==8&&p->editingPart==2&&p->mutedParts==1
     &&p->soloedParts==2&&param(0,"splitNote")->getValue()==ref->state.getParameter("splitNote")->getValue()
     &&p->state.getRawParameterValue("part2Channel")->load()==8
     &&p->state.getRawParameterValue("arpOn")->load()==1,"changed routing or audition");
 };
 p->swapParts(0,0);p->copyPart(-1,1);p->swapParts(3,4);
 check(!p->canUndoTransfer()&&patch::encode(*p)==start,"invalid transfer");
 for(int a=0;a<4;++a)for(int b=0;b<4;++b)if(a!=b){
  p->copyPart(a,b);verify(a,b,false);
  check(p->canUndoTransfer(),"copy undo unavailable");
  p->undoTransfer();check(patch::encode(*p)==start&&!p->canUndoTransfer(),"copy undo failed");
  p->swapParts(a,b);verify(a,b,true);
  p->undoTransfer();check(patch::encode(*p)==start,"swap undo failed");
  p->swapParts(a,b);p->swapParts(a,b);
  check(patch::encode(*p)==start,"double swap changed patch");
 }
 p->swapParts(0,1);p->setSawBanks(1,8);const auto tweaked=patch::encode(*p);
 check(!p->canUndoTransfer(),"undo offered after saw edit");
 p->undoTransfer();check(patch::encode(*p)==tweaked,"undo erased later tweak");
 juce::MemoryBlock host;p->getStateInformation(host);
 ref->setStateInformation(host.getData(),int(host.getSize()));
 check(patch::encode(*ref)==tweaked&&!ref->canUndoTransfer(),"host recall after swap");

 // A roll, a copy to a second zone, two tweaks, then a swap from the panel.
 patch::initialise(*p);p->editingPart=0;
 check(randomizer::roll(*p,19),"roll before copy");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto button=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&bool(b->onClick),"transfer button missing");return b;
 };
 button("partsPage")->onClick();
 auto* source=dynamic_cast<juce::ComboBox*>(find(*editor,"partSource"));
 check(source&&source->getSelectedId()==1&&!button("copyToPart1")->isEnabled(),"initial source");
 button("copyToPart2")->onClick();
 for(auto& id:ids)check(param(0,id)->getValue()==param(1,id)->getValue(),"copy after Dice");
 set(*p,"partMode",2);set(*p,"cutoff",444);set(*p,"part2__cutoff",1587);
 check(!p->canUndoTransfer(),"stale copy undo");
 const auto split=patch::encode(*p);
 source->setSelectedId(2,juce::sendNotificationSync);
 check(!button("swapWithPart2")->isEnabled()&&p->editingPart==0,"source changed edit part");
 button("swapWithPart1")->onClick();
 check(p->state.getRawParameterValue("cutoff")->load()==1587
    &&p->state.getRawParameterValue("part2__cutoff")->load()==444,"swap on split");
 check(button("undoPartTransfer")->isEnabled(),"undo button disabled");
 button("undoPartTransfer")->onClick();check(patch::encode(*p)==split,"panel undo after Dice");
}
void partWrapperChecks(){
 transferChecks();
 using namespace memorylab;
 auto p=std::make_unique<MemoryLabProcessor>();
 check(p->getParameters().size()==554,"part parameter count");
 check(p->state.getRawParameterValue("partMode")->load()==0,"default not single");
 set(*p,"cutoff",300);set(*p,"part2__cutoff",4800);set(*p,"part2__osc2Interval",12);set(*p,"partMode",2);set(*p,"splitNote",60);set(*p,"part2Channel",2);
 const auto encoded=patch::encode(*p);auto old=juce::parseXML(encoded);old->setAttribute("schemaVersion",14);stripParts(*old);
 check(patch::apply(*p,old->toString()).wasOk(),"schema14 part migration");
 check(p->state.getRawParameterValue("partMode")->load()==0&&p->state.getRawParameterValue("part2__cutoff")->load()==1450,"old patch retained parts");
 check(patch::apply(*p,encoded).wasOk(),"multipart patch reload");
 juce::MemoryBlock host;p->getStateInformation(host);auto restored=std::make_unique<MemoryLabProcessor>();restored->setStateInformation(host.getData(),int(host.getSize()));check(patch::encode(*restored)==encoded,"multipart host roundtrip");
 auto legacy=p->state.copyState();for(int i=legacy.getNumChildren()-1;i>=0;--i){const auto id=legacy.getChild(i).getProperty("id").toString();if(id.startsWith("part")||id=="splitNote")legacy.removeChild(i,nullptr);}
 legacy.setProperty("version",16,nullptr);auto xml=legacy.createXml();juce::AudioProcessor::copyXmlToBinary(*xml,host);p->setStateInformation(host.getData(),int(host.getSize()));check(p->state.getRawParameterValue("partMode")->load()==0&&p->state.getRawParameterValue("part4__cutoff")->load()==1450,"old host did not default parts");
 p->copyPart(0,1);check(p->state.getRawParameterValue("part2__cutoff")->load()==p->state.getRawParameterValue("cutoff")->load(),"copy part sound");
 p->editingPart=1;set(*p,"partMode",3);set(*p,"part3__cutoff",820);set(*p,"arpBpm",111);
 const float first=p->state.getRawParameterValue("cutoff")->load(),third=p->state.getRawParameterValue("part3__cutoff")->load();
 check(presets::load(*p,0),"part2 starting sound");
 check(p->state.getRawParameterValue("cutoff")->load()==first&&p->state.getRawParameterValue("part3__cutoff")->load()==third&&p->state.getRawParameterValue("partMode")->load()==3&&p->state.getRawParameterValue("arpBpm")->load()==111,"starting sound changed other part/routing/arp");
 check(p->state.getRawParameterValue("part2__cutoff")->load()==1450&&p->state.getRawParameterValue("part2__drive")->load()==0,"part2 starting sound missing");
 const auto beforeDice=patch::encode(*p);check(randomizer::roll(*p,19),"part2 dice");
 check(p->state.getRawParameterValue("cutoff")->load()==first&&p->state.getRawParameterValue("part3__cutoff")->load()==third,"dice changed unselected part");
 check(randomizer::undo(*p)&&patch::encode(*p)==beforeDice,"part2 dice undo");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto click=[&](const char*id){auto*b=dynamic_cast<juce::Button*>(find(*editor,id));check(b&&bool(b->onClick),"part button missing");b->onClick();};
 const auto beforeBrowse=patch::encode(*p);click("partsPage");click("editPart3");check(p->editingPart.load()==2,"edit part selection");
 auto*cutoff=dynamic_cast<juce::Slider*>(find(*editor,"part3__cutoff"));check(cutoff,"part3 knob binding missing");cutoff->setValue(2000,juce::sendNotificationSync);check(std::abs(p->state.getRawParameterValue("part3__cutoff")->load()-2000)<1&&p->state.getRawParameterValue("cutoff")->load()==first,"part knob wrote wrong part");
 click("partsPage");click("editPart1");check(find(*editor,"cutoff"),"original knobs did not rebind");
 const auto selection=patch::encode(*p);for(int i=0;i<8;++i){click("partsPage");click(i%2?"editPart4":"editPart2");}
 check(patch::encode(*p)==selection,"part navigation changed sound");
 click("partsPage");click("mutePart3");click("soloPart3");
 check(p->mutedParts.load()==4&&p->soloedParts.load()==4&&p->editingPart.load()==3,"audition controls changed the editing target");
 check(patch::encode(*p)==selection,"audition controls changed the patch");
 juce::MemoryBlock auditionState;p->getStateInformation(auditionState);
 restored->setStateInformation(auditionState.getData(),int(auditionState.getSize()));
 check(restored->mutedParts.load()==0&&restored->soloedParts.load()==0&&patch::encode(*restored)==selection,"audition leaked into saved state");
 click("playPart2");click("playPart4");
 check(p->disabledParts.load()==10&&p->editingPart.load()==3,"play edited the wrong part");
 const auto savedPlayback=patch::encode(*p);
 check(patch::apply(*restored,savedPlayback).wasOk()&&restored->disabledParts.load()==10,"play did not survive patch recall");
 p->getStateInformation(auditionState);
 restored->setStateInformation(auditionState.getData(),int(auditionState.getSize()));
 check(restored->disabledParts.load()==10&&restored->mutedParts.load()==0&&restored->soloedParts.load()==0,"play did not survive host recall independently of audition");
 auto badPlayback=juce::parseXML(savedPlayback);badPlayback->setAttribute("disabledParts",16);
 check(patch::apply(*restored,badPlayback->toString()).failed()&&patch::encode(*restored)==savedPlayback,"invalid playback mask changed the patch");
 auto oldPlayback=juce::parseXML(selection);oldPlayback->setAttribute("schemaVersion",28);stripSawShape(*oldPlayback);
 check(patch::apply(*restored,oldPlayback->toString()).wasOk()&&restored->disabledParts.load()==0,"legacy patch left parts disabled");
 click("initPatch");check(p->editingPart.load()==0&&p->state.getRawParameterValue("partMode")->load()==0,"INIT did not reset parts/selection");
 auto factory=std::make_unique<MemoryLabProcessor>();check(patch::encode(*p)==patch::encode(*factory),"INIT not complete");
 auto isolated=std::make_unique<MemoryLabProcessor>();
 auto reference=std::make_unique<MemoryLabProcessor>();
 for(auto* instance:{isolated.get(),reference.get()}){
  instance->prepareToPlay(48000,512);
  set(*instance,"partMode",3);
  set(*instance,"part3__cutoff",600);
 }
 isolated->mutedParts=4;
 isolated->soloedParts=4;
 reference->mutedParts=11;
 juce::AudioBuffer<float> isolatedAudio(2,512),referenceAudio(2,512);
 auto renderHeld=[&](MemoryLabProcessor& instance,juce::AudioBuffer<float>& buffer){
  juce::MidiBuffer notes;
  notes.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
  for(int block=0;block<10;++block)instance.processBlock(buffer,notes);
 };
 renderHeld(*isolated,isolatedAudio);
 renderHeld(*reference,referenceAudio);
 check(power(isolatedAudio)>1e-8,"part 3 isolation test was silent");
 auto checkSameMix=[&]{
  for(int channel=0;channel<2;++channel)
   check(std::equal(isolatedAudio.getReadPointer(channel),isolatedAudio.getReadPointer(channel)+512,
                    referenceAudio.getReadPointer(channel)),"solo and complementary mutes isolated different mixes");
 };
 checkSameMix();
 isolated->soloedParts=5;
 reference->mutedParts=10;
 renderHeld(*isolated,isolatedAudio);
 renderHeld(*reference,referenceAudio);
 check(power(isolatedAudio)>1e-8,"parts 1 and 3 together were silent");
 checkSameMix();
 isolated->disabledParts=10;isolated->soloedParts=2;isolated->mutedParts=0;
 renderHeld(*isolated,isolatedAudio);
 renderHeld(*reference,referenceAudio);
 checkSameMix();
 check(isolated->voiceCount.load()==4,"playback selection changed voice allocation");
 double peak=0;
 for(double sr:{44100.,48000.,96000.,192000.}){
  auto play=std::make_unique<MemoryLabProcessor>();play->prepareToPlay(sr,257);
  set(*play,"partMode",3);
  for(int part=0;part<4;++part){set(*play,MemoryLabProcessor::partId(part,"drive").toRawUTF8(),0);set(*play,MemoryLabProcessor::partId(part,"volume").toRawUTF8(),.025f);set(*play,MemoryLabProcessor::partId(part,"cutoff").toRawUTF8(),float(300+part*800));}
  juce::AudioBuffer<float>a(2,257);juce::MidiBuffer m;for(int note:{48,52,55})m.addEvent(juce::MidiMessage::noteOn(1,note,(juce::uint8)100),13);
  play->processBlock(a,m);check(play->voiceCount.load()==8,"wrapper global eight-voice cap");
  double energy=0;for(int b=0;b<100;++b){play->processBlock(a,m);energy+=power(a);peak=std::max(peak,double(a.getMagnitude(0,0,a.getNumSamples())));}
  check(energy>1e-6,"multipart wrapper silent");
  auto audition=[&](unsigned muted,unsigned soloed){
   play->mutedParts=muted;play->soloedParts=soloed;
   for(int block=0;block<6;++block){m.clear();play->processBlock(a,m);}
   return power(a);
  };
  check(audition(15,0)==0&&play->voiceCount.load()==8,"mute did not silence the mix or changed the allocation");
  check(audition(15,4)>1e-8&&play->voiceCount.load()==8,"solo did not reveal the held muted part");
  check(audition(15,0)==0&&audition(0,0)>1e-8,"clearing solo or mute did not restore the expected mix");
  set(*play,"partMode",2);set(*play,"splitNote",60);set(*play,"part1Channel",1);set(*play,"part2Channel",2);
  play->processBlock(a,m);check(play->voiceCount.load()==0,"routing change stranded held notes");
  play->soloedParts=4; // An inactive part must not silence the active layout.
  m.addEvent(juce::MidiMessage::noteOn(1,48,(juce::uint8)100),0);m.addEvent(juce::MidiMessage::noteOn(2,72,(juce::uint8)100),0);play->processBlock(a,m);check(play->voiceCount.load()==2,"split/channel wrapper routing");
  check(audition(0,4)>1e-8,"inactive solo silenced the split");
  m.addEvent(juce::MidiMessage::allSoundOff(1),0);play->processBlock(a,m);check(play->voiceCount.load()==1,"part channel panic isolation");
  m.addEvent(juce::MidiMessage::allSoundOff(2),0);play->processBlock(a,m);check(play->voiceCount.load()==0,"part panic did not clear");
  set(*play,"partMode",0);play->releaseResources();play->prepareToPlay(sr,257);m.addEvent(juce::MidiMessage::noteOn(1,48,(juce::uint8)100),0);play->processBlock(a,m);check(play->voiceCount.load()==1,"prepare retained old allocation");
 }
 std::cout<<"PASS part wrapper: 554 controls, old/new patch and host migration, selected-part preset/dice/undo/copy/edit isolation, passive navigation, complete INIT, four-rate layers/splits/channel panic/prepare; peak="<<peak<<"\n";
}

