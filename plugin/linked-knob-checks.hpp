#pragma once

inline void linkedKnobChecks(){
 using S=MemoryLabProcessor::LinkSession;
 auto instance=std::make_unique<MemoryLabProcessor>();
 auto& p=*instance;
 auto view=std::unique_ptr<juce::AudioProcessorEditor>(p.createEditor());
 auto button=[&](const juce::String& id){
  auto* b=dynamic_cast<juce::Button*>(find(*view,id));
  check(b&&bool(b->onClick),"link button missing");
  return b;
 };
 auto toggle=[&](const juce::String& id){
  auto* b=button(id);
  b->setToggleState(!b->getToggleState(),juce::dontSendNotification);b->onClick();
 };
 auto mode=[&](int id){
  auto* box=dynamic_cast<juce::ComboBox*>(find(*view,"linkMode"));
  check(box&&box->isVisible(),"missing link mode");
  box->setSelectedId(id,juce::sendNotificationSync);
 };
 auto knob=[&](const char* id){
  auto* k=dynamic_cast<juce::Slider*>(find(*view,p.editId(id)));
  check(k&&k->isEnabled()&&k->isVisible(),"expected visible linked control");
  return k;
 };
 auto drag=[&](const char* id,std::initializer_list<double> values){
  auto* k=knob(id);
  juce::Slider::ScopedDragNotification gesture(*k);
  for(auto v:values)k->setValue(v,juce::sendNotificationSync);
 };
 auto param=[&](int i,const char* id){return p.state.getParameter(MemoryLabProcessor::partId(i,id));};
 auto read=[&](int i,const char* id){return p.state.getRawParameterValue(MemoryLabProcessor::partId(i,id))->load();};
 auto closeEnough=[](double a,double b){return std::abs(a-b)<.0002;};
 auto edit=[&](int n){button("partsPage")->onClick();button("editPart"+juce::String(n))->onClick();};
 const auto initial=read(1,"resonance");
 drag("resonance",{3.0});
 check(p.links.mode==S::Off&&read(1,"resonance")==initial,"linked by default");
 const auto single=memorylab::patch::encode(p);
 mode(S::Absolute);toggle("linkPart2");toggle("linkPart4");
 check(p.links.mask==11&&memorylab::patch::encode(p)==single,"enabling link changed patch");
 struct Monitor:juce::AudioProcessorParameter::Listener {
  int writes=0,starts=0,ends=0;
  void parameterValueChanged(int,float)override{++writes;}
  void parameterGestureChanged(int,bool start)override{if(start)++starts;else ++ends;}
 } listener;
 param(1,"resonance")->addListener(&listener);
 drag("resonance",{3.2,3.6,4.1});
 param(1,"resonance")->removeListener(&listener);
 check(listener.writes==3&&listener.starts==1&&listener.ends==1,"follower host gesture pairing");
 check(closeEnough(read(1,"resonance"),4.1)&&closeEnough(read(3,"resonance"),4.1)&&read(2,"resonance")==initial,"absolute or exclusion");
 set(p,"resonance",2);
 check(closeEnough(read(1,"resonance"),4.1),"host automation propagated");
 edit(3);drag("resonance",{5});
 check(closeEnough(read(0,"resonance"),2)&&closeEnough(read(1,"resonance"),4.1),"unselected leader propagated");
 edit(2);drag("resonance",{2.75});
 check(closeEnough(read(0,"resonance"),2.75)&&closeEnough(read(3,"resonance"),2.75),"reverse leader");
 edit(1);
 set(p,"detune",0);set(p,"part2__detune",25);set(p,"part4__detune",-25);
 mode(S::Relative);
 drag("detune",{10,20,15});
 check(closeEnough(read(1,"detune"),30)&&closeEnough(read(3,"detune"),-10),"relative upper clamp");
 drag("detune",{10});
 check(closeEnough(read(1,"detune"),30),"lost clipped offset between gestures");
 drag("detune",{-15});
 check(closeEnough(read(1,"detune"),10)&&closeEnough(read(3,"detune"),-30),"lower clamp");
 drag("detune",{0});
 check(closeEnough(read(1,"detune"),25)&&closeEnough(read(3,"detune"),-25),"offset recovery");
 toggle("linkWrap");
 drag("detune",{5});check(closeEnough(read(1,"detune"),30),"wrapped on exact max");
 drag("detune",{10});check(closeEnough(read(1,"detune"),-25),"positive wrap");
 drag("detune",{-5});check(closeEnough(read(3,"detune"),-30),"wrapped on exact min");
 drag("detune",{-10});check(closeEnough(read(3,"detune"),25),"negative wrap");
 drag("detune",{0});check(closeEnough(read(1,"detune"),25)&&closeEnough(read(3,"detune"),-25),"wrap return");
 set(p,"part2__detune",3);drag("detune",{10});
 check(closeEnough(read(1,"detune"),13),"external edit failed to rebase");
 set(p,"cutoff",500);set(p,"part2__cutoff",1100);
 const float offset=param(1,"cutoff")->getValue()-param(0,"cutoff")->getValue();
 drag("cutoff",{2800});
 check(closeEnough(param(1,"cutoff")->getValue()-param(0,"cutoff")->getValue(),offset),"skewed knob travel");
 button("familyPage")->onClick();
 set(p,"filterFamily",0);set(p,"part2__filterFamily",3);
 drag("filterFamily",{1});check(read(1,"filterFamily")==0,"discrete max to min");
 drag("filterFamily",{0});check(read(1,"filterFamily")==3,"discrete reverse");
 button("arpPage")->onClick();
 drag("arpGate",{42});check(read(0,"arpGate")==42,"global ARP");
 const auto before=memorylab::patch::encode(p);
 view.reset();view.reset(p.createEditor());
 check(p.links.mode==S::Relative&&button("linkWrap")->getToggleState()&&button("linkPart4")->getToggleState(),"link settings lost on editor reopen");
 check(memorylab::patch::encode(p)==before,"editor recreation wrote parameters");
 auto other=std::make_unique<MemoryLabProcessor>();
 crosswindExample(*other);
 const auto cross=memorylab::patch::encode(*other);
 check(memorylab::patch::apply(p,cross).wasOk()&&memorylab::patch::encode(p)==cross,"linked patch load");
 check(memorylab::randomizer::roll(p,19)&&memorylab::randomizer::roll(*other,19),"linked dice setup");
 check(memorylab::patch::encode(p)==memorylab::patch::encode(*other),"linked Dice writes");
 juce::MemoryBlock state;p.getStateInformation(state);
 other->setStateInformation(state.getData(),int(state.getSize()));
 check(other->links.mode==S::Off&&memorylab::patch::encode(*other)==memorylab::patch::encode(p),"link settings leaked into project");
 std::cout<<"Linked knobs: gestures, groups, offsets, wrapping, rebase, patch and automation isolation passed\n";
}
