"""Generate an isolated exact-input cache candidate; never edit production DSP."""
from pathlib import Path
import hashlib

root = Path(__file__).resolve().parent.parent
out = root / 'outputs/filter-cache-study'
out.mkdir(parents=True, exist_ok=True)
source = (root / 'native/modern-filter.hpp').read_text()
candidate = source.replace('ModernFilter', 'CachedModernFilter')

def replace_once(old, new):
    global candidate
    assert candidate.count(old) == 1, old
    candidate = candidate.replace(old, new)

replace_once(' double onePoleState=0;', ''' double onePoleState=0;
 bool cached=false;
 double lastSr=0,lastCutoff=0,lastQ=0,lastBandwidth=0,lastExtended=0;
 double center=0,spread=0,lowerG=0,upperG=0,rootQ=0,lowQ=0;
 void prepareCoefficients(double sr,double cutoff,double q,double bandwidth,double extended){
  const bool frequencyChanged=!cached||sr!=lastSr||cutoff!=lastCutoff;
  const bool bandwidthChanged=!cached||bandwidth!=lastBandwidth;
  const bool qChanged=!cached||q!=lastQ;
  if(frequencyChanged)center=g(sr,cutoff);
  if(bandwidthChanged)spread=std::exp2(bandwidth*.5);
  if(frequencyChanged||bandwidthChanged){lowerG=g(sr,cutoff/spread);upperG=g(sr,cutoff*spread);}
  if(qChanged)rootQ=std::sqrt(q);
  if(qChanged||bandwidthChanged||!cached||extended!=lastExtended)lowQ=lowPassQ(q,bandwidth,extended);
  cached=true;lastSr=sr;lastCutoff=cutoff;lastQ=q;lastBandwidth=bandwidth;lastExtended=extended;
 }''')
replace_once('  const double center=g(sr,cutoff),spread=std::exp2(bandwidth*.5);',
             '  prepareCoefficients(sr,cutoff,q,bandwidth,extended);')
replace_once('low.tick(x,center,lowPassQ(q,bandwidth,extended))', 'low.tick(x,center,lowQ)')
replace_once('bandHigh.tick(x,g(sr,cutoff/spread),std::sqrt(q))', 'bandHigh.tick(x,lowerG,rootQ)')
replace_once('bandLow.tick(lower,g(sr,cutoff*spread),std::sqrt(q))', 'bandLow.tick(lower,upperG,rootQ)')
(out / 'cached-modern.hpp').write_text(candidate)
(out / 'source-sha256.txt').write_text(hashlib.sha256(source.encode()).hexdigest()+'\n')
print(out)
