from pathlib import Path
import re,subprocess,array,json,hashlib
import argparse
p0=argparse.ArgumentParser();p0.add_argument('--wav-root',type=Path,required=True);args=p0.parse_args()
r=Path(__file__).resolve().parents[2];p=r/'source/audio119/pcm121.h';s=p.read_text();backup=r/'maintenance/update124/originals/pcm121.h';backup.parent.mkdir(parents=True,exist_ok=True);backup.write_text(s)
clips={int(m.group(1)):array.array('h',map(int,re.findall(r'-?\d+',m.group(3))))for m in re.finditer(r'static const short audioSource121_(\d+)\[(\d+)\]=\{(.*?)\};',s,re.S)}
replace={3:'critical101',4:'critical101',5:'critical101',11:'dodge77',12:'learn',13:'boss83',14:'critical_magic107',15:'deny'};rows=[]
for i,name in replace.items():
 src=args.wav_root/(name+'.wav');raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(src),'-ac','1','-ar','22050','-f','s16le','pipe:1']);a=array.array('h');a.frombytes(raw);assert 0<len(a)<=110250;clips[i]=a;rows.append(dict(id=i,user_file=src.name,wav_sha256=hashlib.sha256(src.read_bytes()).hexdigest(),samples=len(a),pcm_sha256=hashlib.sha256(raw).hexdigest()))
lines=['/* PCM124: user supplied sounds; unchanged cues retained from121. */','#ifndef BTW_AUDIO_PCM121_H','#define BTW_AUDIO_PCM121_H','#define AUDIO_CLIPS121 16']
for i in range(16):
 a=clips[i];lines.append(f'static const short audioSource121_{i}[{len(a)}]={{');lines.extend(','.join(map(str,a[j:j+20]))+','for j in range(0,len(a),20));lines.extend(['};',f'static short audioCache121_{i}[{len(a)}];'])
lines.append('static AudioClip119 audioClips119[AUDIO_CLIPS121]={');lines.extend('{audioSource121_%d,audioCache121_%d,%du,0},'%(i,i,len(clips[i]))for i in range(16));lines.extend(['};','#endif','']);p.write_text('\n'.join(lines))
(r/'source/audio119/USER_AUDIO124.json').write_text(json.dumps(dict(clips=rows,total_pcm_bytes=sum(len(a)*2 for a in clips.values()),voices=8,maximum_clip_seconds=5,unused_supplied=['mage.wav: no identified existing cue; not attached arbitrarily to unrelated actions']),indent=2)+'\n')
