#pragma once
#include "Processor.hpp"

class MotionLanePanel final:public juce::Component {
 MemoryLabProcessor& processor;
 juce::ToggleButton enabled{"ENABLE LANE"};
 juce::ComboBox part,destination,length,trigger;
 using Shape=memorylab::MotionShape;
 juce::ComboBox shape;
 juce::TextButton invert{"INVERT"},reverse{"REVERSE"},smooth{"SMOOTH"},clear{"FLATTEN"};
 juce::Slider depth;
 juce::Label inactivePart;
 juce::Rectangle<float> graph{32,147,800,172};
 int previousPoint=-1,previousValue=0;

 int selectedPart()const{return processor.editingPart.load();}
 memorylab::MotionLane lane()const{return processor.motionLane(selectedPart());}
 void save(const memorylab::MotionLane& next){processor.setMotionLane(selectedPart(),next);refresh();}
 void drawPoint(juce::Point<float> position){
  const auto x=juce::jlimit(0.f,.99999f,(position.x-graph.getX())/graph.getWidth());
  const int point=int(x*memorylab::MotionLane::steps);
  const int value=juce::jlimit(-63,63,int(std::round(63.f*(graph.getCentreY()-position.y)/(graph.getHeight()*.5f))));
  auto next=lane();
  // Drawing edits the unscaled curve as seen on screen. Bake any transforms
  // into the points once, so dragging is independent of direction and depth.
  if(next.style.shape!=Shape::drawn||next.style.inverted||next.style.reversed){
   auto source=next;
   source.style.depth=100;
   for(int i=0;i<next.steps;++i)next.points[i]=juce::roundToInt(63.*source.sample(double(i)/next.steps));
   next.style.shape=Shape::drawn;
   next.style.inverted=next.style.reversed=false;
  }
  if(previousPoint>=0&&previousPoint!=point){
   const auto lo=std::min(previousPoint,point),hi=std::max(previousPoint,point);
   for(int i=lo;i<=hi;++i){
    const float fraction=float(i-previousPoint)/float(point-previousPoint);
    next.points[i]=int(std::round(previousValue+fraction*(value-previousValue)));
   }
  }else next.points[point]=value;
  save(next);
  previousPoint=point;previousValue=value;
 }
public:
 std::function<void()> onSelect;
 explicit MotionLanePanel(MemoryLabProcessor& owner):processor(owner){
  setComponentID("motionLanePanel");
  addChildComponent(inactivePart);
  inactivePart.setComponentID("motionLaneInactivePart");
  inactivePart.setFont(juce::Font(juce::FontOptions(12.f)));
  inactivePart.setColour(juce::Label::textColourId,juce::Colour(0xfff3ba77));
  addAndMakeVisible(enabled);enabled.setComponentID("motionLaneEnabled");
  enabled.onClick=[this]{auto next=lane();next.enabled=enabled.getToggleState();save(next);};
  addAndMakeVisible(part);part.setComponentID("motionLanePart");
  for(int i=1;i<=4;++i)part.addItem("Part "+juce::String(i),i);
  part.onChange=[this]{if(part.getSelectedId()>0){processor.editingPart=part.getSelectedId()-1;if(onSelect)onSelect();refresh();}};
  addAndMakeVisible(destination);destination.setComponentID("motionLaneDestination");
  destination.addItem("Cutoff",1);destination.addItem("Filter profile",2);destination.addItem("Resonance",3);
  destination.onChange=[this]{if(destination.getSelectedId()>0){auto next=lane();next.destination=memorylab::MotionDestination(destination.getSelectedId()-1);save(next);}};
  addAndMakeVisible(length);length.setComponentID("motionLaneLength");
  for(int i=0;i<6;++i)length.addItem(juce::String(1<<i)+((i==0)?" beat":" beats"),i+1);
  length.onChange=[this]{if(length.getSelectedId()>0){auto next=lane();next.lengthIndex=length.getSelectedId()-1;save(next);}};
  addAndMakeVisible(trigger);trigger.setComponentID("motionLaneTrigger");
  trigger.addItem("Loop with host",1);trigger.addItem("Restart on note",2);
  trigger.onChange=[this]{auto next=lane();next.restartOnNote=trigger.getSelectedId()==2;save(next);};
  addAndMakeVisible(shape);shape.setComponentID("motionLaneShape");shape.setName("Motion shape");
  shape.addItemList({"Drawn","Triangle","Sine","Sawtooth Up","Sawtooth Down","Square"},1);
  shape.setTooltip("Choose a waveform or return to Drawn to recall your eight points.");
  shape.onChange=[this]{
   if(shape.getSelectedId()>0){auto next=lane();next.style.shape=Shape(shape.getSelectedId()-1);save(next);}
  };
  for(auto* b:{&invert,&reverse,&smooth}){addAndMakeVisible(b);b->setClickingTogglesState(true);}
  invert.setComponentID("motionLaneInvert");reverse.setComponentID("motionLaneReverse");smooth.setComponentID("motionLaneSmooth");
  invert.setTooltip("Flip the modulation above and below the centre line.");
  reverse.setTooltip("Read the cycle backwards. A symmetric triangle sounds the same.");
  smooth.setTooltip("Soften saw and square edges over 1/64 of a cycle.");
  invert.onClick=[this]{auto next=lane();next.style.inverted=invert.getToggleState();save(next);};
  reverse.onClick=[this]{auto next=lane();next.style.reversed=reverse.getToggleState();save(next);};
  smooth.onClick=[this]{auto next=lane();next.style.smooth=smooth.getToggleState();save(next);};
  addAndMakeVisible(depth);depth.setComponentID("motionLaneDepth");depth.setName("Motion depth");
  depth.setSliderStyle(juce::Slider::LinearHorizontal);depth.setTextBoxStyle(juce::Slider::TextBoxRight,false,55,26);
  depth.setRange(0,100,1);depth.setTextValueSuffix("%");depth.setDoubleClickReturnValue(true,100);
  depth.setTooltip("Scale the movement without changing your curve. Double-click for full depth.");
  depth.onValueChange=[this]{auto next=lane();next.style.depth=juce::roundToInt(depth.getValue());save(next);};
  addAndMakeVisible(clear);clear.setComponentID("motionLaneFlatten");
  clear.onClick=[this]{auto next=lane();next.points.fill(0);next.style={};save(next);};
 }
 void refresh(){
  const auto current=lane();
  const int selected=selectedPart();
  const bool inactive=MemoryLabProcessor::reservedPartVoices(processor.partAllocation(),selected)==0;
  const bool playOff=(processor.disabledParts.load()&(1u<<selected))!=0;
  const auto name="Part "+juce::String(selected+1);
  inactivePart.setText(inactive?name+" is inactive in this allocation. Choose 4-layer on Parts to hear it.":
                      name+" has Play switched off. Check Play on Parts to hear it.",juce::dontSendNotification);
  inactivePart.setVisible(inactive||playOff);
  enabled.setToggleState(current.enabled,juce::dontSendNotification);
  part.setSelectedId(1+selected,juce::dontSendNotification);
  destination.setSelectedId(1+int(current.destination),juce::dontSendNotification);
  length.setSelectedId(1+current.lengthIndex,juce::dontSendNotification);
  trigger.setSelectedId(current.restartOnNote?2:1,juce::dontSendNotification);
  shape.setSelectedId(1+int(current.style.shape),juce::dontSendNotification);
  invert.setToggleState(current.style.inverted,juce::dontSendNotification);
  reverse.setToggleState(current.style.reversed,juce::dontSendNotification);
  smooth.setEnabled(current.style.hasEdges());
  smooth.setToggleState(current.style.hasEdges()&&current.style.smooth,juce::dontSendNotification);
  if(!depth.isMouseButtonDown())depth.setValue(current.style.depth,juce::dontSendNotification);
  repaint();
 }
 void resized()override{
  part.setBounds(32,75,110,32);destination.setBounds(164,75,155,32);
  length.setBounds(341,75,115,32);trigger.setBounds(478,75,160,32);
  enabled.setBounds(667,75,165,32);
  shape.setBounds(86,336,154,30);invert.setBounds(252,336,74,30);
  reverse.setBounds(334,336,86,30);smooth.setBounds(428,336,84,30);
  depth.setBounds(578,336,152,30);clear.setBounds(742,336,90,30);
  inactivePart.setBounds(28,368,808,20);
 }
 void mouseDown(const juce::MouseEvent& event)override{
  previousPoint=-1;
  if(graph.contains(event.position))drawPoint(event.position);
 }
 void mouseDrag(const juce::MouseEvent& event)override{
  if(previousPoint>=0)drawPoint(event.position);
 }
 void mouseUp(const juce::MouseEvent&)override{previousPoint=-1;}
 void paint(juce::Graphics& g)override{
  const juce::Colour text(0xff91a9a1),accent(0xffb9e7cb),grid(0xff344a43);
  g.fillAll(juce::Colour(0xff101819));
  g.setColour(juce::Colour(0xffe5eee8));g.setFont(juce::Font(juce::FontOptions(23.f,juce::Font::bold)));
  g.drawText("MOTION SEQUENCE",32,8,800,40,juce::Justification::centredLeft);
  g.setColour(text);g.setFont(juce::Font(juce::FontOptions(12.f)));
  g.drawText("PART",32,51,110,20,juce::Justification::centredLeft);
  g.drawText("DESTINATION",164,51,155,20,juce::Justification::centredLeft);
  g.drawText("LENGTH",341,51,115,20,juce::Justification::centredLeft);
  g.drawText("TRIGGER",478,51,160,20,juce::Justification::centredLeft);
  const auto current=lane();
  g.drawText(current.style.shape==Shape::drawn?"Drag to edit eight points. The centre line is zero.":"Drag to convert this shape to eight editable points.",32,118,518,20,juce::Justification::centredLeft);
  const char* ranges[]{"Cutoff: +/- 2 octaves","Filter profile: +/- 0.50","Resonance: +/- 2.00 Q"};
  g.drawText(ranges[int(current.destination)],550,118,282,20,juce::Justification::centredRight);
  g.drawText("SHAPE",32,336,54,30,juce::Justification::centredLeft);
  g.drawText("DEPTH",524,336,54,30,juce::Justification::centredLeft);
  g.setColour(juce::Colour(0xff090f10));g.fillRect(graph);
  g.setColour(grid);g.drawRect(graph);g.drawHorizontalLine(int(graph.getCentreY()),graph.getX(),graph.getRight());
  constexpr int steps=memorylab::MotionLane::steps;
  const float width=graph.getWidth()/steps;
  for(int i=1;i<steps;++i)g.drawVerticalLine(int(graph.getX()+width*i),graph.getY(),graph.getBottom());
  auto plot=[&](const memorylab::MotionLane& wave,juce::Colour colour,float thickness){
   auto y=[&](double phase){return graph.getCentreY()-graph.getHeight()*.5f*float(wave.sample(phase));};
   juce::Path curve;
   curve.startNewSubPath(graph.getX(),y(0));
   const int count=wave.style.shape==Shape::drawn?steps:512;
   for(int i=1;i<=count;++i){
    const double t=double(i)/count;
    const float x=graph.getX()+graph.getWidth()*float(t);
    if(wave.style.hasEdges()&&!wave.style.smooth&&(i==count||(wave.style.shape==Shape::square&&i==count/2)))
     curve.lineTo(x,y(std::nextafter(t,0.)));
    curve.lineTo(x,y(t));
   }
   g.setColour(colour);g.strokePath(curve,juce::PathStrokeType(thickness));
   if(wave.style.shape==Shape::drawn&&wave.style.depth==100)
    for(int i=0;i<steps;++i)g.fillEllipse(graph.getX()+width*i-2.f,y(double(i)/steps)-2.f,4.f,4.f);
  };
  if(current.style.depth<100){auto full=current;full.style.depth=100;plot(full,text.withAlpha(.46f),1.f);}
  plot(current,current.enabled?accent:text,2.f);
  const auto position=processor.motionPositions[selectedPart()].load();
  if(current.enabled&&position>=0){
   g.setColour(juce::Colour(0xfff3ba77));
   g.drawVerticalLine(int(graph.getX()+position*graph.getWidth()),graph.getY(),graph.getBottom());
  }
  g.setColour(text);
  g.drawText("Uses host tempo when available, otherwise the part's LFO 1 fallback BPM.",32,387,800,24,juce::Justification::centredLeft);
 }
};
