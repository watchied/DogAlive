# Explanation of Important Functions in the DogAlive Project

DogAlive is an embedded game developed for the STM32F767ZI using STM32CubeIDE. The program combines button input, game processing, LCD graphics, audio playback, and vibration feedback. Its main functions work together through a foreground game loop and interrupts.

Execution begins in `main()`. `HAL_Init()` initializes the HAL library and SysTick time base, while `SystemClock_Config()` configures the system clock to 216 MHz. Functions such as `MX_GPIO_Init()`, `MX_DMA_Init()`, `MX_SPI1_Init()`, and `MX_I2S2_Init()` prepare the required peripherals. After initialization, `DogAlive_Run()` starts the game loop, processes input, updates game objects, and draws each frame.

Button inputs are configured with pull-up resistors, so pressing a button produces a LOW reading. `DA_InputTick()` samples these inputs and accepts a change after it remains stable for 15 ms, reducing false inputs caused by mechanical bouncing. Accepted presses and releases are stored in an event queue and retrieved by `SDL_PollEvent()` for gameplay processing.

Input sampling is triggered by the SysTick interrupt:

```c
void SysTick_Handler(void)
{
    HAL_IncTick();
    extern void DA_InputTick(void);
    DA_InputTick();
}
```

`HAL_IncTick()` maintains the time base used by `HAL_GetTick()`, while `DA_InputTick()` checks buttons and vibration timing. This allows input sampling to continue while the foreground transfers graphics. The buttons use periodic sampling rather than external EXTI interrupts. NVIC configuration gives DMA interrupts priority 0 and SysTick priority 15, allowing audio DMA interrupts to preempt SysTick.

The display is initialized by `ILI9341_Init()`. Graphics are stored in a 320 × 240 RGB565 framebuffer, and `SDL_RenderPresent()` divides the image into 16 × 16 pixel tiles. Tiles whose hashes change are sent through `ILI9341_Draw_RGB565()`, reducing transfers when only part of the image changes. The LCD communicates through polling-based SPI1. Frame timing uses `HAL_GetTick()` to calculate elapsed time, although display and storage operations can prevent a constant frame rate.

Audio playback begins when `DA_AudioInit()` starts I2S transmission using circular DMA:

```c
HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)dma_buffer, HALF * 2);
```

The audio buffer has two halves. When DMA finishes transmitting a half, an interrupt invokes `HAL_I2S_TxHalfCpltCallback()` or `HAL_I2S_TxCpltCallback()`. These callbacks mark the consumed half for refilling. `DA_AudioPump()` then reads and mixes audio in the foreground, keeping file access outside the interrupt. A short critical section protects the shared refill flags from simultaneous updates. Audio files are read through FatFs using a custom SD driver that shares SPI1 with the LCD through separate chip-select pins.

`DA_Feedback()` activates vibration when the player's health decreases. It sets the output HIGH and schedules it to turn off after approximately 100 ms, avoiding a blocking delay. This is timed GPIO control rather than PWM. Diagnostic messages are stored by `SDL_Log()` in memory for debugger inspection, while `Error_Handler()` disables interrupts and stops execution after critical initialization failures.

The implemented system primarily demonstrates GPIO, SysTick timing, NVIC interrupts, SPI display control, and DMA-assisted audio. Dedicated LED control, UART communication, ADC conversion, and timer-generated PWM are not implemented in the reviewed firmware.
