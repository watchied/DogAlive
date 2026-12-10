# Explanation of Important Functions in the DogAlive Project

DogAlive is an embedded game developed for the STM32F767ZI microcontroller using STM32CubeIDE. The application combines player input, game logic, graphical output, audio playback, and vibration feedback. Its operation depends on cooperation between a foreground game loop and interrupt routines. The foreground handles gameplay, rendering, and file access, while interrupts provide periodic input sampling and notify the application when audio buffers require new data. The following discussion describes the important functions according to their role in the overall execution of the system.

The program begins in `main()`, which prepares the microcontroller before starting the game. `MPU_Config()` establishes memory protection settings, and `HAL_Init()` initializes the STM32 Hardware Abstraction Layer and its time base. The instruction cache is then enabled to improve instruction fetching. `SystemClock_Config()` configures the system clock before the peripheral initialization functions are called. The essential initialization sequence is shown below.

```c
MPU_Config();
HAL_Init();
SCB_EnableICache();
SystemClock_Config();

MX_GPIO_Init();
MX_DMA_Init();
MX_I2S2_Init();
MX_SPI1_Init();
MX_SDMMC1_SD_Init();
MX_FATFS_Init();

DA_SD_GPIO_Init();
DogAlive_Run();
```

This sequence ensures that the hardware services required by the game are initialized before `DogAlive_Run()` begins execution. The clock configuration uses an 8 MHz HSE input with PLLM = 4, PLLN = 216, and PLLP = 2, producing a configured system clock of 216 MHz. APB1 and APB2 operate at 54 MHz and 108 MHz, respectively. These clocks provide the timing foundation for processor execution and peripheral communication. Although `main()` contains another infinite loop after `DogAlive_Run()`, that loop is reached only when the game function returns. Its delay statement therefore does not control the frame rate during normal gameplay.

After initialization, `DogAlive_Run()` prepares the rendering resources, player data, enemies, stage progression, and audio systems. It then enters the main game loop. Each iteration calculates elapsed time, retrieves input events, processes the game state, updates gameplay, draws the scene and interface, applies feedback, and presents the completed image. This function is important because it coordinates the individual hardware and software components into a complete game. Several functions retain SDL-style names, but the STM32 port supplies implementations that communicate with the board. For example, `SDL_GetTicks()` obtains time from `HAL_GetTick()`, while `SDL_RenderPresent()` transfers graphical output to the physical LCD.

Player commands enter the system through GPIO inputs configured by `MX_GPIO_Init()`. The buttons use internal pull-up resistors, so an unpressed button reads HIGH and a pressed button connected to ground reads LOW. The input is therefore active-low. The same initialization function configures output pins for vibration and LCD control. The input configuration below illustrates how the program establishes the electrical behavior of several buttons.

```c
GPIO_InitStruct.Pin = Right1_Pin | A1_Pin | B1_Pin | SD_DETECT_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_PULLUP;
HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
```

The application reads the buttons through `DA_InputTick()`, which is called from the SysTick interrupt rather than relying exclusively on the foreground game loop. This arrangement is useful because sending graphics to the LCD can occupy the foreground for a noticeable period. Periodic sampling allows button transitions to be detected during those transfers. Each button stores its raw reading, accepted stable state, and the time at which the raw reading last changed. A transition is accepted only after the input remains stable for at least 15 ms, preventing mechanical contact bounce from being interpreted as repeated actions.

```c
bool v = HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_RESET;

if (v != b->raw) {
    b->raw = v;
    b->changed = now;
}
```

Once a transition passes the debounce condition, the function places a key-down or key-up event into a circular queue. The queue contains 32 entries and can hold 31 pending events because one entry is reserved to distinguish the full and empty states. `SDL_PollEvent()` retrieves these events in the foreground and updates the keyboard state used by the game. This separation keeps gameplay processing outside the input interrupt while retaining accepted button transitions until the game can process them. Very short pulses can still be filtered by the debounce interval, and the queue has finite capacity. Memory barriers using `__DMB()` order accesses when updated queue positions are shared between the interrupt and foreground code.

The timing and input mechanisms are connected by `SysTick_Handler()`. The function first advances the HAL time base and then services button sampling and vibration timing.

```c
void SysTick_Handler(void)
{
    HAL_IncTick();
    extern void DA_InputTick(void);
    DA_InputTick();
}
```

In the normal project configuration, SysTick provides a 1 ms time base. `HAL_GetTick()` makes this time available throughout the application for debounce processing, vibration duration, sound-effect suppression, and storage retry intervals. The buttons are periodically sampled GPIO inputs rather than EXTI-based external interrupt inputs. Thus, the project demonstrates interrupt-assisted input processing through a timer interrupt without assigning a separate external interrupt to each button.

The NVIC controls which interrupts are enabled and their relative priorities. In `MX_DMA_Init()`, the audio DMA interrupt is assigned priority 0 and enabled through the following calls.

```c
HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
```

A smaller numerical priority indicates greater urgency. DMA interrupts are configured at priority 0, while SysTick is configured at priority 15, allowing DMA to preempt SysTick. Interrupts with equal preemption priority do not preempt one another. This configuration supports prompt handling of audio transfer boundaries, although the time spent inside each interrupt still contributes to the overall interrupt workload.

Timing also influences the movement and animation of game objects. Within `DogAlive_Run()`, the elapsed time between frames is converted from milliseconds to seconds and stored in `deltaTime`. The current source limits this value to one second. At the end of a frame, the program waits only when processing has taken less than 16 ms. This provides a target minimum frame interval rather than a guarantee of constant 60 FPS, since rendering or file access may take longer. The STM32 implementation of `SDL_Delay()` repeatedly calls `DA_AudioPump()` while waiting, allowing audio servicing to continue. It uses a busy-wait loop rather than putting the processor into a sleep state.

Vibration feedback is handled by `DA_Feedback()`. The function compares the player's current health with the previous value and activates the vibration output when health decreases during active gameplay. It sets a deadline approximately 100 ms in the future, as shown below.

```c
rumbleUntil = HAL_GetTick() + 100;
HAL_GPIO_WritePin(vibration_GPIO_Port, vibration_Pin, GPIO_PIN_SET);
```

`DA_InputTick()` checks this deadline and clears the output after the interval expires. Feedback is also disabled when gameplay is inactive. This method avoids blocking the game with a 100 ms delay. It applies the digital output principles used in basic LED control, although the current application does not implement a dedicated status LED. The vibration signal is timed on/off output; the source does not configure timer-generated PWM to adjust motor intensity.

Graphical output is prepared through the STM32 implementation of `SDL_Init()`, which calls `ILI9341_Init()` and selects landscape orientation. During display initialization, the SPI clock is temporarily slowed using a prescaler of 128, after which the configured gameplay speed is restored. The display driver performs a hardware reset through PD13. `MX_SPI1_Init()` configures SPI1 as a master using 8-bit transfers, most-significant-bit first, LOW clock polarity, and first-edge sampling. With the configured APB2 clock of 108 MHz and a gameplay prescaler of 8, the nominal SPI clock is 13.5 MHz. This value follows from the configuration and is not a physical timing measurement.

The renderer builds each image in a 320 by 240 pixel RGB565 framebuffer. Each pixel requires two bytes, resulting in a framebuffer size of 153,600 bytes. `SDL_RenderPresent()` divides the image into 16 by 16 pixel tiles and calculates a hash for each tile. A tile is transferred when it belongs to the first frame or its hash differs from the previous frame. The following statements perform the transfer and record diagnostic information.

```c
ILI9341_Draw_RGB565(tx * 16, ty * 16, 16, 16, tile);
hashes[index] = hash;
lcd_changed_tiles++;
lcd_pixel_bytes += sizeof(tile);
```

Each tile contains 512 bytes of pixel data. Updating only tiles whose hashes change reduces communication traffic when a small portion of the scene changes. Hash comparison has a theoretical collision possibility, so it is not identical to comparing every pixel against a previous framebuffer. `ILI9341_Draw_RGB565()` sets the destination rectangle and sends each pixel with its high byte first. Commands and pixel data are distinguished by the LCD D/C pin, while CS selects the display. The transfer ultimately uses polling-based `HAL_SPI_Transmit()`. Although SPI1 DMA configuration exists in the project, this display path does not use it. `DA_AudioPump()` is called after each row of tiles to service audio during rendering.

Audio files are accessed through FatFs and a custom SD SPI driver. `MX_FATFS_Init()` replaces the original disk driver with `DA_SPI_Driver`, so current file access uses SPI even though the generated SDMMC initialization call remains in `main()`. The SD card shares SPI1 with the LCD but uses PA4 as its chip-select pin, while the display uses PD14. The SD driver's `begin()` function deselects the LCD, saves the previous SPI speed, and selects the SD transfer configuration. Its `end()` function deselects the card and restores the previous settings. `read_blocks()` reads 512-byte sectors using CMD17. The driver is read-only, with write requests returning `RES_WRPRT`.

`DA_AudioInit()` starts continuous audio transmission through I2S2 using circular DMA. The buffer is divided into two halves, each containing 4096 signed 16-bit sample values. Each half occupies 8192 bytes, giving a total DMA buffer size of 16,384 bytes. While one half is transmitted, the other can be prepared by the foreground.

```c
HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)dma_buffer, HALF * 2);
```

When DMA reaches a half-buffer or full-buffer boundary, `DMA1_Stream4_IRQHandler()` passes the event to `HAL_DMA_IRQHandler()`. The HAL then invokes the appropriate I2S completion callback.

```c
void DMA1_Stream4_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_spi2_tx);
}

void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *h)
{
    if (h == &hi2s2) complete(0);
}

void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *h)
{
    if (h == &hi2s2) complete(1);
}
```

The handle name `hdma_spi2_tx` refers to SPI2 operating in I2S mode and is separate from the SPI1 display interface. The callbacks invoke `complete()` to clear consumed samples and set a refill flag. File reading and sound mixing are performed later by `DA_AudioPump()` and `fill_half()` in the foreground. This keeps file-system operations outside the interrupt. Clearing the consumed buffer produces silence if refilling is delayed rather than replaying stale samples. The variable `dogalive_audio_underruns` records missed refill conditions. The callbacks still perform a memory clear, so their execution cost must be considered when evaluating responsiveness.

Because both interrupt and foreground code access the refill flag, `DA_AudioPump()` uses a short critical section to read and clear it safely. The previous interrupt state is saved and restored before the more time-consuming audio processing begins.

```c
uint32_t mask = __get_PRIMASK();
__disable_irq();
bool need = (refill & (1u << half)) != 0;
refill &= ~(1u << half);
__set_PRIMASK(mask);

if (need)
    fill_half(half);
```

This prevents a refill request from being lost if an interrupt occurs between reading and clearing the flag. A `volatile` declaration alone would not make this multi-step operation atomic. `fill_half()` reads background music, mixes up to three sound-effect voices, and limits the result to the signed 16-bit range using `saturate()`. It also checks the DMA position before copying samples to avoid modifying the active half or writing too close to a transfer boundary. The DMA buffer is assigned to the `.dma_audio` section with 32-byte alignment so that it can be placed in DMA-accessible memory rather than DTCM.

Diagnostic information is recorded through `SDL_Log()`, which formats a message into the `dogalive_error` RAM buffer for debugger inspection. It does not send the message through UART. Variables such as `lcd_spi_failures`, `dogalive_audio_error`, and `dogalive_sd_error` provide additional information about transfer and storage failures. For critical initialization errors, `Error_Handler()` disables interrupts and remains in an infinite loop, providing a location for a debugger breakpoint. The current handler does not implement automatic recovery or a dedicated LED or UART error indication.

The implemented system therefore relies primarily on GPIO, SysTick timing, NVIC interrupt handling, SPI graphics, and I2S DMA audio. ADC conversion is not used because the controls are digital, and no analog joystick or battery measurement is implemented. Dedicated LED control, UART communication, and timer-generated PWM are also absent from the reviewed application. These boundaries distinguish the features present in the firmware from possible future extensions. The discussion is based on the STM32CubeIDE source in `D:/watt/cube/gameboy`, particularly `main.c`, `gpio.c`, `dma.c`, `stm32f7xx_it.c`, `dogalive_platform.c`, `ili9341.c`, `dogalive_audio.c`, `dogalive_sd_spi.c`, and the included game implementation. It describes the software design rather than measured performance or physical hardware test results.
