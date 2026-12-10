#include <assert.h>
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
