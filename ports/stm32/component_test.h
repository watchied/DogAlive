/* Standalone button test. Included by dogalive_platform.c after button_uart.h. */
#include "i2s.h"
volatile uint32_t component_test_stage, component_test_audio_status;

static uint16_t test_text_color = WHITE;
static void test_text(unsigned y, const char *s) {
    unsigned x = 8;
    for (; *s; s++, x += 8) {
        unsigned c = (unsigned char)*s;
        if (c < 32 || c > 126) continue;
        for (unsigned r = 0; r < 10; r++) {
            uint16_t bits = Font_7x10.data[(c - 32) * 10 + r];
            for (unsigned k = 0; k < 7; k++)
                if ((bits << k) & 0x8000) ILI9341_Draw_Pixel(x + k, y + r, test_text_color);
        }
    }
}

/* A/PF5 -> print text. It stays visible until reset. */
static void Test_ShowHello(void) {
    component_test_stage = 1;
    test_text(150, "Hello World");
}

/* B/PF10 -> one-second tone through I2S2 / MAX98357A, no SD card. */
static void Test_Beep(void) {
    component_test_stage = 2;
    int16_t samples[128];
    for (unsigned i = 0; i < 64; i++)
        samples[i * 2] = samples[i * 2 + 1] = i < 32 ? 1800 : -1800;
    uint32_t start = HAL_GetTick();
    component_test_audio_status = HAL_OK;
    while (HAL_GetTick() - start < 1000) {
        button_log_pump();
        HAL_StatusTypeDef result = HAL_I2S_Transmit(&hi2s2, (uint16_t *)samples, 128, 100);
        if (result != HAL_OK) { component_test_audio_status = result; break; }
    }
    __HAL_I2S_DISABLE(&hi2s2);
}

/* Select/PF13 -> enable the vibration module on PD12 for 250 ms. */
static void Test_Vibrate(void) {
    component_test_stage = 3;
    HAL_GPIO_WritePin(vibration_GPIO_Port, vibration_Pin, GPIO_PIN_SET);
    test_delay(250);
    HAL_GPIO_WritePin(vibration_GPIO_Port, vibration_Pin, GPIO_PIN_RESET);
}

static unsigned test_buttons(void) {
    return (HAL_GPIO_ReadPin(A1_GPIO_Port, A1_Pin) == GPIO_PIN_RESET ? 1 : 0)
         | (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET ? 2 : 0)
         | (HAL_GPIO_ReadPin(Select1_GPIO_Port, Select1_Pin) == GPIO_PIN_RESET ? 4 : 0);
}

static void test_release(void) {
    do {
        while (test_buttons()) test_delay(5);
        test_delay(30);
    } while (test_buttons());
}

/* This loop deliberately never enters the game. One action per press. */
static void component_test(void) {
    HAL_GPIO_WritePin(vibration_GPIO_Port, vibration_Pin, GPIO_PIN_RESET);
    ILI9341_Fill_Screen(BLACK);
    test_text_color = WHITE;
    test_text(110, "HI");
    test_delay(2000);
    ILI9341_Fill_Screen(WHITE);
    test_text_color = BLACK;
    test_release();
    for (;;) {
        unsigned key = test_buttons();
        if (!key) { test_delay(5); continue; }
        test_delay(25);
        if (test_buttons() != key) continue;
        if (key == 1) Test_ShowHello();
        else if (key == 2) Test_Beep();
        else if (key == 4) Test_Vibrate();
        test_release();
        component_test_stage = 0;
    }
}
