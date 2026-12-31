#pragma once
void playingChecks(){
 using namespace memorylab;
 for(int sr:{48000,96000}){
  auto s=std::make_unique<PartSynth>();
  check(s->prepare(sr),"keyboard prepare");
  Playing m{true,true,false,Playing::Fingered,100};
  s->setPlaying(0,m);
  auto on=[&](int n,int c=0){s->dispatch({0,EventKind::NoteOn,n,.8,c});};
  auto off=[&](int n,int c=0){s->dispatch({0,EventKind::NoteOff,n,0,c});};
  auto advance=[&](int n,double pitch){
   std::vector<float> a(n);
   check(s->render(a.data(),a.size()),"keyboard render");
   check(std::abs(s->keyPitch(0)-pitch)<1.e-7,"keyboard pitch");
  };
  on(60);on(72);advance(sr/20,66);on(54);advance(sr/20,60);
  off(54);advance(sr/10,72);off(72);advance(sr/10,60);
  check(s->activeVoices()==1,"mono priority");
  s->dispatch({0,EventKind::Sustain,0,1,0});off(60);on(72);advance(1,72);
  s->dispatch({0,EventKind::AllSoundOff});
  m.rate=true;m.glide=Playing::Always;s->setPlaying(0,m);
  on(60);off(60);s->dispatch({0,EventKind::ChannelAllSoundOff,0,0,2});
  on(61);advance(sr/240,.5+60);advance(sr/240,61);
  on(73,1);advance(sr/20,67);s->dispatch({0,EventKind::ChannelAllSoundOff,0,0,1});
  advance(sr/20,61);
  s->dispatch({0,EventKind::AllOff});on(80);advance(1,80);
  check(s->configure({{{4},{4},{},{}}})&&s->setUnisonSize(0,4),"layer setup");
  on(50);on(62);advance(sr/20,56);
  check(s->activeVoices(0)==4&&s->activeVoices(1)==2&&std::abs(s->keyPitch(0,3)-56)<1.e-7,"layer budget");
  s->setPlaying(0,{false,false,false,Playing::Fingered,100});
  check(!s->activeVoices(0)&&s->activeVoices(1)==2,"mode isolation");
  s->setUnisonSize(0,1);on(60);on(72);advance(sr/20,60);
  check(std::abs(s->keyPitch(0,1)-66)<1.e-7,"poly glide");
  for(int n=60;n<76;++n)on(n);
  check(s->activeVoices()==8,"poly stealing");
  s->dispatch({0,EventKind::AllSoundOff});check(!s->activeVoices(),"panic");
 }
 auto p=std::make_unique<MemoryLabProcessor>();
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto click=[&](const char* id,bool toggle){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&b->isEnabled(),"keyboard button");
  if(toggle)b->setToggleState(true,juce::dontSendNotification);
  b->onClick();
 };
 click("partsPage",false);click("keyboardModes",true);
 auto select=[&](const char* id,int index){
  auto* box=dynamic_cast<juce::ComboBox*>(find(*editor,id));
  check(box&&box->isVisible()&&box->isEnabled(),"keyboard combo");
  box->setSelectedId(index,juce::sendNotificationSync);
 };
 select("keyMode1",2);click("legato1",true);select("keyGlide1",3);select("keyLaw1",2);
 auto* slider=dynamic_cast<juce::Slider*>(find(*editor,"keyTime1"));
 check(slider&&slider->isEnabled(),"keyboard duration");
 slider->setValue(180,juce::sendNotificationSync);
 p->copyPart(0,2);
 const auto word=Playing{true,true,true,Playing::Fingered,180}.encode();
 auto verify=[&]{check(p->playingModes[0]==word&&p->playingModes[2]==word&&
                       p->playingModes[1]==Playing{}.encode(),"keyboard recall");};
 verify();
 auto saved=patch::encode(*p);
 juce::MemoryBlock state;p->getStateInformation(state);
 patch::initialise(*p);
 for(auto& mode:p->playingModes)check(mode==Playing{}.encode(),"keyboard init");
 p->setStateInformation(state.getData(),int(state.getSize()));verify();
 check(patch::apply(*p,presets::encode(*p,0)).wasOk(),"keyboard preset");
 check(p->playingModes[0]==Playing{}.encode()&&p->playingModes[2]==word,"preset scope");
 check(patch::apply(*p,saved).wasOk(),"keyboard patch");verify();
 auto xml=juce::parseXML(saved);
 xml->setAttribute("playingMode2",31);
 check(patch::apply(*p,xml->toString()).failed(),"invalid keyboard mode accepted");verify();
 xml->setAttribute("schemaVersion",30);stripSawShape(*xml);
 check(patch::apply(*p,xml->toString()).wasOk(),"legacy keyboard patch");
 for(auto& mode:p->playingModes)check(mode==Playing{}.encode(),"legacy keyboard defaults");
 std::cout<<"Keyboard playing checks passed."<<std::endl;
}
