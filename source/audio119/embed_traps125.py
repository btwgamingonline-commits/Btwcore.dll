"""Replace legacy trigger clips with the user's PCM, keep placement 1/2."""
from pathlib import Path
import argparse,array,hashlib,json,re,subprocess
p=argparse.ArgumentParser();p.add_argument('wav_root',type=Path);a=p.parse_args()
root=Path(__file__).resolve().parent
file=root/'pcm121.h'
clips={int(m[1]):array.array('h',map(int,re.findall(r'-?\d+',m[2]))) for m in re.finditer(r'static const short audioSource121_(\d+)\[\d+\]=\{(.*?)\};',file.read_text(),re.S)}
replace={8:'trap_phys.wav',9:'trapfire (1).wav',10:'trapPoison.wav',16:'trapfire (2).wav',17:'trapfire (3).wav',18:'trapfire (4).wav',19:'trapPoison (2).wav'}
rows=[]
for i,name in replace.items():
 src=a.wav_root/name
 pcm=subprocess.check_output(['ffmpeg','-v','error','-i',str(src),'-ac','1','-ar','22050','-f','s16le','pipe:1'])
 clip=array.array('h');clip.frombytes(pcm);assert 0<len(clip)<=110250
 clips[i]=clip;rows.append(dict(id=i,source=name,source_sha256=hashlib.sha256(src.read_bytes()).hexdigest(),pcm_sha256=hashlib.sha256(pcm).hexdigest(),samples=len(clip)))
lines=['/* RC125: embedded mono 22050 Hz PCM; preserves existing non-trigger cues. */','#ifndef BTW_AUDIO_PCM121_H','#define BTW_AUDIO_PCM121_H',f'#define AUDIO_CLIPS121 {len(clips)}']
for i in range(len(clips)):
 c=clips[i];lines.append(f'static const short audioSource121_{i}[{len(c)}]={{')
 lines.extend(','.join(map(str,c[j:j+20]))+',' for j in range(0,len(c),20))
 lines.extend(['};',f'static short audioCache121_{i}[{len(c)}];'])
lines.append('static AudioClip119 audioClips119[AUDIO_CLIPS121]={')
lines.extend(f'{{audioSource121_{i},audioCache121_{i},{len(clips[i])}u,0}},' for i in range(len(clips)))
lines.extend(['};','#endif',''])
file.write_text('\n'.join(lines))
(root/'TRAP_AUDIO125.json').write_text(json.dumps(rows,indent=2)+'\n')

manifest=root/'PCM121_MANIFEST.json'
meta=json.loads(manifest.read_text())
prev={r['id']:r for r in meta['clips']}
incoming={r['id']:r for r in rows}
for i,c in clips.items():
 if i in incoming:
  r=incoming[i]
  prev[i]=dict(id=i,name='trap_trigger_'+str(i),source=r['source'],samples=len(c),bytes=2*len(c),rate=22050,channels=1,duration_seconds=len(c)/22050,wav_sha256=r['source_sha256'],pcm_sha256=r['pcm_sha256'])
meta.update(version=125,embedded_clips=len(clips),header_sha256=hashlib.sha256(file.read_bytes()).hexdigest(),clips=[prev[i] for i in sorted(prev)],source_and_cache_bytes=4*sum(len(c) for c in clips.values()),driver_fallback_bss_bytes=8*110250*2)
manifest.write_text(json.dumps(meta,indent=2)+'\n')
