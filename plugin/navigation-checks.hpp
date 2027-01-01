#pragma once
#include "PatchNavigation.hpp"

// Optional read-only pass over a real audition folder. Exercise the editor
// callbacks as a user would, including the transition from last to first.
void checkNavigationFolder(const juce::File& folder){
 using namespace memorylab;
 auto files=folder.findChildFiles(juce::File::findFiles,false,"*.mlpatch");
 check(files.size()>=2,"choose a folder with at least two patches");
 auto p=std::make_unique<MemoryLabProcessor>();
 auto probe=std::make_unique<MemoryLabProcessor>();
 for(const auto& file:files)if(patch::load(*p,file).wasOk())break;
 check(patch::canBrowse(*p),"no valid starting patch");
 const auto first=p->navigation.current;
 int rejected=0;
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto* next=dynamic_cast<juce::Button*>(find(*editor,"nextPatch"));
 check(next&&next->isEnabled(),"missing Next");
 std::set<juce::String> visited;
 std::vector<double> times;
 for(int i=0;i<files.size();++i){
  const auto previous=p->navigation.current;
  const auto start=juce::Time::getMillisecondCounterHiRes();
  next->onClick();
  times.push_back(juce::Time::getMillisecondCounterHiRes()-start);
  auto visitedFile=p->navigation.current;
  if(p->navigation.failedDirection==1){
   visitedFile=p->navigation.failedFile;
   check(previous==p->navigation.current&&patch::applyFile(*probe,visitedFile).failed(),"valid file unexpectedly skipped");
   ++rejected;
   std::cout<<"Rejected "<<visitedFile.getFileName()<<std::endl;
  }
  check(visited.insert(visitedFile.getFileName()).second,"repeated before end of folder");
  check(p->patchTitle()==p->navigation.current.getFileNameWithoutExtension(),"patch title mismatch");
 }
 check(p->navigation.current==first,"folder did not wrap");
 for(const auto& file:files)check(visited.count(file.getFileName())==1,"skipped patch");
 std::sort(times.begin(),times.end());
 std::cout<<"PASS "<<visited.size()<<" files, "<<rejected<<" rejected, median next click "<<times[times.size()/2]
          <<" ms, p95 "<<times[times.size()*95/100]<<" ms (before repaint)"<<std::endl;
}

void patchNavigationChecks(){
 using namespace memorylab;
 struct Fixture {
  juce::File dir=juce::File::createTempFile("_ml_navigation");
  Fixture(){check(!dir.exists()&&dir.createDirectory().wasOk(),"navigation folder");}
  ~Fixture(){dir.deleteRecursively();}
 } fixture;
 auto p=std::make_unique<MemoryLabProcessor>();
 auto& dir=fixture.dir;
 auto file=[&](const char* name){return dir.getChildFile(name);};
 const auto two=file("Sound 2.mlpatch"),ten=file("Sound 10.MLPATCH"),last=file("Sound 20.mlpatch");
 const auto bad=file("Sound 3.mlpatch");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto button=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&b->isVisible(),"missing navigation control");
  return b;
 };
 auto click=[&](const char* id){
  auto* b=button(id);check(b->isEnabled(),"control unexpectedly disabled");b->onClick();
 };
 auto title=[&]{
  auto* label=dynamic_cast<juce::Label*>(find(*editor,"patchName"));
  check(label&&label->getText()==p->patchTitle(),"stale display name");
  return label->getText();
 };
 auto drop=[&](const juce::File& source){
  auto* target=dynamic_cast<juce::FileDragAndDropTarget*>(button("loadPatch")->getParentComponent());
  check(target!=nullptr,"drop unavailable");
  target->filesDropped({source.getFullPathName()},10,10);
 };
 check(!button("nextPatch")->isEnabled()&&!button("previousPatch")->isEnabled()&&!button("undoPatch")->isEnabled(),"browsing without a file");
 auto source=std::make_unique<MemoryLabProcessor>();
 set(*source,"cutoff",320);
 check(patch::save(*source,two).wasOk(),"first fixture");
 check(file("Sound 3.fst").replaceWithText("ignore"),"FX fixture");
 check(file("nested").createDirectory().wasOk()&&patch::save(*source,file("nested/Sound 3.mlpatch")).wasOk(),"nested fixture");
 drop(two);
 check(title()=="Sound 2"&&p->navigation.current==two,"drop anchor");
 set(*p,"cutoff",431);
 const auto solo=patch::encode(*p);
 click("nextPatch");
 check(patch::encode(*p)==solo&&!button("undoPatch")->isEnabled(),"single-file folder reloaded");
 set(*source,"cutoff",1450);source->setSawBanks(0,2);
 check(patch::save(*source,ten).wasOk(),"ten fixture");
 const auto expected=patch::encode(*source);
 set(*source,"cutoff",2100);
 check(patch::save(*source,last).wasOk(),"last fixture");
 click("oscPage");click("sawPage");
 auto enabled=[&](const char* id){
  auto* c=find(*editor,id);check(c&&c->isVisible(),"lost saw page");return c->isEnabled();
 };
 check(!enabled("bank1Detune")&&!enabled("bank2Spacing")&&enabled("sawLevel"),"single saw hint");
 click("sawBank2");
 check(enabled("bank2Spacing")&&!enabled("bank1Balance"),"bank controls must enable independently");
 set(*p,"part3__bank1Detune",32);
 p->setPlaying(1,{true,true,false,Playing::Always,317});
 auto lane=p->motionLane(3);lane.enabled=true;lane.style={MotionShape::sawDown,57,true,false,true};
 p->setMotionLane(3,lane);
 p->disabledParts=4;
 const auto edited=patch::encode(*p);
 auto& h=p->randomizerSession.history;
 h.record(edited,expected,"test");
 const auto diceTitle=h.title();
 p->presetSession.beforeLoad="prior sound";
 click("nextPatch");
 check(title()=="Sound 10"&&patch::encode(*p)==expected,"natural order, extension or recall");
 check(enabled("bank1Detune")&&!enabled("bank2Spacing"),"bank hints after switch");
 check(h.title()==diceTitle&&h.entries.size()==2&&h.cursor==1&&p->presetSession.beforeLoad=="prior sound","interfered with Dice or Sounds");
 check(file("Sound 15.mlpatch").replaceWithText("<broken/>"),"invalid fixture");
 auto result=patch::navigate(*p,1);
 check(result.failed()&&result.getErrorMessage().contains("Sound 15.mlpatch"),"error must name bad patch");
 check(title()=="Sound 10"&&patch::encode(*p)==expected&&p->navigation.current==ten,"failed load was destructive");
 check(file("Sound 15.mlpatch").deleteFile()&&two.deleteFile(),"remove fixture files");
 editor.reset(p->createEditor());
 click("undoPatch");
 check(title()=="Sound 2"&&patch::encode(*p)==edited&&p->navigation.current==two,"undo must be independent of disk");
 check(!button("undoPatch")->isEnabled(),"one-step undo consumed");
 check(two.replaceWithText(solo),"restore first fixture");
 click("previousPatch");check(title()=="Sound 20","previous wrap");
 click("nextPatch");check(title()=="Sound 2","next wrap");
 check(bad.replaceWithText("broken"),"bad fixture");
 click("nextPatch");check(title()=="Sound 2"&&button("undoPatch")->isEnabled(),"bad neighbour discarded undo");
 click("nextPatch");check(title()=="Sound 10","next click should skip failed file");
 click("previousPatch");check(title()=="Sound 10","bad file on reverse");
 click("previousPatch");check(title()=="Sound 2","previous click should skip failed file");
 click("nextPatch");check(title()=="Sound 2","bad file should be retried after success");
 click("undoPatch");check(title()=="Sound 10","undo after failure");
 check(p->navigation.failedDirection==0,"undo kept failed file cursor");
 check(patch::load(*p,ten).wasOk()&&p->navigation.current==ten&&p->navigation.before.isEmpty(),"explicit load did not anchor");
 click("nextPatch");check(title()=="Sound 20","next after load");
 juce::MemoryBlock state;p->getStateInformation(state);
 auto xml=juce::AudioProcessor::getXmlFromBinary(state.getData(),int(state.getSize()));
 check(xml&&!xml->toString().contains(dir.getFileName()),"project leaked browse folder");
 p->setStateInformation(state.getData(),int(state.getSize()));
 check(!patch::canBrowse(*p)&&patch::navigate(*p,0).failed(),"restored project inherited browser state");
 check(patch::save(*p,two).wasOk()&&patch::canBrowse(*p)&&p->navigation.current==two&&p->navigation.before.isEmpty(),"save did not anchor");
 std::cout<<"Patch navigation, recovery, isolation and saw hints passed."<<std::endl;
}
