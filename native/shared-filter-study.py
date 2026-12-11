"""Generate a separate native engine with one center tangent per voice/sample."""
from pathlib import Path
root = Path(__file__).resolve().parent
out = root.parent / "outputs/shared-filter"
out.mkdir(parents=True, exist_ok=True)
for name in ("part-synth", "part-allocator", "motion-lane", "filter-family", "modern-filter", "voice"):
    file = name + ".hpp"
    source = (root / file).read_text().replace("namespace memorylab", "namespace shared")
    def edit(a, b):
        global source
        if source.count(a) != 1:
            raise ValueError(a)
        source = source.replace(a, b)
    if name == "voice":
        edit("const double g=std::tan(pi*cutoff/sr),k=1/q;", "const double g=cutoff,k=1/q;")
        edit("double output=v.filter.tick(x,sr,cutoff,", """const double centerG=std::tan(pi*cutoff/sr);
  double output=v.filter.tick(x,sr,centerG,""")
        edit("v.extendedFilter.tickAll(x,sr,cutoff,", "v.extendedFilter.tickAll(x,sr,centerG,")
        edit("const double swept=v.modernFilter.tick(", "const double swept=ModernFilter::blend(v.modernFilter.tickAll(")
        edit("current.modernBandwidth,modernProfile,current.extendedLowPass);",
             "current.modernBandwidth,current.extendedLowPass,centerG),modernProfile);")
    elif name == "filter-family":
        edit("std::tan(3.14159265358979323846*cutoff/sr)", "cutoff")
    elif name == "modern-filter":
        edit("double bandwidth,double extended=0){\n  q=", "double bandwidth,double extended,double center){\n  q=")
        edit("center=g(sr,cutoff),spread=", "spread=")
        edit("tickAll(x,sr,cutoff,q,bandwidth,extended)", "tickAll(x,sr,cutoff,q,bandwidth,extended,g(sr,cutoff))")
    (out / file).write_text(source)
