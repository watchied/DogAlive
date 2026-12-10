from pathlib import Path
import subprocess
port=Path(__file__).resolve().parents[1];out=port/'audio-test';out.mkdir(exist_ok=True)
(out/'fatfs.h').write_text('''#pragma once
#include <stdint.h>
typedef unsigned UINT;typedef int FRESULT;typedef int FATFS;
typedef struct {int kind;unsigned pos;} FIL;
#define FR_OK 0
#define FA_READ 1
extern FATFS SDFatFS;extern char SDPath[4];
int f_mount(FATFS*,const char*,int);int f_open(FIL*,const char*,int);
int f_read(FIL*,void*,unsigned,UINT*);int f_lseek(FIL*,unsigned);int f_close(FIL*);
''')
(out/'i2s.h').write_text('''#pragma once
#include <stdint.h>
typedef struct {unsigned remaining;} DMA;
typedef struct {DMA*hdmatx;} I2S_HandleTypeDef;
typedef int HAL_StatusTypeDef;
#define HAL_OK 0
extern I2S_HandleTypeDef hi2s2;
#define __HAL_DMA_GET_COUNTER(p) ((p)->remaining)
static inline unsigned __get_PRIMASK(void){return 0;}
static inline void __disable_irq(void){}
static inline void __set_PRIMASK(unsigned x){(void)x;}
uint32_t HAL_GetTick(void);
int HAL_I2S_Transmit_DMA(I2S_HandleTypeDef*,uint16_t*,unsigned);
''')
(out/'test.c').write_text('''#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "fatfs.h"
#include "i2s.h"
FATFS SDFatFS;char SDPath[4]="0:";static DMA dma;I2S_HandleTypeDef hi2s2={&dma};
static uint32_t tick=100;static int16_t *output;static int missing;
uint32_t HAL_GetTick(void){return tick;}
int HAL_I2S_Transmit_DMA(I2S_HandleTypeDef*h,uint16_t*p,unsigned n){assert(n==8192);output=(int16_t*)p;h->hdmatx->remaining=n;return 0;}
int f_mount(FATFS*f,const char*p,int n){return missing?3:0;}
int f_open(FIL*f,const char*p,int mode){f->kind=strstr(p,"SFX")?1:0;f->pos=0;return 0;}
int f_read(FIL*f,void*p,unsigned n,UINT*got){
 if(f->kind&&f->pos>=4096){*got=0;return 0;}
 int16_t *v=p;for(unsigned i=0;i<n/2;i++)v[i]=f->kind?12000:20000;
 f->pos+=n;*got=n;return 0;
}
int f_lseek(FIL*f,unsigned n){f->pos=n;return 0;}int f_close(FIL*f){return 0;}
#include "audio_mixer.c"
static void half0(void){dma.remaining=3500;HAL_I2S_TxHalfCpltCallback(&hi2s2);DA_AudioPump();}
int main(void){
 assert(DA_AudioInit());for(int i=0;i<8192;i++)assert(output[i]==0);
 DA_AudioSelect(1,false);half0();assert(output[0]==10000&&output[1]==10000);
 DA_SfxPlay(0);half0();assert(output[0]==16000&&output[1]==16000);
 tick+=100;DA_SfxPlay(1);DA_SfxPlay(2);half0();assert(output[0]==16000);
 half0();assert(output[0]==10000); // all one-shot files reached EOF
 DA_AudioSelect(1,true);half0();assert(output[0]==0);
 DA_AudioSelect(1,false);unsigned before=dogalive_audio_underruns;
 dma.remaining=7000;HAL_I2S_TxHalfCpltCallback(&hi2s2);DA_AudioPump();
 assert(dogalive_audio_underruns==before+1&&output[0]==0); // do not overwrite active DMA half
 for(int i=0;i<4096;i++){output[i]=1234;output[4096+i]=5678;}
 dma.remaining=3500;HAL_I2S_TxHalfCpltCallback(&hi2s2);
 for(int i=0;i<4096;i++){assert(output[i]==0);assert(output[4096+i]==5678);}
 dma.remaining=7000;HAL_I2S_TxCpltCallback(&hi2s2);
 for(int i=0;i<8192;i++)assert(output[i]==0);
 // With no foreground refill for a full cycle, no old sound is replayed.
 puts("PASS: music, mixing, clipping, EOF, pause, DMA ownership and no stale replay");
}
''')
exe=out/'test.exe'
subprocess.run(['C:/mingw64/bin/gcc.exe','-std=c11','-Wall','-Wextra','-Wno-unused-parameter','-I'+str(out),'-I'+str(port),str(out/'test.c'),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
