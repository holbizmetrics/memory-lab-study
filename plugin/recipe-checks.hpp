#pragma once
#include "Recipes.hpp"
void recipeChecks(){
 using namespace memorylab::recipes;
 auto p=std::make_unique<MemoryLabProcessor>();
 Session s;
 check(fields().size()==128,"unexpected recipe field count");
 for(int part=0;part<4;part++){
  for(const auto& f:fields()){
   auto* q=p->state.getParameter(MemoryLabProcessor::partId(part,f.id));
   check(q!=nullptr,f.id.toRawUTF8());
   for(float t:{0.f,.173f,.523f,1.f}){
    float result=0;
    auto v=display(f,*q,t);
    if(!decode(f,*q,v,result)||display(f,*q,result)!=v)
     throw std::runtime_error((f.id+" failed at "+v).toStdString());
   }
  }
  auto text=memorylab::recipes::copy(*p,part);
  auto message=s.preview(*p,text);
  check(message=="No changes needed.",message.toRawUTF8());
 }
 auto original=memorylab::patch::encode(*p);
 String all=header;
 for(int part=0;part<4;++part)for(const auto& f:fields()){
  auto* q=p->state.getParameter(MemoryLabProcessor::partId(part,f.id));
  all<<"\n"<<path(part,f)<<" = "<<display(f,*q,q->getValue()>.5f?.173f:.843f);
 }
 auto report=s.preview(*p,all);
 check(report.isEmpty(),report.toRawUTF8());
 check(s.commit()&&s.preview(*p,all)=="No changes needed.","four-part recipe readback");
 check(s.commit(true)&&memorylab::patch::encode(*p)==original,"four-part undo");
 String sample="Memory Lab tweak v1\nPart 1 / Cutoff = 900 Hz\nPart 2 / Amp / Attack = 50 ms\nPart 3 / Shared drive = 3\nPart 4 / LFO 2 shape = Triangle";
 for(auto bad:{"Part 1 / Cutoff = 1500 Hz","Part 1 / volume = 0","Part 5 / Cutoff = 400 Hz","Part 1 / Cutoff = 3 ms","Part 2 / Resonance = 9999 Q","Part 2 / Detune = 1.0001 cents"}){
  check(s.preview(*p,sample+"\n"+bad).isNotEmpty()&&!s.commit(),"bad recipe accepted");
 }
 auto err=s.preview(*p,sample);
 check(err.isEmpty(),err.toRawUTF8());
 s.cancel();
 check(!s.commit()&&memorylab::patch::encode(*p)==original,"cancel changed patch");
 s.preview(*p,sample);
 set(*p,"cutoff",710);
 auto edited=memorylab::patch::encode(*p);
 check(!s.commit()&&memorylab::patch::encode(*p)==edited,"stale apply");
 check(s.preview(*p,sample).isEmpty()&&s.commit(),"apply failed");
 check(s.preview(*p,sample)=="No changes needed.","readback failed");
 check(s.commit(true)&&memorylab::patch::encode(*p)==edited,"undo failed");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto click=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&b->isEnabled()&&bool(b->onClick),id);b->onClick();
 };
 click("presetPage");click("openRecipes");
 auto* changes=find(*editor,"recipeCOPYCHANGES");
 check(changes&&!changes->isEnabled(),"copy changes before capture");
 click("recipeCAPTURE");
 check(changes->isEnabled()&&p->recipeReference.size()==512,"capture all parts");
 String clipboard="leave intact";
 auto write=[&](const String& v){clipboard=v;};
 check(copyChanges(*p,write)==0&&clipboard=="leave intact","empty changes touched clipboard");
 click("recipeBACK");click("openRecipes");
 set(*p,"cutoff",600);set(*p,"part3__ampAttack",800);
 set(*p,"part2__drive",3);set(*p,"part2__drive",0);
 set(*p,"volume",.18f);
 auto afterEdits=memorylab::patch::encode(*p);
 check(copyChanges(*p,write)==2&&clipboard=="Memory Lab tweak v1\nPart 1 / Cutoff = 600 Hz\nPart 3 / Amp / Attack = 800 ms","capture included extra controls");
 check(memorylab::patch::encode(*p)==afterEdits,"copy changed patch");
 auto other=std::make_unique<MemoryLabProcessor>();
 check(memorylab::patch::apply(*other,edited).wasOk()&&other->recipeReference.isEmpty(),"reference leaked");
 check(s.preview(*other,clipboard).isEmpty()&&s.commit(),"changes failed to replay");
 juce::StringArray left,right;
 check(snapshot(*p,left)&&snapshot(*other,right)&&left==right,"replay differs");
 check(s.commit(true)&&memorylab::patch::encode(*other)==edited,"replay undo");
 check(memorylab::patch::apply(*p,edited).wasOk(),"restore reference patch");
 check(copyChanges(*p,write)==0,"reference drift");
 check(s.preview(*p,clipboard+header).contains("Repeated header"),"joined header diagnostic");
 check(s.preview(*p,clipboard+"\n"+header).contains("Repeated header"),"second header diagnostic");
 auto* input=dynamic_cast<juce::TextEditor*>(find(*editor,"recipeInput"));
 check(input,"missing input");
 input->setText(sample,false);
 click("recipePREVIEW");click("recipeAPPLY");click("recipeCAPTURE");click("recipeCOPYCHANGES");click("recipeUNDO");
 check(memorylab::patch::encode(*p)==edited,"editor undo failed");
 check(copyChanges(*p,write)>0,"recapture did not replace reference");
 check(s.preview(*p,sample).isEmpty()&&s.commit(),"second apply");
 set(*p,"cutoff",800);
 edited=memorylab::patch::encode(*p);
 check(!s.commit(true)&&memorylab::patch::encode(*p)==edited,"stale undo");
 // The rejected undo deliberately leaves Part 2 attack at 50 ms.
 check(s.preview(*p,"Memory Lab tweak v2\nPart 2 / Amp / Attack += 80 ms").isEmpty()&&
       s.summary.contains("50 ms  ->  130 ms"),"relative attack uses the actual edited sound");
 s.cancel();
 check(memorylab::patch::apply(*p,original).wasOk(),"restore defaults before multi-part recipe");
 const String v2="Memory Lab tweak v2\n";
 const String transform=v2+"Part 1 / Cutoff -= 1 oct\nPart 2 / Amp / Attack += 80 ms\n"
  "Part 3 / Voice drive += 3 dB\nPart 4 / Stereo spread += 15 pp\n"
  "Part 1 / Amp / Release *= 1.5\nPart 3 / Filter family = BP4";
 for(int start:{800,2000,12001}){
  set(*p,"cutoff",float(start));
  const auto saved=memorylab::patch::encode(*p);
  auto diagnostic=s.preview(*p,transform);
  check(diagnostic.isEmpty(),diagnostic.toRawUTF8());
  check(s.pending.size()==6&&s.summary.contains(String(start)+" Hz  ->  "+String((start+1)/2)+" Hz"),"octave resolution");
  check(s.preview(*p,transform).isEmpty()&&memorylab::patch::encode(*p)==saved,"preview drift");
  check(s.commit(),"relative apply");
  String expected=String(header)+"\nPart 1 / Cutoff = "+String((start+1)/2)+" Hz\nPart 2 / Amp / Attack = 92 ms\n"
   "Part 3 / Voice drive = 3 dB\nPart 4 / Stereo spread = 0.15\nPart 1 / Amp / Release = 750 ms\nPart 3 / Filter family = BP4";
  auto readback=s.preview(*p,expected);
  if(readback!="No changes needed.")throw std::runtime_error(("relative readback "+readback+" "+s.summary).toStdString());
  check(s.commit(true)&&memorylab::patch::encode(*p)==saved,"relative undo");
 }
 for(auto bad:{"Cutoff += 1 oct","Cutoff *= 2 Hz","Cutoff -= 12000 Hz","Cutoff -= -1 oct","Cutoff *= nan",
               "Stereo spread += 10 %","Stereo spread += 0.1 pp","Amp / Attack += 0.5 ms","Voice drive += 25 dB",
               "Filter family *= 1","Modern filter += 1","Cutoff + = 1 Hz","Cutoff *= 0","Cutoff += 1 ms"}){
  check(s.preview(*p,v2+"Part 2 / Cutoff = 800 Hz\nPart 1 / "+bad).startsWith("Line 3")&&!s.commit(),"invalid v2 partially applied");
 }
 check(s.preview(*p,String(header)+"\nPart 1 / Cutoff *= 0.5").contains("v2"),"v1 accepted relative change");
 check(s.preview(*p,transform+"\nPart 1 / Filter / Cutoff = 200 Hz").contains("repeated"),"duplicate relative target");
 check(s.preview(*p,transform).isEmpty(),"relative preview");
 set(*p,"cutoff",1000);
 auto stale=memorylab::patch::encode(*p);
 check(!s.commit()&&memorylab::patch::encode(*p)==stale,"relative stale apply");
 input->setText(v2+"Part 1 / Cutoff *= 0.75",false);
 click("recipePREVIEW");click("recipeAPPLY");
 check(s.preview(*p,v2+"Part 1 / Cutoff = 750 Hz")=="No changes needed.","v2 editor apply");
 click("recipeUNDO");
 check(memorylab::patch::encode(*p)==stale,"v2 editor undo");
 auto* slider=dynamic_cast<juce::Slider*>(find(*editor,"recipeStrength"));
 auto* relativeButton=find(*editor,"recipeCOPYRELATIVE");
 check(slider&&!slider->isEnabled()&&relativeButton&&relativeButton->isEnabled(),"strength and relative copy controls");
 click("recipeCAPTURE");
 check(copyChanges(*p,write,true)==0,"empty relative export");
 set(*p,"cutoff",500);set(*p,"part2__ampAttack",92);set(*p,"part3__stereoSpread",.15f);
 set(*p,"part4__filterFamily",2);
 check(copyChanges(*p,write,true)==4&&clipboard==v2+"Part 1 / Cutoff *= 0.5\nPart 2 / Amp / Attack += 80 ms\nPart 3 / Stereo spread += 15 pp\nPart 4 / Filter family = BP4","relative changes syntax");
 const auto fullPatch=memorylab::patch::encode(*p);
 check(memorylab::patch::apply(*p,stale).wasOk(),"restore strength start");
 input->setText(clipboard,false);click("recipePREVIEW");
 check(!slider->isEnabled()&&memorylab::patch::encode(*p)==stale,"strength changed preview");
 click("recipeAPPLY");
 check(slider->isEnabled()&&slider->getValue()==100&&memorylab::patch::encode(*p)==fullPatch,"relative replay");
 for(int n=0;n<4;++n){
  slider->setValue(49,juce::sendNotificationSync);
  check(p->state.getRawParameterValue("part4__filterFamily")->load()==0,"early choice");
  slider->setValue(50,juce::sendNotificationSync);
  check(s.preview(*p,v2+"Part 1 / Cutoff = 707 Hz\nPart 2 / Amp / Attack = 52 ms\nPart 4 / Filter family = BP4")=="No changes needed.","half strength");
  slider->setValue(0,juce::sendNotificationSync);
  check(memorylab::patch::encode(*p)==stale,"strength zero drift");
  slider->setValue(100,juce::sendNotificationSync);
  check(memorylab::patch::encode(*p)==fullPatch,"strength full drift");
 }
 slider->setValue(33,juce::sendNotificationSync);
 click("recipeUNDO");
 check(!slider->isEnabled()&&memorylab::patch::encode(*p)==stale,"partial undo");
 set(*p,"cutoff",2000);
 click("recipePREVIEW");click("recipeAPPLY");
 check(p->state.getRawParameterValue("cutoff")->load()==1000,"relative transfer to another sound");
 set(*p,"part4__filterFamily",1);
 const auto external=memorylab::patch::encode(*p);
 slider->setValue(10,juce::sendNotificationSync);
 check(!slider->isEnabled()&&memorylab::patch::encode(*p)==external,"stale slider wrote other parts");
 // Include negative deltas, choices, and both cutoff boundaries.
 check(memorylab::patch::apply(*p,original).wasOk()&&capture(*p),"full range baseline");
 for(int part=0;part<4;++part)for(const auto& field:fields()){
  auto* q=p->state.getParameter(MemoryLabProcessor::partId(part,field.id));
  q->setValueNotifyingHost(part%2?1.f:0.f);
 }
 juce::StringArray goal,actual;
 check(snapshot(*p,goal)&&copyChanges(*p,write,true)>0,"full range copy");
 check(memorylab::patch::apply(*p,original).wasOk(),"full range reset");
 auto error=s.preview(*p,clipboard);
 check(error.isEmpty(),error.toRawUTF8());
 check(s.commit()&&snapshot(*p,actual)&&goal==actual,"full range replay");
 for(int pct:{73,12,0,100,50})check(s.strength(pct),"full range strength");
 check(s.commit(true)&&memorylab::patch::encode(*p)==original,"full range undo");
 std::cout<<"Recipe checks passed\n";
}
