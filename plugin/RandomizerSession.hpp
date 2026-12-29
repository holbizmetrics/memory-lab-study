#pragma once
#include <array>
#include <vector>
#include <juce_core/juce_core.h>
namespace memorylab {
// Message thread only. Keep the starting patch pinned and give edits their
// own budget so browsing and tweaking cannot evict a single roll.
struct DiceHistory {
 enum class Kind { start, roll, edit };
 struct Entry { Kind kind; int number; juce::String patch,title; };
 static constexpr int limit=32;
 std::vector<Entry> entries;
 int cursor=0,rolls=0,edits=0;

 int last()const{return int(entries.size())-1;}
 juce::String label()const{
  if(entries.empty())return "NO ROLLS";
  const auto& e=entries[std::size_t(cursor)];
  if(e.kind==Kind::start)return "START";
  return juce::String(e.kind==Kind::roll?"ROLL ":"EDIT ")+juce::String(e.number);
 }
 void append(Kind kind,const juce::String& text,const juce::String& title){
  const int number=kind==Kind::roll?++rolls:++edits;
  entries.push_back({kind,number,text,title});
  if(number<=limit)return;
  // On recall the destination may itself be the oldest edit.
  for(int i=1;i<last();++i){
   if(entries[std::size_t(i)].kind!=kind || (i==cursor && kind==Kind::edit))continue;
   entries.erase(entries.begin()+i);
   if(i<cursor)--cursor;
   break;
  }
 }
 const juce::String& title()const{return entries[std::size_t(cursor)].title;}
 void preserve(const juce::String& text,const juce::String& name){
  if(entries.empty())entries.push_back({Kind::start,0,text,name});
  else if(entries[std::size_t(cursor)].patch!=text)append(Kind::edit,text,name);
 }
 void record(const juce::String& before,const juce::String& after,const juce::String& name,bool arp=false){
  preserve(before,name);
  append(Kind::roll,after,(arp?"ARP Roll ":"Dice Roll ")+juce::String(rolls+1));
  cursor=last();
 }
 void followUndo(const juce::String& before,const juce::String& name){
  for(int i=last()-1;i>=0;--i){
   if(entries[std::size_t(i)].patch==before){cursor=i;return;}
  }
  // Rolling from the oldest retained roll may have just evicted it.
  append(Kind::edit,before,name);
  cursor=last();
 }
};

// Per-instance UI session state: not a sound parameter or saved project setting.
struct RandomizerSession {
 enum ArpLock { order,rhythm,gate,velocity,octaves,division,arpLockCount };
 bool arpPage=false;
 std::array<bool,arpLockCount> arpLocked{};
 std::array<bool,4> locked{};
 std::array<bool,4> selectedParts{};
 bool multiPart=false;
 bool bypassDrives=false;
 juce::String beforeRoll,afterRoll,beforeTitle;
 DiceHistory history;
};
}
