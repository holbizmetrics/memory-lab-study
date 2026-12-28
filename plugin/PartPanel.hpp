#pragma once
#include "Processor.hpp"

class PartPanel final:public juce::Component {
 MemoryLabProcessor&processor;
 juce::ComboBox mode;
 juce::TextButton keyboard{"KEYBOARD MODES"};
 std::array<juce::ComboBox,4> poly,glide,law;
 std::array<juce::Slider,4> time;
 std::array<juce::ToggleButton,4> legato;
 void storePlaying(int p){
  memorylab::Playing next;
  next.mono=poly[p].getSelectedId()==2;
  next.legato=next.mono&&legato[p].getToggleState();
  next.glide=memorylab::Playing::Glide(glide[p].getSelectedId()-1);
  next.rate=law[p].getSelectedId()==2;
  next.ms=int(time[p].getValue());
  processor.setPlaying(p,next);
  refresh();
 }
 juce::Slider split;
 juce::ToggleButton mpePitch{"MPE PITCH"};
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mpePitchAttachment;
 std::array<juce::ComboBox,4>channels;
 juce::ComboBox source;
 juce::TextButton undo{"UNDO"};
 std::array<juce::TextButton,4>edit,copy,swap,mute,solo;
 void selectSource(int from){
  source.setSelectedId(from+1,juce::dontSendNotification);
  for(int p=0;p<4;++p){
   const auto name="P"+juce::String(from+1);
   const auto target="P"+juce::String(p+1);
   copy[p].setEnabled(p!=from);
   swap[p].setEnabled(p!=from);
   copy[p].setButtonText(p==from?"SOURCE":"COPY "+name);
   swap[p].setButtonText(p==from?"SOURCE":"SWAP "+name);
   copy[p].setTooltip("Replace "+target+" with a copy of "+name+". Keep routing and PLAY.");
   swap[p].setTooltip("Exchange "+target+" and "+name+" sounds. Keep routing and PLAY.");
  }
 }
 std::array<juce::ToggleButton,4> play;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>modeAttachment;
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>splitAttachment;
 std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>,4>channelAttachments;
public:
 std::function<void()> onSelect;
 explicit PartPanel(MemoryLabProcessor&p):processor(p){
  setComponentID("partPanel");
  addAndMakeVisible(source);source.setComponentID("partSource");
  source.setTitle("Copy or swap source");
  source.addItemList({"P1","P2","P3","P4"},1);
  source.onChange=[this]{selectSource(source.getSelectedId()-1);};
  addAndMakeVisible(undo);undo.setComponentID("undoPartTransfer");
  undo.setTooltip("Undo the last copy or swap while the affected sounds are unchanged.");
  undo.onClick=[this]{processor.undoTransfer();refresh();};
  addAndMakeVisible(keyboard);keyboard.setComponentID("keyboardModes");
  keyboard.setClickingTogglesState(true);
  keyboard.onClick=[this]{refresh();};
  addAndMakeVisible(mode);mode.setComponentID("partMode");mode.addItem("Single - Part 1 / 8 voices",1);mode.addItem("2-layer - 4 voices per part",2);mode.addItem("2-way split - 4 per side",3);mode.addItem("4-layer - 2 voices per part",4);
  mode.setTooltip("One eight-voice budget. Changing mode clears held notes; layers consume a voice in each active part.");
  modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"partMode",mode);
  addAndMakeVisible(split);split.setComponentID("splitNote");split.setSliderStyle(juce::Slider::LinearHorizontal);split.setTextBoxStyle(juce::Slider::TextBoxRight,false,55,26);
  split.setTooltip("2-way split: Part 1 below this MIDI note number; Part 2 from this note upward. Routing edits clear held notes.");
  splitAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,"splitNote",split);
  addAndMakeVisible(mpePitch);mpePitch.setComponentID("mpePitch");
  mpePitch.setTooltip("Lower-zone pitch: channel 1 bends the zone; channels 2 to 16 bend individual notes. Set MIDI INPUT to OMNI for the part.");
  mpePitchAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,"mpePitch",mpePitch);
  for(int part=0;part<4;++part){
   const auto number=juce::String(part+1);
   auto setup=[this,part,number](juce::ComboBox& box,const juce::String& id,juce::StringArray items){
    addChildComponent(box);box.setComponentID(id+number);box.addItemList(items,1);
    box.onChange=[this,part]{storePlaying(part);};
   };
   setup(poly[part],"keyMode",{"Poly","Mono"});
   setup(glide[part],"keyGlide",{"Off","Always","Fingered"});
   setup(law[part],"keyLaw",{"Constant time","Constant rate"});
   auto& tie=legato[part];addChildComponent(tie);tie.setComponentID("legato"+number);
   tie.setTitle("Legato Part "+number);tie.onClick=[this,part]{storePlaying(part);};
   tie.setTooltip("Mono only. Hold a key while playing another to continue the envelopes.");
   auto& duration=time[part];addChildComponent(duration);duration.setComponentID("keyTime"+number);
   duration.setRange(1,2000,1);duration.setSkewFactorFromMidPoint(200);
   duration.setSliderStyle(juce::Slider::LinearHorizontal);
   duration.setTextBoxStyle(juce::Slider::TextBoxRight,false,108,28);
   duration.setDoubleClickReturnValue(true,120);
   duration.onValueChange=[this,part]{storePlaying(part);};
   addAndMakeVisible(edit[part]);edit[part].setComponentID("editPart"+juce::String(part+1));edit[part].setButtonText("EDIT PART "+juce::String(part+1));
   edit[part].onClick=[this,part]{processor.editingPart=part;if(onSelect)onSelect();};
   addAndMakeVisible(copy[part]);copy[part].setComponentID("copyToPart"+number);
   copy[part].onClick=[this,part]{processor.copyPart(source.getSelectedId()-1,part);refresh();};
   addAndMakeVisible(swap[part]);swap[part].setComponentID("swapWithPart"+number);
   swap[part].onClick=[this,part]{processor.swapParts(source.getSelectedId()-1,part);refresh();};
   auto&channel=channels[part];addAndMakeVisible(channel);channel.setComponentID("part"+juce::String(part+1)+"Channel");channel.addItem("OMNI",1);
   for(int c=1;c<=16;++c)channel.addItem("Channel "+juce::String(c),c+1);
   channel.setTooltip("Receive notes on this MIDI channel, or OMNI. Channel changes clear held notes.");
   channelAttachments[part]=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"part"+juce::String(part+1)+"Channel",channel);
   addAndMakeVisible(play[part]);
   play[part].setComponentID("playPart"+juce::String(part+1));
   play[part].setTitle("Play Part "+juce::String(part+1));
   play[part].setTooltip("Include this part in the saved mix when the allocation gives it voices.");
   play[part].onClick=[this,part]{processor.togglePartPlayback(part);refresh();};
   for(auto* control:{&mute[part],&solo[part]}){
    const bool isSolo=control==&solo[part];
    const juce::String label=isSolo?"Solo":"Mute";
    addAndMakeVisible(*control);
    control->setButtonText(label.toUpperCase());
    control->setTitle(label+" Part "+juce::String(part+1));
    control->setComponentID(label.toLowerCase()+"Part"+juce::String(part+1));
    control->setTooltip(isSolo?"Hear soloed parts, including muted parts while solo is on.":"Silence this part in the layer. Its notes and sound settings continue.");
    control->onClick=[this,part,isSolo]{
     auto& mask=isSolo?processor.soloedParts:processor.mutedParts;
     mask.fetch_xor(1u<<part);
     refresh();
    };
   }
  }
  selectSource(processor.editingPart.load());
  refresh();
 }
 void visibilityChanged()override{
  if(isVisible())selectSource(processor.editingPart.load());
 }
 void refresh(){
  const bool show=keyboard.getToggleState();
  source.setVisible(!show);undo.setVisible(!show);
  undo.setEnabled(processor.canUndoTransfer());
  keyboard.setButtonText(show?"BACK TO ROUTING":"KEYBOARD MODES");
  for(int p=0;p<4;++p){
   copy[p].setVisible(!show);swap[p].setVisible(!show);channels[p].setVisible(!show);play[p].setVisible(!show);
   mute[p].setVisible(!show);solo[p].setVisible(!show);edit[p].setVisible(!show);
   poly[p].setVisible(show);legato[p].setVisible(show);glide[p].setVisible(show);
   law[p].setVisible(show);time[p].setVisible(show);
   const auto m=memorylab::Playing::decode(processor.playingModes[p].load());
   poly[p].setSelectedId(m.mono?2:1,juce::dontSendNotification);
   legato[p].setEnabled(m.mono);legato[p].setToggleState(m.legato,juce::dontSendNotification);
   glide[p].setSelectedId(int(m.glide)+1,juce::dontSendNotification);
   law[p].setSelectedId(m.rate?2:1,juce::dontSendNotification);
   law[p].setEnabled(m.glide!=memorylab::Playing::Off);
   time[p].setEnabled(law[p].isEnabled());
   const juce::String suffix=m.rate?" ms/oct":" ms";
   if(time[p].getTextValueSuffix()!=suffix)time[p].setTextValueSuffix(suffix);
   if(!time[p].isMouseButtonDown())time[p].setValue(m.ms,juce::dontSendNotification);
  }
  const int allocationMode=processor.partAllocation();
  split.setEnabled(allocationMode==2);split.setAlpha(allocationMode==2?1.f:.35f);
  const auto muteMask=processor.mutedParts.load(),soloMask=processor.soloedParts.load();
  const auto disabledMask=processor.disabledParts.load();
  for(int p=0;p<4;++p){
   const bool plays=(disabledMask&(1u<<p))==0;
   const bool active=plays&&MemoryLabProcessor::reservedPartVoices(allocationMode,p)>0;
   play[p].setToggleState(plays,juce::dontSendNotification);
   edit[p].setToggleState(processor.editingPart.load()==p,juce::dontSendNotification);
   mute[p].setEnabled(active);solo[p].setEnabled(active);
   mute[p].setToggleState(active&&(muteMask&(1u<<p)),juce::dontSendNotification);
   solo[p].setToggleState(active&&(soloMask&(1u<<p)),juce::dontSendNotification);
  }
  repaint();
 }
 void resized()override{
  source.setBounds(430,12,84,32);undo.setBounds(524,12,99,32);
  keyboard.setBounds(642,12,192,32);
  mode.setBounds(32,72,260,32);split.setBounds(335,72,330,32);mpePitch.setBounds(690,72,145,32);
  for(int p=0;p<4;++p){
   const int y=150+p*44;
   poly[p].setBounds(99,y,106,32);legato[p].setBounds(232,y,39,32);
   glide[p].setBounds(292,y,132,32);law[p].setBounds(438,y,166,32);time[p].setBounds(615,y,222,32);
   edit[p].setBounds(32,y,104,32);copy[p].setBounds(145,y,96,32);swap[p].setBounds(249,y,96,32);channels[p].setBounds(358,y,111,32);
   play[p].setBounds(485,y,37,32);mute[p].setBounds(530,y,56,32);solo[p].setBounds(594,y,56,32);
  }
 }
 void paint(juce::Graphics&g)override{
  g.fillAll(juce::Colour(0xff101819));g.setColour(juce::Colour(0xffe5eee8));g.setFont(juce::Font(juce::FontOptions(23.f,juce::Font::bold)));g.drawText("PARTS / EIGHT VOICES TOTAL",32,8,760,38,juce::Justification::centredLeft);
  g.setColour(juce::Colour(0xff91a9a1));g.setFont(juce::Font(juce::FontOptions(12.f)));g.drawText("ALLOCATION",32,48,260,20,juce::Justification::centredLeft);g.drawText("SPLIT / MIDI NOTE NUMBER",335,48,330,20,juce::Justification::centredLeft);if(keyboard.getToggleState()){
   auto label=[&](const juce::String& text,int x,int width){g.drawText(text,x,121,width,22,juce::Justification::centredLeft);};
   label("PART",32,60);label("MODE",99,100);label("LEGATO",220,70);
   label("GLIDE",292,120);label("BEHAVIOUR",438,160);label("TIME / OCTAVE TIME",618,210);
   for(int p=0;p<4;++p){
    const bool active=processor.reservedPartVoices(processor.partAllocation(),p)>0&&!(processor.disabledParts.load()&(1u<<p));
    g.setColour(active?juce::Colour(0xffb9e7cb):juce::Colour(0xffedae65));
    g.drawText("P"+juce::String(p+1)+(active?"":" off"),32,150+p*44,65,32,juce::Justification::centredLeft);
   }
   g.setColour(juce::Colour(0xff91a9a1));
   g.drawText("Mono returns to the last held key. Legato keeps the envelopes running when keys overlap.",32,337,800,22,juce::Justification::centredLeft);
   g.drawText("Fingered glides only on overlapping keys. Constant rate uses the time to travel one octave.",32,361,800,22,juce::Justification::centredLeft);
   g.drawText("Changing Poly / Mono silences that part. Keyboard settings are saved with the patch and project.",32,385,800,22,juce::Justification::centredLeft);
   return;
  }
  g.drawText("SOURCE",354,12,70,32,juce::Justification::centredRight);
  g.drawText("EDIT SOUND",32,121,104,22,juce::Justification::centredLeft);
  g.drawText("COPY HERE",145,121,96,22,juce::Justification::centredLeft);
  g.drawText("SWAP WITH",249,121,96,22,juce::Justification::centredLeft);
  g.drawText("MIDI INPUT",358,121,111,22,juce::Justification::centredLeft);g.drawText("PLAY",485,121,37,22,juce::Justification::centred);g.drawText("VOICE RESERVATION / ZONE",665,121,185,22,juce::Justification::centredLeft);
  const int m=processor.partAllocation(),n=int(std::round(processor.state.getRawParameterValue("splitNote")->load()));
  for(int p=0;p<4;++p){
   const int count=MemoryLabProcessor::reservedPartVoices(m,p);
   const auto zone=m==2&&p<2?(p==0?"MIDI 0-"+juce::String(n-1):"MIDI "+juce::String(n)+"-127"):juce::String("Full keyboard");
   g.setColour(count?juce::Colour(0xffb9e7cb):juce::Colour(0xff657b75));g.drawText(count?juce::String(count)+" voices / "+zone:"Inactive in this allocation",665,150+p*44,185,32,juce::Justification::centredLeft);
  }
  g.setColour(juce::Colour(0xff91a9a1));g.drawText("Routing edits silence held notes. Layer outputs add together; lower part OUTPUT levels as needed.",32,337,800,24,juce::Justification::centredLeft);
  g.drawText("PLAY is saved with the patch and project. MUTE and SOLO are temporary.",32,364,800,22,juce::Justification::centredLeft);
  g.drawText("Choose a source, then copy or swap on another row. Sounds move with output and glide. Zones stay put.",32,388,800,22,juce::Justification::centredLeft);
 }
};

