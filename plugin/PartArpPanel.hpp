#pragma once
#include "ArpPatternPanel.hpp"

class PartArpPanel final : public juce::Component {
 using Settings=memorylab::PartArp;
 MemoryLabProcessor& processor;
 ArpPatternPanel detail;
 struct Row {
  juce::TextButton edit{"EDIT"};
  juce::ComboBox mode,rate,order,octaves;
  juce::Slider gate;
 };
 std::array<Row,4> rows;
 void store(int p){
  auto& r=rows[p];
  Settings s{r.mode.getSelectedId()-1,r.rate.getSelectedId()-1,
             r.order.getSelectedId()-1,r.octaves.getSelectedId(),int(r.gate.getValue())};
  processor.setPartArp(p,s.encode());
  refresh();
 }
public:
 explicit PartArpPanel(MemoryLabProcessor& proc):processor(proc),detail(proc){
  addChildComponent(detail);detail.setBounds(0,0,866,426);
  setComponentID("partArpPanel");
  for(int p=0;p<4;++p){
   auto& r=rows[p];
   const int y=96+60*p;
   const auto id=juce::String(p+1);
   auto setup=[&,p](juce::ComboBox& box,const juce::String& name,int x,int w,juce::StringArray items){
    addAndMakeVisible(box);
    box.setComponentID("localArp"+name+id);
    box.setTitle("Part "+id+" arp "+name);
    box.setBounds(x,y,w,32);
    box.addItemList(items,1);
    box.onChange=[this,p]{store(p);};
   };
   setup(r.mode,"Mode",83,141,{"Global","Independent","Off"});
   setup(r.rate,"Rate",236,119,{"1/4","1/8","1/16","1/32","1/8 triplet","1/16 triplet"});
   setup(r.order,"Order",367,119,{"Up","Down","Up / Down"});
   setup(r.octaves,"Octaves",498,71,{"1","2","3"});
   r.mode.setTooltip("Global follows ARP ON. Independent uses this row. Off plays direct notes. Re-press keys after changing modes.");
   addAndMakeVisible(r.gate);
   r.gate.setComponentID("localArpGate"+id);
   r.gate.setTitle("Part "+id+" arp gate");
   r.gate.setBounds(578,y,125,32);
   addAndMakeVisible(r.edit);r.edit.setBounds(775,y,63,32);
   r.edit.setComponentID("localArpEdit"+id);
   r.edit.setTitle("Part "+id+" rhythm editor");
   r.edit.onClick=[this,p]{detail.open(p);};
   r.gate.setRange(5,95,1);
   r.gate.setSliderStyle(juce::Slider::LinearHorizontal);
   r.gate.setTextBoxStyle(juce::Slider::TextBoxRight,false,55,30);
   r.gate.setTextValueSuffix(" %");
   r.gate.setDoubleClickReturnValue(true,50);
   r.gate.onValueChange=[this,p]{store(p);};
  }
  refresh();
 }
 void refresh(){
  if(detail.isVisible())detail.refresh();
  for(int p=0;p<4;++p){
   auto& r=rows[p];
   auto s=Settings::decode(processor.partArps[p].load());
   const bool local=s.mode==Settings::Independent;
   r.mode.setSelectedId(s.mode+1,juce::dontSendNotification);
   r.edit.setVisible(local);r.rate.setVisible(local);r.order.setVisible(local);r.octaves.setVisible(local);r.gate.setVisible(local);
   r.rate.setSelectedId(s.rate+1,juce::dontSendNotification);
   r.order.setSelectedId(s.order+1,juce::dontSendNotification);
   r.octaves.setSelectedId(s.octaves,juce::dontSendNotification);
   if(!r.gate.isMouseButtonDown())r.gate.setValue(s.gate,juce::dontSendNotification);
  }
  repaint();
 }
 void paint(juce::Graphics& g)override{
  const juce::Colour accentColour(0xffb9e7cb),labelColour(0xff91a9a1),stepColour(0xffedae65);
  g.fillAll(juce::Colour(0xff101a19));
  g.setColour(accentColour);g.setFont(juce::Font(juce::FontOptions(22.f,juce::Font::bold)));
  g.drawText("PART ARPEGGIATORS",28,15,400,32,juce::Justification::centredLeft);
  g.setFont(juce::Font(juce::FontOptions(14.f)));
  const bool enabled=processor.state.getRawParameterValue("arpOn")->load()>=.5f;
  g.drawText(juce::String(enabled?"GLOBAL ON    /    ":"GLOBAL OFF    /    ")+juce::String(processor.arpTempo.load(),1)
   +" BPM    /    "+(processor.arpHasHostTempo.load()?"HOST":"INTERNAL"),410,15,425,32,juce::Justification::centredRight);
  g.setColour(labelColour);g.setFont(juce::Font(juce::FontOptions(12.f)));
  auto label=[&](const char* text,int x){g.drawText(text,x,58,105,22,juce::Justification::centredLeft);};
  label("PART",28);label("MODE",83);label("RATE",236);label("ORDER",367);
  label("OCTAVES",498);label("GATE",586);label("STEP",712);label("RHYTHM",778);
  for(int p=0;p<4;++p){
   const int y=96+60*p;
   const bool active=processor.reservedPartVoices(processor.partAllocation(),p)>0&&!(processor.disabledParts.load()&(1u<<p));
   const auto s=Settings::decode(processor.partArps[p].load());
   const bool local=s.mode==Settings::Independent;
   g.setColour(juce::Colour(0xff243533));g.drawHorizontalLine(y-12,28,838);
   g.setColour(active?accentColour:labelColour);g.setFont(juce::Font(juce::FontOptions(16.f,juce::Font::bold)));
   g.drawText("P"+juce::String(p+1),28,y,50,32,juce::Justification::centredLeft);
   g.setFont(juce::Font(juce::FontOptions(14.f)));g.setColour(labelColour);
   if(s.mode==Settings::Global&&enabled){
    auto shared=[this](const char* id){return int(processor.state.getRawParameterValue(id)->load());};
    auto display=[&](int x,int width,const juce::String& text){
     g.drawText(text,x,y,width,32,juce::Justification::centredLeft);
    };
    display(245,109,rows[p].rate.getItemText(shared("arpRate")));
    display(376,110,rows[p].order.getItemText(shared("arpOrder")));
    display(508,54,juce::String(shared("arpOctaves")));
    display(587,146,juce::String(shared("arpGate"))+" %");
   }else if(!local){
    g.drawText(s.mode==Settings::Off?"Direct notes":"Global ARP is off  /  Direct notes",
               241,y,466,32,juce::Justification::centredLeft);
   }
   if(!active)g.drawText("Inactive",708,y,65,32,juce::Justification::centredLeft);
   else if(local||(s.mode==Settings::Global&&enabled)){
    const int step=local?processor.localSteps[p].load():processor.arpStep.load();
    const int length=local?processor.patterns[p].load().length:16;
    for(int i=0;i<length;++i){
     g.setColour(step==i?stepColour:accentColour.withAlpha(.28f));
     g.fillRect(710+(i%8)*7,y+7+(i/8)*10,5,7);
    }
   }
  }
  g.setFont(juce::Font(juce::FontOptions(13.f)));g.setColour(accentColour);
  g.drawText("Choose Independent and click EDIT to shape a rhythm. Off plays direct notes. Re-press keys after switching modes.",28,345,818,22,juce::Justification::centredLeft);
  g.setColour(labelColour);
  g.drawText("Set tempo on GLOBAL ARP. Choose 4-layer in PARTS to play all four sounds from one chord.",28,373,818,22,juce::Justification::centredLeft);
 }
};
