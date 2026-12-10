# Explanation of Important Functions — DogAlive STM32 Project

## ขอบเขตและภาพรวมของระบบ

รายงานส่วนนี้อธิบายฟังก์ชันสำคัญของเกม DogAlive บน STM32F767ZI โดยอ้างอิงซอร์สโค้ดของโปรเจกต์ STM32CubeIDE ที่ `D:/watt/cube/gameboy` ซึ่งตรวจอ่านวันที่ 18 ตุลาคม 2026 ครอบคลุมหัวข้อ LED, GPIO, UART, NVIC/Interrupt, ADC, Timer, PWM และ LCD ตามรายการในภาพ รวมทั้ง SPI, DMA และระบบเสียงที่เกี่ยวข้องกับการทำงานจริง ภาพที่ให้มาระบุเพียงชื่อหัวข้อแล็บ ไม่ได้มีเนื้อหาภายใน PDF จึงใช้เป็นรายการหัวข้อสำหรับจัดรายงาน

ระบบแบ่งเป็นส่วนเริ่มต้นฮาร์ดแวร์ ส่วนประมวลผลเกม และส่วนเชื่อมต่ออุปกรณ์ ส่วนเกมทำงานใน foreground ขณะที่ SysTick อ่านปุ่มเป็นระยะ และ DMA ส่งเสียงออกทาง I2S โดยใช้ interrupt แจ้งให้โปรแกรมเติมข้อมูลเสียง

| หัวข้อ | การใช้งานในโค้ดปัจจุบัน | ฟังก์ชันหลัก |
|---|---|---|
| LED | ไม่พบโค้ดควบคุม LED แสดงสถานะโดยตรง | เชื่อมโยงหลักการ digital output ของ GPIO |
| GPIO | รับปุ่ม ควบคุมมอเตอร์สั่น และขาควบคุม LCD/SD | MX_GPIO_Init, DA_InputTick, DA_Feedback |
| UART | ไม่พบการเริ่มต้นหรือรับส่ง UART ในแอปพลิเคชัน | SDL_Log เก็บข้อความใน RAM สำหรับ debugger |
| NVIC / Interrupt | SysTick และ interrupt ของ DMA/I2S; มี handler SDMMC/SPI DMA ที่สร้างไว้ | SysTick_Handler, DMA1_Stream4_IRQHandler, HAL_I2S_TxHalfCpltCallback |
| ADC | ไม่พบการเริ่มต้นหรืออ่าน ADC | ปุ่มเป็น digital input |
| Timer | ใช้ SysTick เป็นฐานเวลา ไม่พบการใช้ TIMx โดยตรง | HAL_GetTick, HAL_IncTick, SDL_Delay |
| PWM | ไม่พบการเริ่ม PWM; มอเตอร์ใช้การเปิด–ปิด | DA_Feedback |
| LCD | ILI9341 ผ่าน SPI1, RGB565 ขนาด 320×240 | ILI9341_Init, SDL_RenderPresent, ILI9341_Draw_RGB565 |

## 1. main() — การเริ่มต้นระบบ

ไฟล์: `Core/Src/main.c`

โค้ดสำคัญที่คัดจากลำดับการทำงาน:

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

`MPU_Config()` กำหนดการป้องกันหน่วยความจำ ส่วน `HAL_Init()` เตรียม HAL และฐานเวลา SysTick จากนั้นเปิด instruction cache เพื่อช่วยการดึงคำสั่ง และเรียก `SystemClock_Config()` เพื่อตั้งนาฬิการะบบ ก่อนเริ่มต้น GPIO, DMA, I2S, SPI และระบบไฟล์ตามลำดับ

`DogAlive_Run()` เป็นจุดเข้าสู่ลูปเกมจริง จึงต้องอธิบายลูปภายในฟังก์ชันนี้เป็นหลัก แม้ใน `main()` จะมี `while (1)` และ `HAL_Delay(16)` อยู่ด้านล่าง แต่โค้ดส่วนนั้นจะทำงานหลังจาก `DogAlive_Run()` คืนค่าเท่านั้น จึงใช้เป็นหลักฐานว่าเกมทำงานที่ 60 FPS ไม่ได้

`SystemClock_Config()` ตั้ง PLLM = 4, PLLN = 216 และ PLLP = 2 โดยค่าคอนฟิกในโปรเจกต์กำหนด SYSCLK 216 MHz, APB1 54 MHz และ APB2 108 MHz นาฬิกาเหล่านี้เป็นพื้นฐานของความเร็ว CPU และการสื่อสารอุปกรณ์

## 2. GPIO — การรับปุ่มและควบคุมอุปกรณ์

ไฟล์: `Core/Src/gpio.c`, `Core/Inc/main.h`, `Core/Src/dogalive_platform.c`

`MX_GPIO_Init()` เปิด clock ของพอร์ตและกำหนดโหมดแต่ละขา ปุ่มใช้ `GPIO_MODE_INPUT` ร่วมกับ `GPIO_PULLUP` ทำให้ปกติอ่านได้ logic 1 และเมื่อกดลง GND จะอ่านได้ logic 0 หรือ active-low ส่วนขามอเตอร์และขาควบคุม LCD ใช้ `GPIO_MODE_OUTPUT_PP`

ตัวอย่างจริงจากการตั้งค่าปุ่ม:

```c
GPIO_InitStruct.Pin = Right1_Pin|A1_Pin|B1_Pin|SD_DETECT_Pin;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_PULLUP;
HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
```

การต่อขาตาม `main.h` ปัจจุบัน:

| หน้าที่ | ขา |
|---|---|
| Up / Down / Left / Right | PA3 / PC0 / PC3 / PF3 |
| A / B | PF5 / PF10 |
| OnOff ซึ่งแมปเป็นปุ่ม Enter ของเกม / Select | PD11 / PF13 |
| มอเตอร์สั่น | PD12 |
| LCD RESET / CS / D-C | PD13 / PD14 / PD15 |
| SD detect / SD CS ของไดรเวอร์ SPI | PF14 / PA4 |
| SPI1 SCK / MISO / MOSI | PA5 / PA6 / PA7 |

ชื่อ `OnOff` ในวงจรไม่ได้หมายความว่าซอฟต์แวร์ตัดไฟเลี้ยงบอร์ด โค้ดแมปปุ่มนี้เป็น `SDL_SCANCODE_RETURN` สำหรับคำสั่งของเกม

### DA_InputTick() — อ่านปุ่มและป้องกันสัญญาณเด้ง

ฟังก์ชันอ่านปุ่มทั้ง 8 ปุ่มจาก SysTick โดยมีเงื่อนไข `inputReady` เพื่อเริ่มอ่านหลังระบบพร้อม โค้ดสำคัญ:

```c
bool v = HAL_GPIO_ReadPin(b->port,b->pin) == GPIO_PIN_RESET;
if (v != b->raw) {
    b->raw = v;
    b->changed = now;
}
```

หากสถานะดิบเปลี่ยน จะบันทึกเวลาที่เปลี่ยน และยอมรับเป็นสถานะใหม่เมื่อคงที่อย่างน้อย 15 ms ตามเงื่อนไข `(uint32_t)(now-b->changed)>=15` จากนั้นสร้าง event กดหรือปล่อยปุ่มลงคิววงแหวนขนาด 32 ช่อง ซึ่งใช้ได้พร้อมกันสูงสุด 31 event เพราะสงวนหนึ่งช่องเพื่อแยกคิวเต็มกับคิวว่าง

`SDL_PollEvent()` รับ event ไปอัปเดตสถานะปุ่มในลูปเกม วิธีนี้ช่วยเก็บการกดที่เกิดระหว่างส่งภาพไปจอ แต่การกดสั้นกว่าระยะ debounce อาจถูกกรอง และคิวมีขนาดจำกัดจึงไม่ได้รับประกันว่าจะเก็บทุก event เมื่อ foreground ล่าช้ามาก

`__DMB()` ใช้จัดลำดับการเข้าถึงหน่วยความจำก่อนเผยแพร่ตำแหน่งคิวที่อัปเดตแล้ว เนื่องจาก interrupt เป็นผู้สร้าง event ส่วน foreground เป็นผู้รับ

## 3. LED — ความเกี่ยวข้องกับ digital output

ในโค้ดแอปพลิเคชันที่ตรวจไม่พบการควบคุม LED แสดงสถานะโดยตรง จึงไม่ควรระบุว่าโปรเจกต์มีฟังก์ชันไฟกะพริบ หลักการจากแล็บ LED ถูกนำมาเชื่อมโยงกับการกำหนดขา output และการใช้ `HAL_GPIO_WritePin()` เพื่อควบคุมอุปกรณ์ภายนอก เช่น ขามอเตอร์สั่นและขา CS ของจอ

### DA_Feedback() — มอเตอร์สั่นเมื่อผู้เล่นเสียพลังชีวิต

ฟังก์ชันเปรียบเทียบ HP ปัจจุบันกับค่าก่อนหน้า เมื่ออยู่ระหว่างเล่นและ HP ลดลง จะสั่งขา vibration เป็น HIGH และกำหนดเวลาสิ้นสุด:

```c
rumbleUntil = HAL_GetTick() + 100;
HAL_GPIO_WritePin(vibration_GPIO_Port, vibration_Pin, GPIO_PIN_SET);
```

`DA_InputTick()` จะสั่ง LOW เมื่อครบกำหนด และ `DA_Feedback()` ปิดมอเตอร์เมื่อไม่ได้อยู่ในสถานะเล่น จึงไม่ต้องหยุดเกมด้วย `HAL_Delay(100)` การควบคุมนี้เป็น digital on/off ตามช่วงเวลา ไม่ใช่ PWM ปรับความแรง

## 4. UART — สถานะในโปรเจกต์และการตรวจข้อผิดพลาด

ไม่พบ `MX_USARTx_UART_Init()`, `HAL_UART_Transmit()` หรือ `HAL_UART_Receive_IT()` ในแอปพลิเคชันปัจจุบัน ดังนั้นไม่ควรอ้างว่าใช้ UART ส่ง log แม้ไฟล์ `.ioc` จะมีค่าความถี่ของ UART ในหมวด RCC ก็ไม่ได้แปลว่าเปิดใช้งาน UART แล้ว

ฟังก์ชันที่ใช้บันทึกข้อความจริงคือ `SDL_Log()`:

```c
volatile char dogalive_error[160];
void SDL_Log(const char *f, ...) {
    va_list a;
    va_start(a, f);
    vsnprintf((char*)dogalive_error, sizeof dogalive_error, f, a);
    va_end(a);
}
```

ข้อความถูกจัดรูปแบบและเก็บใน RAM เพื่อดูผ่าน debugger ไม่ได้ส่งออกพอร์ตอนุกรม นอกจากนี้ยังมีตัวแปร `lcd_spi_failures`, `dogalive_audio_error` และ `dogalive_sd_error` สำหรับช่วยติดตามปัญหา หากจะเพิ่ม UART เพื่อส่งข้อมูลไปคอมพิวเตอร์ ถือเป็นการพัฒนาต่อยอด ไม่ใช่พฤติกรรมของโค้ดฉบับนี้

## 5. NVIC และ Interrupt — ส่วนสำคัญของการตอบสนองระบบ

ไฟล์: `Core/Src/dma.c`, `Core/Src/stm32f7xx_it.c`, `Core/Src/dogalive_audio.c`

NVIC จัดการการเปิดใช้งานและลำดับความสำคัญของ interrupt ส่วน ISR เป็นฟังก์ชันที่ CPU เข้าไปทำงานเมื่อมีเหตุการณ์เกิดขึ้น ในโปรเจกต์นี้ interrupt ช่วยให้เก็บ input และส่งเสียงได้ระหว่างการประมวลผลภาพ

### 5.1 SysTick_Handler()

```c
void SysTick_Handler(void)
{
    HAL_IncTick();
    extern void DA_InputTick(void);
    DA_InputTick();
}
```

`HAL_IncTick()` เพิ่มฐานเวลาของ HAL ซึ่งในค่าปกติของโปรเจกต์เป็น tick ระดับ 1 ms แล้ว `DA_InputTick()` อ่านปุ่ม ทำ debounce และตรวจเวลาปิดมอเตอร์ จึงยังเก็บปุ่มได้ระหว่างที่ foreground ส่งข้อมูล LCD แบบ polling ปุ่มไม่ได้ตั้งเป็น external interrupt แบบ EXTI แต่ใช้การอ่าน GPIO เป็นระยะจาก SysTick interrupt

### 5.2 การตั้ง priority

```c
HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
```

บรรทัดแรกกำหนด priority ส่วนบรรทัดที่สองเปิดรับ IRQ ใน NVIC ค่าตัวเลข priority ที่ต่ำกว่าจะสำคัญกว่า โปรเจกต์ตั้ง DMA interrupt ที่ 0 และ SysTick ที่ 15 ดังนั้น DMA สามารถแทรกการทำงานของ SysTick ได้ตาม priority grouping ที่ตั้งไว้ ขณะที่ IRQ ที่มี preemption priority เท่ากันจะไม่แทรกกันเอง

### 5.3 เส้นทาง interrupt ของเสียง

```text
I2S2 ส่งข้อมูลจาก RAM ผ่าน DMA1 Stream4
  → DMA half-transfer / transfer-complete interrupt
  → DMA1_Stream4_IRQHandler()
  → HAL_DMA_IRQHandler(&hdma_spi2_tx)
  → HAL_I2S_TxHalfCpltCallback() หรือ HAL_I2S_TxCpltCallback()
  → complete(0) หรือ complete(1)
  → ตั้ง refill flag
  → foreground เรียก DA_AudioPump() เพื่อเติมข้อมูล
```

ชื่อ `hdma_spi2_tx` ถูกใช้กับ I2S2 เพราะ I2S ใช้ peripheral SPI2 ในโหมดเสียง จึงไม่ใช่การส่งเสียงไป LCD ผ่าน SPI1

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

`complete()` ล้างข้อมูลเสียงครึ่งที่ส่งเสร็จเป็นศูนย์และตั้งบิต `refill` เพื่อให้ foreground เติมข้อมูล หากเติมไม่ทันจะมีช่วงเงียบแทนการเล่นข้อมูลเก่าซ้ำ และนับเหตุการณ์ด้วย `dogalive_audio_underruns` ภายใน callback ไม่มีการเปิดหรืออ่านไฟล์ แต่มีการล้างบัฟเฟอร์ด้วย `memset()` จึงยังมีเวลาประมวลผลที่ต้องคำนึงถึง

### 5.4 การป้องกันการแย่งแก้ไขข้อมูล

ใน `DA_AudioPump()` มีช่วง critical section สั้น ๆ:

```c
uint32_t mask = __get_PRIMASK();
__disable_irq();
bool need = (refill & (1u << half)) != 0;
refill &= ~(1u << half);
__set_PRIMASK(mask);
if (need) fill_half(half);
```

การอ่านแล้วล้าง flag ต้องทำต่อเนื่องเพื่อป้องกัน ISR เข้ามาตั้งบิตระหว่างกลางจนข้อมูลสูญหาย จากนั้นคืนสถานะ interrupt เดิมก่อนอ่านไฟล์และผสมเสียง `volatile` ทำให้โปรแกรมอ่านค่าที่แชร์จริง แต่ไม่ได้ทำให้การอ่าน–แก้ไข–เขียนหลายขั้นตอนเป็น atomic จึงยังต้องใช้ critical section

### 5.5 Handler ที่มีอยู่แต่ไม่ใช่เส้นทางรับส่งหลักปัจจุบัน

มี `SDMMC1_IRQHandler`, `DMA2_Stream3_IRQHandler`, `DMA2_Stream6_IRQHandler` และ `DMA2_Stream5_IRQHandler` อยู่ในโค้ดที่สร้างไว้ แต่ระบบไฟล์ปัจจุบันเปลี่ยนไปผูก `DA_SPI_Driver` และจอใช้ `HAL_SPI_Transmit()` แบบ polling การมี handler และเปิด NVIC ไว้จึงไม่ใช่หลักฐานว่าการอ่าน SD หรือส่งภาพใช้งาน DMA เหล่านี้จริง

## 6. ADC — การอ่านสัญญาณแอนะล็อก

ไม่พบ `MX_ADCx_Init()`, `HAL_ADC_Start()` หรือ `HAL_ADC_GetValue()` ในเส้นทางแอปพลิเคชันปัจจุบัน ปุ่มเกมอ่านเป็น HIGH/LOW ผ่าน GPIO จึงไม่ใช้ ADC และไม่มีหลักฐานของการอ่านแบตเตอรี่หรือ joystick แบบแอนะล็อก

หากต่อยอดให้ใช้ joystick หรือวัดแรงดันแบตเตอรี่ ADC จะเปลี่ยนแรงดันเป็นค่าดิจิทัลเพื่อนำไปคำนวณต่อ แต่เป็นข้อเสนอเพิ่มเติม สำหรับรายงานฉบับนี้ควรระบุว่าหัวข้อ ADC ยังไม่ถูกนำมาใช้โดยตรง

## 7. Timer — ฐานเวลาและการควบคุมรอบเกม

โปรเจกต์ใช้ SysTick ซึ่งเป็น timer ภายใน Cortex-M7 เป็นฐานเวลา ไม่พบการตั้ง TIMx ด้วย `HAL_TIM_Base_Start_IT()` ในแอปพลิเคชัน

`HAL_GetTick()` ใช้ตรวจ debounce 15 ms, มอเตอร์สั่น 100 ms, จำกัดการเรียกเสียงเอฟเฟกต์ซ้ำภายใน 70 ms และเว้นระยะ retry เปิด SD/เพลง 2000 ms ตัวเลขเหล่านี้เป็นเงื่อนไขจากซอฟต์แวร์ ไม่ได้หมายความว่ามี hardware timer แยกหนึ่งตัวต่อหนึ่งงาน

### การคำนวณ deltaTime ใน DogAlive_Run()

```c
uint64_t currentTime = SDL_GetTicks();
float deltaTime = (currentTime - lastTime) / 1000.0f;
lastTime = currentTime;
if (deltaTime > 1.0f)
    deltaTime = 1.0f;
```

`SDL_GetTicks()` ของพอร์ตนี้คืนค่าจาก `HAL_GetTick()` จึงแปลงเวลาจาก ms เป็นวินาทีก่อนใช้ปรับปรุงเกม โค้ดปัจจุบันจำกัด deltaTime ที่ 1 วินาที ไม่ใช่ 50 ms ตามเอกสารเก่าบางส่วน

ท้ายเฟรมตรวจเวลาที่ใช้ไปและหน่วงเฉพาะเวลาที่เหลือ:

```c
uint64_t frameElapsed = SDL_GetTicks() - currentTime;
if (frameElapsed < 16)
    SDL_Delay((uint32_t)(16 - frameElapsed));
```

การตั้งเป้าอย่างน้อยประมาณ 16 ms ต่อรอบไม่ได้รับประกัน 60 FPS เพราะการวาดภาพและอ่าน SD อาจใช้เวลานานกว่า โดย `SDL_Delay()` ที่เขียนสำหรับบอร์ดยังเรียก `DA_AudioPump()` ระหว่างรอ ช่วยให้เสียงได้รับการเติมข้อมูลต่อเนื่อง แต่เป็น busy-wait ไม่ใช่การพัก CPU แบบ sleep

## 8. PWM — ความแตกต่างจากการเปิดมอเตอร์ตามเวลา

ไม่พบ `HAL_TIM_PWM_Start()` หรือการตั้งค่า compare เพื่อสร้าง PWM ในโค้ดแอปพลิเคชัน มอเตอร์สั่นถูกเปิดเต็มช่วงประมาณ 100 ms แล้วปิดด้วย GPIO ส่วนเสียงออกทาง I2S และ DMA ไม่ได้สร้างด้วย PWM บน STM32

PWM คือสัญญาณที่สลับ HIGH/LOW ซ้ำด้วยความถี่ที่กำหนด และปรับ duty cycle เพื่อควบคุมค่าเฉลี่ยของกำลัง การเปิด HIGH ครั้งเดียวแล้วปิดหลังครบเวลา จึงควรเรียกว่า timed digital output หากต้องการปรับระดับแรงสั่นด้วย PWM ต้องเพิ่มการตั้ง timer/channel และวงจรขับที่เหมาะสม เป็นงานต่อยอดจากโค้ดปัจจุบัน

## 9. LCD และ SPI — การแสดงผลเกม

ไฟล์: `Core/Src/ili9341.c`, `Core/Src/spi.c`, `Core/Src/dogalive_platform.c`

### SDL_Init() และ ILI9341_Init()

`SDL_Init()` ของพอร์ต STM32 เรียก `ILI9341_Init()` และตั้งจอแนวนอนด้วย `ILI9341_Set_Rotation(SCREEN_HORIZONTAL_1)` ระหว่างเริ่มต้นลดความเร็ว SPI เป็น prescaler 128 แล้วคืนค่าที่ตั้งไว้สำหรับเล่นเกม ไดรเวอร์ปัจจุบันมี hardware reset ผ่าน PD13 โดยดึง RESET ต่ำแล้วคืนสูงพร้อมหน่วงเวลา

`MX_SPI1_Init()` ตั้ง SPI1 เป็น master, ส่งข้อมูล 8 บิต, MSB first, clock polarity LOW และ phase 1EDGE โดยตั้ง prescaler 8 ตาม APB2 108 MHz จะได้ clock SPI1 ตามค่าคอนฟิกประมาณ 13.5 MHz หลังคืนความเร็วเล่นเกม ค่านี้เป็นค่าคำนวณจากซอฟต์แวร์ ไม่ใช่ผลวัดด้วยเครื่องมือ

`ILI9341_Write_Command()` กำหนด D/C เป็น LOW เพื่อส่งคำสั่ง ส่วน `ILI9341_Write_Data()` กำหนด D/C เป็น HIGH เพื่อส่งข้อมูล โดยขา CS ใช้เลือกอุปกรณ์ก่อนการรับส่ง

### SDL_RenderPresent() — ส่งเฉพาะส่วนของภาพที่เปลี่ยน

ระบบเก็บภาพแบบ RGB565 ใน `framebuffer[320*240]` ใช้ RAM 153,600 ไบต์ แล้วแบ่งเป็น tile ขนาด 16×16 รวม 20×15 หรือ 300 tile คำนวณ hash ของแต่ละ tile เพื่อเปรียบเทียบกับเฟรมก่อนหน้า หากเป็นเฟรมแรกหรือ hash เปลี่ยนจะคัดลอกข้อมูลแล้วส่ง:

```c
ILI9341_Draw_RGB565(tx*16, ty*16, 16, 16, tile);
hashes[index] = hash;
lcd_changed_tiles++;
lcd_pixel_bytes += sizeof(tile);
```

หนึ่ง tile มีข้อมูลพิกเซล 512 ไบต์ การส่งเฉพาะ tile ที่เปลี่ยนช่วยลดปริมาณข้อมูลเมื่อภาพเปลี่ยนเพียงบางส่วน และทุกจบแถว tile จะเรียก `DA_AudioPump()` เพื่อบริการเสียง ตัวแปร `lcd_present_ms`, `lcd_frame_ms`, `lcd_changed_tiles` และ `lcd_pixel_bytes` ช่วยดูภาระการแสดงผลผ่าน debugger

วิธีตรวจด้วย hash มีโอกาสชนกันได้ในทางหลักการ จึงไม่ใช่การเปรียบเทียบพิกเซลทุกตัวกับเฟรมเก่าแบบตรง ๆ

### ILI9341_Draw_RGB565()

ฟังก์ชันตั้งพื้นที่แสดงผลด้วย `ILI9341_Set_Address()` แล้วแปลงข้อมูลสี 16 บิตให้ส่งไบต์สูงก่อนและไบต์ต่ำตาม จากนั้นส่งผ่าน `LCD_Transmit()` ซึ่งเรียก `HAL_SPI_Transmit()` แบบ polling จึงใช้ CPU รอการส่ง ไม่ได้ใช้ SPI DMA ในเส้นทางนี้ แม้โปรเจกต์จะมีการตั้ง DMA ของ SPI1 ไว้

RGB565 ใช้แดง 5 บิต เขียว 6 บิต และน้ำเงิน 5 บิต ทำให้หนึ่งพิกเซลใช้ 2 ไบต์ เหมาะกับข้อจำกัด RAM และแบนด์วิดท์ของไมโครคอนโทรลเลอร์

## 10. ระบบ SD, I2S และ DMA เสียง

### ระบบไฟล์และ SD ผ่าน SPI

`MX_FATFS_Init()` ใน `FATFS/App/fatfs.c` ยกเลิกไดรเวอร์เดิมและผูกไดรเวอร์ใหม่:

```c
FATFS_UnLinkDriver(SDPath);
retSD = FATFS_LinkDriver(&DA_SPI_Driver, SDPath);
```

ดังนั้นเส้นทางอ่านไฟล์ปัจจุบันใช้ `Core/Src/dogalive_sd_spi.c` ซึ่งแชร์ SPI1 กับ LCD และเลือก SD ด้วย PA4 ส่วนจอใช้ PD14 ฟังก์ชัน `begin()` ปลด CS ของจอ เก็บความเร็ว SPI เดิมแล้วตั้งความเร็วสำหรับ SD ส่วน `end()` ปลด SD และคืนค่า SPI ก่อนให้จอทำงานต่อ

ระหว่างเริ่มต้น SD ใช้การสร้างสัญญาณด้วย GPIO เพื่อให้ clock ต่ำพอ แล้วกลับใช้ hardware SPI สำหรับรับข้อมูล การอ่านบล็อกอยู่ใน `read_blocks()` ซึ่งใช้ CMD17 และบล็อกขนาด 512 ไบต์ ไดรเวอร์นี้อ่านอย่างเดียว โดย `write_blocks()` คืน `RES_WRPRT`

แม้ `main()` ยังเรียก `MX_SDMMC1_SD_Init()` อยู่ แต่การผูก FatFs ปัจจุบันใช้ SPI การอธิบายว่าระบบอ่านเพลงด้วย SDMMC 4-bit ตาม README เก่าจึงไม่ตรงกับซอร์สที่ตรวจ

### DA_AudioInit(), DA_AudioPump() และ fill_half()

`DA_AudioInit()` ล้างบัฟเฟอร์ก่อนเริ่มส่งเสียง:

```c
HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)dma_buffer, HALF*2);
```

DMA ถูกตั้งเป็น circular mode จึงอ่านบัฟเฟอร์วนซ้ำโดยไม่ต้องเริ่มส่งใหม่ทุกครั้ง บัฟเฟอร์แบ่งเป็นสองครึ่ง แต่ละครึ่งมี 4096 ค่าชนิด int16_t หรือ 8192 ไบต์ รวมสองครึ่ง 16,384 ไบต์ เมื่อส่งครึ่งหนึ่งแล้ว foreground สามารถเตรียมข้อมูลใหม่ในครึ่งที่ไม่ได้กำลังส่ง

`DA_AudioPump()` ตรวจ flag และเรียก `fill_half()` เพื่ออ่านเพลงจากไฟล์ ผสมเอฟเฟกต์ได้สูงสุด 3 voice และจำกัดผลรวมให้อยู่ในช่วง -32768 ถึง 32767 ด้วย `saturate()` ก่อนคัดลอกกลับไปบัฟเฟอร์ DMA มีการตรวจตำแหน่ง DMA เพื่อหลีกเลี่ยงการเขียนครึ่งที่กำลังส่งหรือใกล้ถึงเวลาสลับ

บัฟเฟอร์กำหนด section `.dma_audio` และ alignment 32 ไบต์ เพื่อให้จัดลงหน่วยความจำที่ DMA เข้าถึงได้ตาม linker script ไม่วางใน DTCM ที่ DMA ชุดนี้อ่านไม่ได้ ใน `main()` เปิดเฉพาะ instruction cache; หากแก้ไปเปิด data cache ภายหลัง ต้องพิจารณาความสอดคล้องข้อมูลระหว่าง cache กับ DMA เพิ่มเติม

## 11. DogAlive_Run() — การรวมระบบเป็นเกม

ไฟล์: `Core/Inc/dogalive/src/main.c` ซึ่งถูก include ผ่าน `Core/Src/game.c`

ฟังก์ชันเตรียมจอ renderer, texture, ผู้เล่น ศัตรู ด่าน และระบบเสียง แล้วเข้าสู่ `while (running)` แต่ละรอบประกอบด้วยการอ่านเวลา รับ event เปลี่ยนสถานะเกม ปรับปรุงการเล่น วาดฉากและ UI เรียก `DA_Feedback()` ตรวจผลกระทบต่อผู้เล่น และเรียก `SDL_RenderPresent()` เพื่อส่งภาพ

แม้ชื่อฟังก์ชันหลายตัวขึ้นต้นด้วย SDL แต่ในพอร์ตนี้มี implementation เชื่อมกับ STM32 ใน `dogalive_platform.c` เช่น `SDL_GetTicks()` ใช้ HAL และ `SDL_RenderPresent()` ส่งภาพไป ILI9341 จึงช่วยให้ตรรกะเกมใช้รูปแบบเดิมร่วมกับฮาร์ดแวร์บอร์ดได้

## 12. Error_Handler() — หยุดระบบเมื่อเริ่มต้นผิดพลาด

```c
void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
```

เมื่อการตั้ง clock หรือ peripheral ล้มเหลว ฟังก์ชันนี้ปิด interrupt และวนค้างเพื่อหยุดการทำงานต่อ การปิด interrupt ทำให้ SysTick และ DMA callback หยุดด้วย จึงเหมาะเป็นจุดวาง breakpoint เพื่อตรวจสาเหตุระหว่างพัฒนา แต่โค้ดนี้ยังไม่มีขั้นตอน recovery หรือแจ้งผู้ใช้ด้วย LED/UART

## แหล่งอ้างอิงโค้ดสำหรับประกอบรายงาน

- `D:/watt/cube/gameboy/Core/Src/main.c` — เริ่มต้นระบบและ clock
- `D:/watt/cube/gameboy/Core/Inc/main.h` และ `Core/Src/gpio.c` — ขาและโหมด GPIO
- `D:/watt/cube/gameboy/Core/Src/stm32f7xx_it.c` และ `Core/Src/dma.c` — ISR และ NVIC
- `D:/watt/cube/gameboy/Core/Src/dogalive_platform.c` — ปุ่ม เวลา มอเตอร์ และ framebuffer
- `D:/watt/cube/gameboy/Core/Src/ili9341.c` และ `Core/Src/spi.c` — LCD และ SPI
- `D:/watt/cube/gameboy/Core/Src/dogalive_audio.c` และ `Core/Src/i2s.c` — เสียงและ DMA
- `D:/watt/cube/gameboy/Core/Src/dogalive_sd_spi.c` และ `FATFS/App/fatfs.c` — SD SPI และ FatFs
- `D:/watt/cube/gameboy/Core/Inc/dogalive/src/main.c` — ลูปเกม

เอกสารนี้จัดทำจากการตรวจอ่านซอร์สโค้ด ไม่ใช่ผลทดสอบบนบอร์ด และไม่ได้แก้ไข firmware ตัวอย่างโค้ดคัดเฉพาะส่วนสำคัญ โดยบางส่วนจัดรูปแบบให้อ่านง่ายขึ้น คำอธิบายหัวข้อที่ยังไม่ใช้งานแยกจากสิ่งที่มีจริงเพื่อให้รายงานสอดคล้องกับการพัฒนาในปัจจุบัน

