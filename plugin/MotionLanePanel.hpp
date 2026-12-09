#pragma once
#include "Processor.hpp"

class MotionLanePanel final:public juce::Component {
 MemoryLabProcessor& processor;
 juce::ToggleButton enabled{"ENABLE LANE"};
 juce::ComboBox part,destination,length,trigger;
 juce::TextButton triangle{"TRIANGLE"},clear{"FLATTEN"};
 juce::Label inactivePart;
 juce::Rectangle<float> graph{32,147,800,172};
 int previousPoint=-1,previousValue=0;

 int selectedPart()const{return processor.editingPart.load();}
 memorylab::MotionLane lane()const{return memorylab::MotionLane::decode(processor.motionLanes[selectedPart()].load());}
 void save(const memorylab::MotionLane& next){processor.setMotionLane(selectedPart(),next);repaint();}
 void drawPoint(juce::Point<float> position){
  const auto x=juce::jlimit(0.f,.99999f,(position.x-graph.getX())/graph.getWidth());
  const int point=int(x*memorylab::MotionLane::steps);
  const int value=juce::jlimit(-63,63,int(std::round(63.f*(graph.getCentreY()-position.y)/(graph.getHeight()*.5f))));
  auto next=lane();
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
  addAndMakeVisible(triangle);triangle.setComponentID("motionLaneTriangle");
  triangle.onClick=[this]{auto next=lane();next.points={-63,-32,0,32,63,32,0,-32};save(next);};
  addAndMakeVisible(clear);clear.setComponentID("motionLaneFlatten");
  clear.onClick=[this]{auto next=lane();next.points.fill(0);save(next);};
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
  repaint();
 }
 void resized()override{
  part.setBounds(32,75,110,32);destination.setBounds(164,75,155,32);
  length.setBounds(341,75,115,32);trigger.setBounds(478,75,160,32);
  enabled.setBounds(667,75,165,32);
  triangle.setBounds(32,339,116,30);clear.setBounds(158,339,116,30);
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
  g.drawText("Drag across the eight points. The middle line is zero modulation.",32,118,800,20,juce::Justification::centredLeft);
  g.setColour(juce::Colour(0xff090f10));g.fillRect(graph);
  g.setColour(grid);g.drawRect(graph);g.drawHorizontalLine(int(graph.getCentreY()),graph.getX(),graph.getRight());
  constexpr int steps=memorylab::MotionLane::steps;
  const float width=graph.getWidth()/steps;
  for(int i=1;i<steps;++i)g.drawVerticalLine(int(graph.getX()+width*i),graph.getY(),graph.getBottom());
  const auto current=lane();
  juce::Path curve;
  for(int i=0;i<=steps;++i){
   const float x=graph.getX()+width*i;
   const float y=graph.getCentreY()-graph.getHeight()*.5f*float(current.points[i%steps])/63.f;
   if(i==0)curve.startNewSubPath(x,y);else curve.lineTo(x,y);
  }
  g.setColour(current.enabled?accent:text);g.strokePath(curve,juce::PathStrokeType(2.f));
  for(int i=0;i<steps;++i){
   const float y=graph.getCentreY()-graph.getHeight()*.5f*float(current.points[i])/63.f;
   g.fillEllipse(graph.getX()+width*i-2.f,y-2.f,4.f,4.f);
  }
  const auto position=processor.motionPositions[selectedPart()].load();
  if(current.enabled&&position>=0){
   g.setColour(juce::Colour(0xfff3ba77));
   g.drawVerticalLine(int(graph.getX()+position*graph.getWidth()),graph.getY(),graph.getBottom());
  }
  const char* ranges[]{"Cutoff: +/- 2 octaves","Filter profile: +/- 0.50","Resonance: +/- 2.00 Q"};
  g.setColour(text);g.drawText(ranges[int(current.destination)],292,339,300,30,juce::Justification::centredLeft);
  g.drawText("Uses host tempo when available, otherwise the part's LFO 1 fallback BPM.",32,387,800,24,juce::Justification::centredLeft);
 }
};
