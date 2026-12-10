/* Read-only SD/SDHC SPI driver. LCD and SD share SPI1; all I/O is foreground. */
#include "ff_gen_drv.h"
#include "spi.h"
#include "main.h"
#include <string.h>
static DSTATUS status=STA_NOINIT;
static int slow,blockAddressed;
static uint32_t savedBR;
volatile uint32_t dogalive_sd_error;
volatile uint32_t dogalive_sd_command, dogalive_sd_response;
volatile uint32_t dogalive_sd_stage, dogalive_sd_ready_byte;
volatile uint32_t dogalive_sd_cmd8_echo, dogalive_sd_ocr;
/* response 256 means timeout waiting for ready BEFORE sending the command.
 * response 255 means no R1 response after sending the command. */
static void delay_edge(void){for(volatile unsigned i=0;i<200;i++) __NOP();}
static uint8_t exchange(uint8_t value){
 uint8_t in=0;
 if(slow){for(int i=0;i<8;i++){
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,(value&0x80)?GPIO_PIN_SET:GPIO_PIN_RESET);value<<=1;
  delay_edge();HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,GPIO_PIN_SET);delay_edge();
  in=(in<<1)|(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_6)==GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,GPIO_PIN_RESET);
 }}else if(HAL_SPI_TransmitReceive(&hspi1,&value,&in,1,50)!=HAL_OK){dogalive_sd_error=1;return 0;}
 return in;
}
void DA_SD_GPIO_Init(void){
 __HAL_RCC_GPIOA_CLK_ENABLE();
 HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
 GPIO_InitTypeDef g={0};g.Pin=GPIO_PIN_4;g.Mode=GPIO_MODE_OUTPUT_PP;g.Speed=GPIO_SPEED_FREQ_HIGH;HAL_GPIO_Init(GPIOA,&g);
}
static void begin(void){
 HAL_GPIO_WritePin(CS_GPIO_Port,CS_Pin,GPIO_PIN_SET);
 savedBR=hspi1.Instance->CR1&SPI_CR1_BR;
 __HAL_SPI_DISABLE(&hspi1);MODIFY_REG(hspi1.Instance->CR1,SPI_CR1_BR,SPI_BAUDRATEPRESCALER_16);__HAL_SPI_ENABLE(&hspi1);
}
static void release(void){HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);exchange(255);}
static void end(void){release();__HAL_SPI_DISABLE(&hspi1);MODIFY_REG(hspi1.Instance->CR1,SPI_CR1_BR,savedBR);__HAL_SPI_ENABLE(&hspi1);}
static int ready(void){uint32_t t=HAL_GetTick();do{dogalive_sd_ready_byte=exchange(255);if(dogalive_sd_ready_byte==255)return 1;}while(HAL_GetTick()-t<300);return 0;}
static uint8_t command(uint8_t cmd,uint32_t arg){
 dogalive_sd_command=cmd;dogalive_sd_response=256;
 release();HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
 /* CMD0 enters SPI mode; do not require an SPI-ready response first. */
 if(cmd==0){dogalive_sd_ready_byte=exchange(255);}else if(!ready())return 255;
 dogalive_sd_response=255;
 exchange(0x40|cmd);exchange(arg>>24);exchange(arg>>16);exchange(arg>>8);exchange(arg);
 exchange(cmd==0?0x95:cmd==8?0x87:1);
 for(int i=0;i<10;i++){uint8_t r=exchange(255);if(!(r&0x80)){dogalive_sd_response=r;return r;}}return 255;
}
static DSTATUS initialize(BYTE lun){
 (void)lun;DA_SD_GPIO_Init();begin();status=STA_NOINIT;dogalive_sd_error=0;dogalive_sd_stage=1;dogalive_sd_cmd8_echo=0;dogalive_sd_ocr=0;
 /* Use GPIO clocks below 400 kHz: APB2/256 is still 421.875 kHz. */
 __HAL_SPI_DISABLE(&hspi1);slow=1;
 GPIO_InitTypeDef g={0};g.Pin=GPIO_PIN_5|GPIO_PIN_7;g.Mode=GPIO_MODE_OUTPUT_PP;g.Speed=GPIO_SPEED_FREQ_HIGH;HAL_GPIO_Init(GPIOA,&g);
 g.Pin=GPIO_PIN_6;g.Mode=GPIO_MODE_INPUT;g.Pull=GPIO_PULLUP;HAL_GPIO_Init(GPIOA,&g);
 HAL_GPIO_WritePin(GPIOA,GPIO_PIN_5,GPIO_PIN_RESET);HAL_Delay(10);
 for(int i=0;i<10;i++)exchange(255);
 uint32_t t=HAL_GetTick();uint8_t r;
 dogalive_sd_stage=2;
 do{r=command(0,0);}while(r!=1&&HAL_GetTick()-t<1000);
 if(r==1){
  dogalive_sd_stage=3;
  int v2=command(8,0x1AA)==1;uint8_t ocr[4]={0};
  if(v2)for(int i=0;i<4;i++)ocr[i]=exchange(255);
  dogalive_sd_cmd8_echo=((uint32_t)ocr[0]<<24)|((uint32_t)ocr[1]<<16)|((uint32_t)ocr[2]<<8)|ocr[3];
  if(!v2||(ocr[2]==1&&ocr[3]==0xAA)){
   dogalive_sd_stage=4;
   t=HAL_GetTick();do{r=command(55,0);if(r<=1)r=command(41,v2?0x40000000:0);else break;}while(r&&HAL_GetTick()-t<2000);
   if(r==0)dogalive_sd_stage=5;
   if(r==0&&command(58,0)==0){
    for(int i=0;i<4;i++)ocr[i]=exchange(255);
    dogalive_sd_ocr=((uint32_t)ocr[0]<<24)|((uint32_t)ocr[1]<<16)|((uint32_t)ocr[2]<<8)|ocr[3];
    dogalive_sd_stage=6;
    blockAddressed=v2&&(ocr[0]&0x40);
    if(blockAddressed||command(16,512)==0)status=0;
   }
  }
 }
 release();slow=0;
 g.Pin=GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;g.Mode=GPIO_MODE_AF_PP;g.Pull=GPIO_NOPULL;g.Speed=GPIO_SPEED_FREQ_VERY_HIGH;g.Alternate=GPIO_AF5_SPI1;HAL_GPIO_Init(GPIOA,&g);
 __HAL_SPI_ENABLE(&hspi1);end();if(status)dogalive_sd_error=2;else dogalive_sd_stage=7;return status;
}
static DSTATUS get_status(BYTE lun){(void)lun;return status;}
static int receive(uint8_t *p,unsigned n){
 uint32_t t=HAL_GetTick();uint8_t token;
 do{token=exchange(255);}while(token==255&&HAL_GetTick()-t<300);
 if(token!=0xFE)return 0;
 memset(p,255,n);
 if(HAL_SPI_TransmitReceive(&hspi1,p,p,n,100)!=HAL_OK)return 0;
 exchange(255);exchange(255);return 1;
}
static DRESULT read_blocks(BYTE lun,BYTE *p,DWORD sector,UINT count){
 (void)lun;if(status)return RES_NOTRDY;if(!count)return RES_PARERR;
 begin();DRESULT r=RES_OK;
 while(count--){if(command(17,blockAddressed?sector:sector*512)!=0||!receive(p,512)){r=RES_ERROR;dogalive_sd_error=3;break;}sector++;p+=512;}
 end();return r;
}
static DRESULT write_blocks(BYTE lun,const BYTE*p,DWORD sector,UINT count){(void)lun;(void)p;(void)sector;(void)count;return RES_WRPRT;}
static DRESULT control(BYTE lun,BYTE cmd,void *p){
 (void)lun;if(status)return RES_NOTRDY;
 if(cmd==GET_SECTOR_SIZE){*(WORD*)p=512;return RES_OK;}
 if(cmd==GET_BLOCK_SIZE){*(DWORD*)p=1;return RES_OK;}
 begin();DRESULT r=RES_ERROR;
 if(cmd==CTRL_SYNC){HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);r=ready()?RES_OK:RES_ERROR;}
 else if(cmd==GET_SECTOR_COUNT){uint8_t csd[16];if(command(9,0)==0&&receive(csd,16)){
  if((csd[0]>>6)==1){DWORD size=((DWORD)(csd[7]&63)<<16)|((DWORD)csd[8]<<8)|csd[9];*(DWORD*)p=(size+1)*1024;r=RES_OK;}
  else{unsigned n=(csd[5]&15)+((csd[10]&128)>>7)+((csd[9]&3)<<1)+2;DWORD size=((csd[6]&3)<<10)|(csd[7]<<2)|(csd[8]>>6);if(n>=9){*(DWORD*)p=(size+1)<<(n-9);r=RES_OK;}}
 }}else r=RES_PARERR;
 end();return r;
}
const Diskio_drvTypeDef DA_SPI_Driver={initialize,get_status,read_blocks,
#if _USE_WRITE
write_blocks,
#endif
#if _USE_IOCTL
control
#endif
};
