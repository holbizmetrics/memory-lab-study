"""Offline cutoff study. Arguments: saved .mlpatch path, optional smoke exe."""
import hashlib,json,subprocess,sys,wave
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
patch=Path(sys.argv[1]).resolve(strict=True)
exe=Path(sys.argv[2]) if len(sys.argv)>2 else root/'outputs/plugin-build/MemoryLabSmoke_artefacts/Release/MemoryLabSmoke.exe'
out=root/'outputs'/datetime.now().strftime('cutoff-%Y%m%d-%H%M%S-%f')
out.mkdir()
print(out,flush=True)
digest=hashlib.sha256(patch.read_bytes()).hexdigest()

def run(args):
    sr,block,mode=args
    name=f'{sr}-{block}-{mode}'
    raw=out/(name+'.f32')
    subprocess.run([str(exe),'--cutoff-render',str(patch),str(raw),str(sr),str(block),mode],check=True)
    x=np.fromfile(raw,'<f4').astype(float)
    if x.size!=6*sr or not np.isfinite(x).all() or np.std(x)<1e-8:
        raise RuntimeError('Bad render '+name)
    peak=float(np.max(abs(x)))
    row=dict(name=name,peak_dbfs=float(20*np.log10(peak)),over=int(np.sum(abs(x)>=1)),
             peak_time_s=float(np.argmax(abs(x))/sr),max_step=float(np.max(abs(np.diff(x)))))
    if mode=='control':
        energy=abs(np.fft.rfft(x[-sr:]))**2
        energy[0]=0
        total=energy.sum()
        energy[::440]=0
        row['off_harmonic_db']=float(10*np.log10(max(1e-30,energy.sum()/total)))
    print(row,flush=True)
    return row

def listen(row,gain):
    sr=48000
    if row['name'].startswith('48000-64-') and not row['name'].endswith('control'):
        mode=row['name'].split('-')[-1]
        x=np.fromfile(out/(row['name']+'.f32'),'<f4').astype(float)
        fade=np.linspace(0,1,sr//100)
        x[:len(fade)]*=fade
        x[-len(fade):]*=fade[::-1]
        with wave.open(str(out/(mode+'.wav')),'wb') as f:
            f.setparams((1,2,sr,0,'NONE','NONE'))
            f.writeframes(np.round(x*gain*32767).astype('<i2').tobytes())
        row['listening_gain']=gain

cases=[(sr,64,m) for sr in (48000,44100,96000) for m in ('saved','knob','triangle','control')]
cases += [(48000,64,m) for m in ('lowQ','sine','noFilterLfo','triangleD')]
cases += [(48000,1024,m) for m in ('knob','triangle')]
with ThreadPoolExecutor(3) as pool:
    results=list(pool.map(run,cases))
if digest!=hashlib.sha256(patch.read_bytes()).hexdigest():
    raise RuntimeError('Patch changed during run')
gain=.5/10**(max(row['peak_dbfs'] for row in results)/20)
for row in results:
    listen(row,gain)
delta={}
for mode in ('triangle','knob'):
    a,b=[np.fromfile(out/f'48000-{block}-{mode}.f32','<f4') for block in (64,1024)]
    delta[mode]=float(np.max(abs(a-b)))
print('Max difference between block sizes',delta)
report=dict(patch_sha256=digest,exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
            block_max_difference=delta,cases=results)
(out/'report.json').write_text(json.dumps(report,indent=2))
if delta['triangle']!=0:
    raise RuntimeError('Triangle depends on block size')
