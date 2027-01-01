#pragma once
#include "Processor.hpp"

namespace memorylab {
// JUCE calls valueChanged before the parameter attachment writes the source.
// Use that distinction to ignore parameter echoes, including during a drag.
class LinkedSlider final : public juce::Slider {
public:
 std::function<void()> beforeNotify;
 void valueChanged() override { if(beforeNotify)beforeNotify(); }
};

class LinkStrip final : public juce::Component {
 using Settings=MemoryLabProcessor::LinkSession;
 MemoryLabProcessor& processor;
 Settings& settings;
 juce::ComboBox mode;
 std::array<juce::ToggleButton,4> parts;
 std::array<juce::TextButton,4> directions;
 juce::ToggleButton wrap{"WRAP"};
 juce::String focus;
 Settings::Positions* offsets=nullptr;
 juce::Slider* source=nullptr;
 bool allowWrap=false;
 std::array<juce::RangedAudioParameter*,4> parameters{};
 std::array<bool,4> open{};

 bool includes(int part)const{return (settings.mask&(1u<<part))!=0;}
 bool negative(int part)const{return (settings.negativeMask&(1u<<part))!=0;}
 bool opposite(int leader,int follower)const{
  return settings.mode==Settings::Relative&&negative(leader)!=negative(follower);
 }
 bool grouped(int part)const{return includes(part)&&(settings.mask&(settings.mask-1))!=0;}
 void changed(){
  finish();
  settings.positions.clear();
  refresh();
 }
 void refresh(){
  const bool relativeMode=settings.mode==Settings::Relative;
  for(int i=0;i<4;++i){
   parts[i].setVisible(settings.mode!=Settings::Off);
   parts[i].setToggleState(includes(i),juce::dontSendNotification);
   auto& direction=directions[i];
   direction.setVisible(relativeMode);
   direction.setEnabled(includes(i));
   direction.setToggleState(negative(i),juce::dontSendNotification);
   direction.setButtonText(negative(i)?juce::String::charToString(0x2212):juce::String("+"));
  }
  resized();
  wrap.setEnabled(relativeMode);
  wrap.setButtonText(relativeMode?"WRAP":"WRAP (REL)");
  wrap.setToggleState(relativeMode&&settings.wrap,juce::dontSendNotification);
  wrap.setTooltip(relativeMode?"Followers crossing a limit continue at the opposite end. Output always stops at the limit.":
                               "Choose Relative to enable Wrap. Absolute matches values directly.");
  repaint();
 }
 static float relative(float base,float delta,bool loop,const juce::NormalisableRange<float>& range){
  const auto position=base+delta;
  if(!loop)return juce::jlimit(0.f,1.f,position);
  // Discrete selectors have distinct first and last choices.
  if(range.interval==1.f&&range.skew==1.f&&range.end-range.start<=16.f){
   const int last=juce::roundToInt(range.end-range.start);
   const int count=last+1;
   return float((juce::roundToInt(position*last)+count)%count)/float(last);
  }
  // Endpoints themselves are valid. Only wrap after crossing them.
  if(position>1.000001f)return position-1.f;
  if(position<-.000001f)return position+1.f;
  return juce::jlimit(0.f,1.f,position);
 }
public:
 explicit LinkStrip(MemoryLabProcessor& p):processor(p),settings(p.links){
  setComponentID("linkStrip");
  addAndMakeVisible(mode);mode.setComponentID("linkMode");mode.setName("Link knobs");
  mode.addItem("Off",Settings::Off);mode.addItem("Absolute",Settings::Absolute);mode.addItem("Relative",Settings::Relative);
  mode.setSelectedId(settings.mode,juce::dontSendNotification);
  mode.setTooltip("Absolute matches values. Relative keeps offsets. Set opposite signs to move knobs in opposite directions.");
  mode.onChange=[this]{
   settings.mode=mode.getSelectedId();
   if(settings.mode!=Settings::Off&&!settings.mask)settings.mask=1u<<processor.editingPart.load();
   changed();
  };
  for(int i=0;i<4;++i){
   auto& b=parts[i];
   addChildComponent(b);b.setButtonText("P"+juce::String(i+1));
   b.setComponentID("linkPart"+juce::String(i+1));
   b.setTooltip("Include this part in the link group. Choose the leader with EDIT PART above. Dice has separate targets.");
   b.onClick=[this,i]{
    if(parts[i].getToggleState())settings.mask|=1u<<i;
    else {settings.mask&=~(1u<<i);settings.negativeMask&=~(1u<<i);}
    changed();
   };
   auto& direction=directions[i];
   addChildComponent(direction);
   direction.setComponentID("linkDirection"+juce::String(i+1));
   direction.setName("Negative link direction for part "+juce::String(i+1));
   direction.setClickingTogglesState(true);
   direction.setColour(juce::TextButton::buttonOnColourId,amber);
   direction.setTooltip("Same signs move together. Opposite signs move apart. Either part can lead.");
   direction.onClick=[this,i]{
    if(directions[i].getToggleState())settings.negativeMask|=1u<<i;
    else settings.negativeMask&=~(1u<<i);
    changed();
   };
  }
  addAndMakeVisible(wrap);wrap.setComponentID("linkWrap");
  wrap.onClick=[this]{settings.wrap=wrap.getToggleState();changed();};
  refresh();
 }
 ~LinkStrip()override{finish();}
 juce::String editStatus()const{
  const int leader=processor.editingPart.load();
  const auto part="P"+juce::String(leader+1);
  if(settings.mode==Settings::Off)return part+" edits alone";
  if(!includes(leader))return part+" outside link group";
  if(!grouped(leader))return part+"   /   Check another part to link";
  juce::String info=part+" leads";
  for(int i=0;i<4;++i)if(i!=leader&&includes(i)){
   info<<"   P"<<i+1;
   if(opposite(leader,i))info<<" reverse";
  }
  return info;
 }
 void showKnob(const juce::String& id){focus=id;repaint();}
 void begin(juce::Slider& slider,const juce::String& id){
  finish();
  const int leader=processor.editingPart.load();
  if(settings.mode==Settings::Off||!grouped(leader)||id.startsWith("arp")||
     !slider.isEnabled()||!slider.isVisible()||slider.getComponentID()!=processor.editId(id))return;
  auto& pos=settings.positions[id];
  bool rebase=pos.leader!=leader;
  for(int i=0;i<4;++i)if(includes(i)){
   parameters[i]=processor.state.getParameter(MemoryLabProcessor::partId(i,id));
   if(!parameters[i])return;
   if(parameters[i]->getValue()!=pos.last[i])rebase=true;
  }
  // A fresh gesture on the same knob retains clipped travel. A patch,
  // external edit or new leader establishes a fresh set of offsets.
  if(rebase){
   pos.leader=leader;
   for(int i=0;i<4;++i)if(includes(i))pos.origin[i]=pos.last[i]=parameters[i]->getValue();
  }
  offsets=&pos;
  source=&slider;
  allowWrap=id!="volume";
 }
 void move(juce::Slider& slider){
  if(source!=&slider||!offsets)return;
  auto& pos=*offsets;
  const int leader=pos.leader;
  auto* param=parameters[leader];
  const float value=param->convertTo0to1(float(slider.getValue()));
  if(juce::approximatelyEqual(value,param->getValue()))return;
  const float delta=value-pos.origin[leader];
  pos.last[leader]=value;
  for(int i=0;i<4;++i)if(i!=leader&&includes(i)){
   auto* target=parameters[i];
   const float desired=settings.mode==Settings::Absolute?value:
    relative(pos.origin[i],opposite(leader,i)?-delta:delta,settings.wrap&&allowWrap,target->getNormalisableRange());
   const float snapped=target->convertTo0to1(target->convertFrom0to1(desired));
   if(!juce::approximatelyEqual(target->getValue(),snapped)){
    if(!open[i]){target->beginChangeGesture();open[i]=true;}
    target->setValueNotifyingHost(snapped);
   }
   pos.last[i]=target->getValue();
  }
  repaint();
 }
 void finish(){
  source=nullptr;offsets=nullptr;
  for(int i=0;i<4;++i)if(open[i]){
   open[i]=false;
   parameters[i]->endChangeGesture();
  }
 }
 void resized()override{
  mode.setBounds(50,1,126,28);
  const bool relativeMode=settings.mode==Settings::Relative;
  for(int i=0;i<4;++i){
   const int x=246+i*(relativeMode?82:54);
   parts[i].setBounds(x,0,53,30);
   directions[i].setBounds(x+53,3,24,24);
  }
  wrap.setBounds(relativeMode?574:462,0,relativeMode?78:108,30);
 }
 void paint(juce::Graphics& g)override{
  const bool active=settings.mode!=Settings::Off;
  g.setFont(juce::Font(juce::FontOptions(13.f,juce::Font::bold)));
  g.setColour(active?amber:muted);
  g.drawText("LINK",0,0,48,30,juce::Justification::centredLeft);
  const int leader=processor.editingPart.load();
  if(active)g.drawText("GROUP",184,0,60,30,juce::Justification::centred);
  else g.drawText("Relative offers direction and Wrap",190,0,270,30,juce::Justification::centredLeft);
  juce::String info;
  if(!active)info="Double-click to reset   /   Click value to type";
  else if(!includes(leader))info="P"+juce::String(leader+1)+" edits alone. Check it to join.";
  else if(!grouped(leader))info="Choose another part to follow P"+juce::String(leader+1)+".";
  else if(focus.startsWith("arp"))info="Global ARP controls are shared.";
  else if(focus.isEmpty())info="Choose EDIT PART above to change leader.";
  else if(focus=="volume"&&settings.mode==Settings::Relative&&settings.wrap)info="OUTPUT stops at limits for level safety.";
  else for(int i=0;i<4;++i)if(includes(i)){
   auto* parameter=processor.state.getParameter(MemoryLabProcessor::partId(i,focus));
   if(parameter){
    if(info.isNotEmpty())info<<"   ";
    info<<"P"<<i+1<<" "<<parameter->getText(parameter->getValue(),12);
   }
  }
  const int left=wrap.getRight()+3;
  g.setColour(active?mint:muted);g.setFont(juce::Font(juce::FontOptions(13.f)));
  g.drawFittedText(info,left,0,getWidth()-left,30,juce::Justification::centredLeft,1);
 }
};
}
