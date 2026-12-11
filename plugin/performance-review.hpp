#pragma once
// Offline processor timings. No device, host scheduling or xrun guarantee.
inline void performanceReview(){
 using namespace memorylab;
 struct Clock:juce::AudioPlayHead{
  double ppq=0;
  juce::Optional<PositionInfo>getPosition()const override{
   PositionInfo p;p.setBpm(137.3);p.setPpqPosition(ppq);p.setIsPlaying(true);return p;
  }
 } host;
 std::cout<<"repeat,sample_rate,block,disabled_parts,voices,median_us,p95_us,max_us,median_budget_percent,peak\n";
 for(int repeat=0;repeat<3;++repeat)
 for(double sr:{48000.,96000.})
 for(int block:{64,128,512})
 for(int mask: (repeat%2 ? std::vector<int>{10,0}:std::vector<int>{0,10})){
  auto p=std::make_unique<MemoryLabProcessor>();
  integrationSetup(*p,0);p->disabledParts=mask;p->setPlayHead(&host);
  for(int part=0;part<4;++part){
   MotionLane lane;lane.enabled=true;lane.points={-63,-32,0,32,63,32,0,-32};
   lane.destination=MotionDestination::cutoff;p->setMotionLane(part,lane);
  }
  p->prepareToPlay(sr,block);
  juce::AudioBuffer<float>a(2,block);juce::MidiBuffer midi;midi.ensureSize(4096);
  for(int ch=1;ch<=4;++ch)for(int n:{48+ch*5,52+ch*5})
   midi.addEvent(juce::MidiMessage::noteOn(ch,n,(juce::uint8)100),0);
  double peak=0;std::vector<double> times;times.reserve(4096);
  const int warm=int(sr*.25)/block, measured=int(sr)/block;
  for(int b=0;b<warm+measured;++b){
   host.ppq=b*block*137.3/(60*sr);
   const auto start=juce::Time::getHighResolutionTicks();
   p->processBlock(a,midi);
   const auto end=juce::Time::getHighResolutionTicks();midi.clear();
   if(b>=warm)times.push_back(1.e6*double(end-start)/double(juce::Time::getHighResolutionTicksPerSecond()));
   for(int ch=0;ch<2;++ch)for(int i=0;i<block;++i){
    double x=a.getSample(ch,i);check(std::isfinite(x),"performance nonfinite audio");peak=std::max(peak,std::abs(x));
   }
  }
  check(p->voiceCount.load()==8,"performance fixture must use eight voices");
  check(peak>1.e-6,"performance fixture silent");
  std::sort(times.begin(),times.end());const double median=times[times.size()/2];
  std::cout<<repeat<<','<<sr<<','<<block<<','<<mask<<','<<p->voiceCount.load()<<','<<median<<','
   <<times[std::size_t((times.size()-1)*.95)]<<','<<times.back()<<','<<median/(block*1.e6/sr)*100<<','<<peak<<'\n';
  p->releaseResources();p->setPlayHead(nullptr);
 }
}
