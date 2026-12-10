#pragma once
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
