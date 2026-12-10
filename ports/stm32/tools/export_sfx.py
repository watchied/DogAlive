"""Export PC recordings and the original synthesized fallbacks as mono PCM."""
from pathlib import Path
import re,subprocess,sys,array,json
root=Path(__file__).resolve().parents[3];port=root/'ports/stm32'
sys.path.insert(0,str(Path(__file__).parent/'vendor'))
import miniaudio
s=(root/'src/audio/game_sfx.h').read_text()
enum=s[s.index('typedef enum {'):s.index('} SfxCue;')+9]
names=re.findall(r'\bSFX_[A-Z0-9_]+\b',enum);names=names[:-1]
work=port/'sfx-export';work.mkdir(exist_ok=True)
spec=s[s.index('typedef enum {',s.index('#define GAME_SFX_RATE')):s.index('typedef struct {\n    SDL_AudioDeviceID')]
func=s[s.index('static inline SfxSpec GameSfx_Spec'):s.index('static inline bool GameSfx_LoadRecording')]
code='''#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
typedef int16_t Sint16;
#define SDL_malloc malloc
#define GAME_SFX_RATE 44100
'''+enum+spec+'''
typedef struct {Sint16 *samples[SFX_COUNT];int bytes[SFX_COUNT];} GameSfx;
'''+func+'''
int main(void){GameSfx s={0};for(int i=0;i<SFX_COUNT;i++){
 if(!GameSfx_Make(&s,i))return 1;
 char path[32];sprintf(path,"%03d.raw",i);FILE*f=fopen(path,"wb");
 fwrite(s.samples[i],1,s.bytes[i],f);fclose(f);free(s.samples[i]);}return 0;}
'''
(work/'generate.c').write_text(code)
subprocess.run(['C:/mingw64/bin/gcc.exe','-O2',str(work/'generate.c'),'-lm','-o',str(work/'generate.exe')],check=True)
subprocess.run([str(work/'generate.exe')],cwd=work,check=True)
out=port/'sd-card/DOGALIVE/SFX';out.mkdir(parents=True,exist_ok=True)
paths=dict(re.findall(r'case (SFX_\w+): return "([^"]+)";',func))
manifest=[]
for i,name in enumerate(names+['SLASH_NORMAL','SLASH_CHARGED','SLASH_PARRY']):
 source=paths.get(name)
 if i>=len(names):source=['assets/sfx/d_minor_normal_slash.wav','assets/sfx/sword_slash.wav','assets/sfx/parry_clash.wav'][i-len(names)]
 if source:
  samples=miniaudio.decode_file(str(root/source),output_format=miniaudio.SampleFormat.SIGNED16,nchannels=1,sample_rate=43831).samples
 else:
  raw=array.array('h');raw.frombytes((work/f'{i:03}.raw').read_bytes())
  samples=array.array('h',(raw[min(len(raw)-1,int(j*44100/43831))] for j in range(int(len(raw)*43831/44100))))
 samples=array.array('h',(int(v*.5) for v in samples))
 (out/f'{i:03}.PCM').write_bytes(samples.tobytes())
 manifest.append({'id':i,'name':name,'source':source or 'original synthesized fallback','bytes':len(samples)*2})
(work/'manifest.json').write_text(json.dumps(manifest,indent=2))
(port/'sfx_ids.h').write_text(f'#pragma once\n#define DA_SLASH_NORMAL {len(names)}\n#define DA_SLASH_CHARGED {len(names)+1}\n#define DA_SLASH_PARRY {len(names)+2}\n#define DA_SFX_COUNT {len(names)+3}\n')
print('Exported',len(manifest),'PCM effects to',out)
