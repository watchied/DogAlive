#include "audio.h"
#include "sfx_ids.h"
#include "fatfs.h"
#include "i2s.h"
#include <string.h>
#include <stdio.h>
#define HALF 4096
#define VOICES 1
#define MUSIC_GAIN_PERCENT 50
#define SFX_GAIN_PERCENT 50
/* Temporary performance isolation: no audio DMA or SD audio reads. */
#define DA_AUDIO_DISABLED 0
/* Explicit SRAM section: DMA cannot read the Cortex-M7 DTCM bank. */
static int16_t dma_buffer[HALF*2] __attribute__((section(".dma_audio"),aligned(32)));
static int16_t mix[HALF],mono[HALF/2];
static FIL music;
static struct {FIL file;bool open;int cue;} voices[VOICES];
static bool started,mounted,opened,paused;
static int selected;
static uint32_t retryAt,musicRetryAt,age[VOICES],lastCue[DA_SFX_COUNT];
static unsigned queue[8],head,tail;
static volatile unsigned refill;
volatile unsigned dogalive_audio_underruns;
volatile int dogalive_audio_error,dogalive_sfx_error;
volatile uint32_t dogalive_sfx_played,dogalive_audio_hal_error;
static bool mount_card(void){
 if(mounted)return true;
 if((int32_t)(HAL_GetTick()-retryAt)<0)return false;
 FRESULT r=f_mount(&SDFatFS,SDPath,1);dogalive_audio_error=r;
 mounted=r==FR_OK;retryAt=HAL_GetTick()+2000;return mounted;
}
bool DA_AudioInit(void){
 if(DA_AUDIO_DISABLED)return true;
 if(started)return true;
 memset(dma_buffer,0,sizeof dma_buffer);refill=0;
 HAL_StatusTypeDef r=HAL_I2S_Transmit_DMA(&hi2s2,(uint16_t*)dma_buffer,HALF*2);
 dogalive_audio_hal_error=r;started=r==HAL_OK;return started;
}
void DA_SfxPlay(unsigned cue){
 if(DA_AUDIO_DISABLED)return;
 if(cue>=DA_SFX_COUNT)return;
 uint32_t now=HAL_GetTick();if(lastCue[cue]&&now-lastCue[cue]<70)return;
 lastCue[cue]=now;unsigned next=(head+1)%8;if(next==tail)tail=(tail+1)%8;
 queue[head]=cue;head=next;
}
static void open_pending(void){
 if(!mount_card()){tail=head;return;}
 if(selected&&!opened&&(int32_t)(HAL_GetTick()-musicRetryAt)>=0){FRESULT r=f_open(&music,selected==1?"0:/DOGALIVE/BOSS.PCM":"0:/DOGALIVE/ENDING.PCM",FA_READ);dogalive_audio_error=r;opened=r==FR_OK;musicRetryAt=HAL_GetTick()+2000;}
 while(tail!=head){unsigned cue=queue[tail];tail=(tail+1)%8;unsigned slot=0;
  for(unsigned i=0;i<VOICES;i++){if(!voices[i].open){slot=i;break;}if(age[i]<age[slot])slot=i;}
  if(voices[slot].open)f_close(&voices[slot].file);
  char name[40];snprintf(name,sizeof name,"0:/DOGALIVE/SFX/%03u.PCM",cue);
  FRESULT r=f_open(&voices[slot].file,name,FA_READ);dogalive_sfx_error=r;
  voices[slot].open=r==FR_OK;voices[slot].cue=cue;age[slot]=HAL_GetTick();if(r==FR_OK)dogalive_sfx_played++;
 }
}
static int16_t saturate(int value){return value>32767?32767:value< -32768?-32768:value;}
volatile uint32_t audio_fill_ms, audio_fill_max_ms;
static void fill_half(unsigned half){
 unsigned beforeRemaining=__HAL_DMA_GET_COUNTER(hi2s2.hdmatx);
 if((beforeRemaining>HALF?0u:1u)==half || (beforeRemaining%HALF)<512){dogalive_audio_underruns++;return;}
 uint32_t fillStart=HAL_GetTick();
 memset(mix,0,sizeof mix);UINT got=0;
 if(opened&&!paused){
  FRESULT r=f_read(&music,mix,sizeof mix,&got);dogalive_audio_error=r;
  if(r!=FR_OK){f_close(&music);opened=false;}
  else if(got<sizeof mix){UINT more=0;if(f_lseek(&music,0)==FR_OK)f_read(&music,(uint8_t*)mix+got,sizeof mix-got,&more);}
 }
 for(unsigned i=0;i<HALF;i++)mix[i]=(int32_t)mix[i]*MUSIC_GAIN_PERCENT/100;
 for(unsigned v=0;v<VOICES;v++)if(voices[v].open){
  UINT bytes=0;FRESULT r=f_read(&voices[v].file,mono,sizeof mono,&bytes);dogalive_sfx_error=r;
  if(r==FR_OK)for(unsigned i=0;i<bytes/2;i++){mix[i*2]=saturate((int)mix[i*2]+(int32_t)mono[i]*SFX_GAIN_PERCENT/100);mix[i*2+1]=saturate((int)mix[i*2+1]+(int32_t)mono[i]*SFX_GAIN_PERCENT/100);}
  if(r!=FR_OK||bytes<sizeof mono){f_close(&voices[v].file);voices[v].open=false;}
 }
 audio_fill_ms=HAL_GetTick()-fillStart;
 if(audio_fill_ms>audio_fill_max_ms)audio_fill_max_ms=audio_fill_ms;
 unsigned remaining=__HAL_DMA_GET_COUNTER(hi2s2.hdmatx);
 unsigned active=remaining>HALF?0:1;
 if(active==half||(remaining%HALF)<512){dogalive_audio_underruns++;return;}
 memcpy(dma_buffer+half*HALF,mix,sizeof mix);
}
void DA_AudioSelect(int track,bool pause){
 if(DA_AUDIO_DISABLED)return;
 if(track!=selected){if(opened)f_close(&music);opened=false;selected=track;musicRetryAt=0;}
 paused=pause;DA_AudioPump();
}
void DA_AudioPump(void){
 if(DA_AUDIO_DISABLED)return;
 static bool busy;if(busy||!started)return;busy=true;
 if(head!=tail||(selected&&!opened))open_pending();
 for(unsigned half=0;half<2;half++){
  uint32_t mask=__get_PRIMASK();__disable_irq();bool need=(refill&(1u<<half))!=0;refill&=~(1u<<half);__set_PRIMASK(mask);
  if(need)fill_half(half);
 }
 busy=false;
}
static void complete(unsigned half){
 /* DMA has moved to the other half. Clear consumed samples immediately:
  * if foreground SD reads/rendering run late, output silence, not a replay.
  * No filesystem access or mixing is performed in this interrupt. */
 memset(dma_buffer+half*HALF,0,HALF*sizeof(int16_t));
 if(refill&(1u<<half))dogalive_audio_underruns++;
 refill|=1u<<half;
}
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef*h){if(h==&hi2s2)complete(0);}
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef*h){if(h==&hi2s2)complete(1);}

