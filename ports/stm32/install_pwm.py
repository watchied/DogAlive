from pathlib import Path
root=Path('D:/watt/cube/gameboy')
p=root/'Core/Src/dogalive_platform.c'
s=p.read_text()
(root/'Backup/platform-before-pwm.c').write_bytes(p.read_bytes())
s=s.replace('#include "audio.h"','#include "audio.h"\n#include "tim.h"')
a=s.index('static volatile uint32_t rumbleUntil;');b=s.index('volatile char dogalive_error',a)
s=s[:a]+'''static volatile uint32_t rumbleUntil;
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
''' + s[b:]
old='if(rumbleUntil&&(int32_t)(now-rumbleUntil)>=0){HAL_GPIO_WritePin(vibration_GPIO_Port,vibration_Pin,GPIO_PIN_RESET);rumbleUntil=0;}'
assert old in s
s=s.replace(old,'if(rumbleActive&&(int32_t)(now-rumbleUntil)>=0)vibration_stop();')
p.write_text(s)
p=root/'Core/Src/main.c';s=p.read_text()
(root/'Backup/main-before-pwm.c').write_bytes(p.read_bytes())
s=s.replace('void DA_SD_GPIO_Init(void);','void DA_SD_GPIO_Init(void);\nvoid DA_VibrationInit(void);')
s=s.replace('  DA_SD_GPIO_Init();','  DA_VibrationInit();\n  DA_SD_GPIO_Init();')
p.write_text(s)
print('Installed TIM4 PWM vibration; 250 ms, default duty 100%.')
