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
 std::cout<<"Recipe checks passed\n";
}
