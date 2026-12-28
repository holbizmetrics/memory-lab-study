#pragma once
#include "Processor.hpp"

class ArpPatternPanel final : public juce::Component {
 using Step=memorylab::ArpStep;
 using Pattern=memorylab::ArpPattern;
 MemoryLabProcessor& processor;
 int part=0,selected=0;
 juce::TextButton back{"<  PART ARPS"},reset{"RESET STEP"};
 juce::Slider length,swing,velocity,chance,ratchets,pitch;
 std::array<juce::TextButton,4> types;
 const juce::Colour mint{0xffb9e7cb},amber{0xffedae65},dim{0xff91a9a1},dark{0xff101a19};
 static juce::Rectangle<int> cell(int i){return {28+50*i+4*(i/4),90,46,106};}
 void write(Step step){
  auto pat=processor.patterns[part].load();
  pat.steps[selected]=step.encode();
  processor.setPattern(part,pat);refresh();
 }
 void change(){
  auto pat=processor.patterns[part].load();
  auto step=pat.at(selected);
  pat.length=int(length.getValue());pat.swing=int(swing.getValue());
  step.velocity=int(velocity.getValue());step.chance=int(chance.getValue());
  step.repeats=int(ratchets.getValue());step.transpose=int(pitch.getValue());
  pat.steps[selected]=step.encode();
  processor.setPattern(part,pat);refresh();
 }
public:
 explicit ArpPatternPanel(MemoryLabProcessor& p):processor(p){
  setComponentID("arpPatternEditor");
  addAndMakeVisible(back);back.setBounds(28,16,120,32);back.setComponentID("rhythmBack");
  back.onClick=[this]{setVisible(false);};
  addAndMakeVisible(reset);reset.setBounds(717,222,121,31);reset.setComponentID("rhythmReset");
  reset.onClick=[this]{write({});};
  for(int i=0;i<4;++i){
   auto& b=types[i];
   const char* names[]{"HIT","REST","TIE","ACCENT"};
   b.setButtonText(names[i]);b.setComponentID("rhythm"+b.getButtonText());
   b.setBounds(173+122*i,222,114,31);addAndMakeVisible(b);
   b.setColour(juce::TextButton::buttonOnColourId,mint);
   b.setColour(juce::TextButton::textColourOnId,dark);
   b.onClick=[this,i]{
    auto step=processor.patterns[part].load().at(selected);
    step.kind=i;write(step);
   };
  }
  auto setup=[this](juce::Slider& s,const char* name,int x,int y,int w,int lo,int hi,int normal,const char* suffix){
   addAndMakeVisible(s);s.setComponentID(juce::String("rhythm")+name);s.setTitle(name);
   s.setSliderStyle(juce::Slider::LinearHorizontal);
   s.setRange(lo,hi,1);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,60,29);
   s.setTextValueSuffix(suffix);s.setDoubleClickReturnValue(true,normal);
   s.setBounds(x,y,w,32);s.onValueChange=[this]{change();};
  };
  setup(length,"Length",402,16,145,1,16,16,"");
  setup(swing,"Swing",633,16,205,0,50,0," %");
  setup(velocity,"Velocity",28,300,191,1,150,100," %");
  setup(chance,"Chance",235,300,191,0,100,100," %");
  setup(ratchets,"Ratchets",442,300,191,1,4,1," x");
  setup(pitch,"Pitch",649,300,189,-24,24,0," st");
 }
 void open(int p){part=p;selected=0;setVisible(true);toFront(false);refresh();}
 void refresh(){
  if(memorylab::PartArp::decode(processor.partArps[part].load()).mode!=memorylab::PartArp::Independent){
   setVisible(false);return;
  }
  auto pat=processor.patterns[part].load();
  selected=std::min(selected,pat.length-1);
  auto step=pat.at(selected);
  auto show=[](juce::Slider& s,int value){if(!s.isMouseButtonDown())s.setValue(value,juce::dontSendNotification);};
  show(length,pat.length);show(swing,pat.swing);show(velocity,step.velocity);
  show(chance,step.chance);show(ratchets,step.repeats);show(pitch,step.transpose);
  for(int i=0;i<4;++i)types[i].setToggleState(i==step.kind,juce::dontSendNotification);
  for(auto* s:{&velocity,&chance,&ratchets,&pitch})s->setEnabled(step.kind==Step::Hit||step.kind==Step::Accent);
  repaint();
 }
 void mouseDown(const juce::MouseEvent& e)override{
  auto pat=processor.patterns[part].load();
  for(int i=0;i<pat.length;++i)if(cell(i).contains(e.getPosition())){
   selected=i;
   if(e.mods.isPopupMenu()||e.mods.isShiftDown()){
    auto step=pat.at(i);step.kind=step.kind==Step::Rest?Step::Hit:Step::Rest;write(step);
   }else refresh();
   return;
  }
 }
 void paint(juce::Graphics& g)override{
  g.fillAll(dark);
  auto label=[&](const juce::String& text,int x,int y,int w,float size,juce::Colour colour){
   g.setColour(colour);g.setFont(juce::Font(juce::FontOptions(size,juce::Font::bold)));
   g.drawText(text,x,y,w,24,juce::Justification::centredLeft);
  };
  label("P"+juce::String(part+1)+"   RHYTHM",168,20,160,20,mint);
  label("LENGTH",343,20,60,13,dim);label("SWING",579,20,55,13,dim);
  auto pat=processor.patterns[part].load();
  for(int i=0;i<16;++i){
   auto area=cell(i);
   const auto step=pat.at(i);
   const bool enabled=i<pat.length;
   const auto cellColour=step.kind==Step::Accent?amber:step.kind==Step::Tie?juce::Colour(0xff96caf9):mint;
   const int x=area.getX();
   g.setColour(enabled?dim:dim.withAlpha(.35f));
   g.setFont(juce::Font(juce::FontOptions(13.f,juce::Font::bold)));
   g.drawText(juce::String(i+1),x,63,46,21,juce::Justification::centred);
   g.setColour(juce::Colour(enabled?0xff233633:0xff172422));
   g.fillRoundedRectangle(area.toFloat(),5);
   if(!enabled)continue;
   if(i==selected){g.setColour(mint);g.drawRoundedRectangle(area.toFloat(),5,2);}
   if(i==processor.localSteps[part].load()){
    g.setColour(amber);g.fillRoundedRectangle(float(x+3),201.f,40.f,4.f,2.f);
   }
   if(step.kind==Step::Rest||step.kind==Step::Tie){
    g.setColour(step.kind==Step::Tie?cellColour:dim);
    g.drawText(step.kind==Step::Rest?"-":"TIE",area,juce::Justification::centred);
   }else{
    const int h=std::max(2,step.velocity*46/150);
    g.setColour(cellColour);
    g.drawText((step.transpose>0?"+":juce::String{})+juce::String(step.transpose),x,94,46,20,juce::Justification::centred);
    g.setColour(cellColour.withAlpha(.25f+.75f*step.chance/100.f));
    for(int k=0;k<step.repeats;++k)g.fillRect(x+8+k*32/step.repeats,164-h,32/step.repeats-2,h);
    g.setColour(cellColour);
    g.drawText(step.chance<100?juce::String(step.chance)+"%":step.kind==Step::Accent?"ACC":"",x,169,46,21,juce::Justification::centred);
   }
  }
  label("STEP  "+juce::String(selected+1),28,225,132,18,mint);
  label("VELOCITY",28,271,180,13,dim);label("CHANCE",235,271,180,13,dim);
  label("RATCHETS",442,271,180,13,dim);label("TRANSPOSE",649,271,180,13,dim);
  g.setColour(juce::Colour(0xff314340));g.drawHorizontalLine(349,28,838);
  label("Click a step to edit.   Shift-click or right-click to toggle a rest.   Shortening the loop keeps hidden steps.",28,359,814,13,mint);
  label("Tie holds the previous note.   Accent adds 25% velocity.   Each ratchet repeats the same pitch.",28,384,814,13,dim);
 }
};
