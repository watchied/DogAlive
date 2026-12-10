#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
static uint32_t now,ccr,mask; static int htim4,started;
#define TIM_CHANNEL_1 0
#define HAL_OK 0
#define __HAL_TIM_SET_COMPARE(t,c,v) (ccr=(v))
#define __HAL_TIM_GET_AUTORELOAD(t) 999u
static int HAL_TIM_PWM_Start(int*t,int c){started=1;return 0;}
static void Error_Handler(void){assert(0);}
static uint32_t HAL_GetTick(void){return now;}
static uint32_t __get_PRIMASK(void){return mask;}
static void __disable_irq(void){mask=1;}
static void __set_PRIMASK(uint32_t v){mask=v;}
static volatile uint32_t rumbleUntil;
static volatile bool rumbleActive;
/* Adjustable 0..100 percent; 100 preserves the previous full-strength output. */
volatile uint32_t vibration_duty_percent = 100;
void DA_VibrationInit(void) {
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 0);
    if (HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
}
static void vibration_stop(void) {
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 0);
    rumbleActive = false;
}
void DA_Feedback(int hp, bool playing) {
    static int previous;
    static bool active;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (playing && active && hp < previous) {
        uint32_t duty = vibration_duty_percent;
        if (duty > 100) duty = 100;
        rumbleUntil = HAL_GetTick() + 250;
        rumbleActive = duty != 0;
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1,
            ((__HAL_TIM_GET_AUTORELOAD(&htim4) + 1u) * duty) / 100u);
    }
    if (!playing) vibration_stop();
    __set_PRIMASK(mask);
    previous = hp;
    active = playing;
}

static void tick(void){if(rumbleActive&&(int32_t)(now-rumbleUntil)>=0)vibration_stop();}
int main(void){
 DA_VibrationInit();assert(started&&ccr==0);
 DA_Feedback(10,true);assert(ccr==0);
 now=100;vibration_duty_percent=50;DA_Feedback(9,true);assert(ccr==500&&rumbleUntil==350&&mask==0);
 now=349;tick();assert(ccr==500);now=350;tick();assert(ccr==0&&!rumbleActive);
 vibration_duty_percent=150;DA_Feedback(8,true);assert(ccr==1000);
 DA_Feedback(8,false);assert(ccr==0);
 DA_Feedback(8,true);vibration_duty_percent=0;DA_Feedback(7,true);assert(ccr==0&&!rumbleActive);
 now=0xfffffff0u;vibration_duty_percent=70;DA_Feedback(6,true);assert(ccr==700);
 now=233;tick();assert(ccr==700);now=234;tick();assert(ccr==0);
 return 0;
}
