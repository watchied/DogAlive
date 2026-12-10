# DogAlive — Complete Program Flowchart

Based on the STM32CubeIDE source in `D:/watt/cube/gameboy`, reviewed 26 October 2026. The main flow and expanded subprocesses below describe the implemented firmware. Interrupt paths run asynchronously to foreground execution. Arrows represent program control or event notification, not electrical wiring.

## Main program

```mermaid
flowchart TD
    A([Power on / Reset]) --> B[Configure MPU; initialize HAL and SysTick; enable instruction cache]
    B --> C[Configure system clock: 216 MHz]
    C --> D[Initialize GPIO, DMA, I2S2, SPI1, SDMMC configuration and FatFs]
    D --> E[Bind FatFs to custom SD SPI driver; initialize SD chip select]
    E --> F[Enter DogAlive_Run]
    F --> G[Initialize LCD and renderer; create textures and story assets]
    G --> H{Required graphics resources ready?}
    H -- No --> X[Log error; release resources created so far; return failure]
    H -- Yes --> I[Reset player, enemies and stage; set state to MENU; initialize audio systems]
    I --> J[Record current time; set running true]
    J --> K{running?}
    K -- Yes --> L[Calculate elapsed time; cap at 1 second; clear shoot request]
    L --> M[[Process queued input events — expanded below]]
    M --> N[Read held keys; update bow input or clear disallowed actions]
    N --> O[Split simulation into ceil of elapsed time / 20 ms; at least one step]
    O --> P[[Run simulation steps — expanded below]]
    P --> Q[Update boss music, ending music and sound effects]
    Q --> R[Render applicable world, actors, effects, story, HUD and menus]
    R --> S[DA_Feedback: start or stop vibration according to HP and game state]
    S --> T[[SDL_RenderPresent: send changed LCD tiles]]
    T --> U{Frame elapsed less than 16 ms?}
    U -- Yes --> V[Wait remaining time with SDL_Delay; service audio while waiting]
    U -- No --> K
    V --> K
    K -- No --> W[Close audio and story resources; destroy textures and renderer; return]
    X --> Y[main fallback loop: HAL_Delay 16 ms]
    W --> Y
    Y --> Y
    C -. Critical HAL configuration failure .-> Z[Error_Handler: disable interrupts]
    D -. Critical HAL initialization failure .-> Z
    Z --> Z2([Remain in infinite error loop])
```

Audio initialization errors are logged; they do not follow the required-graphics failure branch. The normal game loop is inside `DogAlive_Run`, not the fallback loop in `main`. A target minimum 16 ms frame interval does not guarantee 60 FPS.

## Input processing and game states

```mermaid
flowchart TD
    A([Begin event processing]) --> B{SDL_PollEvent returns an event?}
    B -- No --> END([Continue to held-key processing])
    B -- Yes --> C{Event type?}
    C -- Quit --> D[Set running false]
    C -- Focus lost --> E[Cancel charging and bow input; clear shoot request]
    C -- B released during eligible gameplay --> F[BowInput_Release: determine shot or item action]
    C -- Nonrepeated key down --> G[Check directional double tap and sprint eligibility]
    C -- Other --> B
    D --> B
    E --> B
    F --> B
    G --> H{Level menu open?}
    H -- Yes --> I[Handle level-menu key; clear bow and shoot request; reset frame delta]
    I --> B
    H -- No --> J{A during normal gameplay and room interaction succeeds?}
    J -- Yes --> K[Perform room interaction; open level menu when near checkpoint]
    K --> B
    J -- No --> L[On eligible B press: record bow press time]
    L --> M{Current state and key?}
    M -- MENU and any accepted key down --> NEW[Reset game; begin opening story; enter PLAYING]
    M -- OVER and OnOff --> RES[Respawn; reset story and bow input; enter PLAYING]
    M -- PAUSED / OVER / VICTORY and A --> NEW
    M -- PLAYING and OnOff --> PAUSE[Cancel charge and bow input; enter PAUSED]
    M -- PAUSED and OnOff --> PLAY[Enter PLAYING; reset frame delta]
    M -- PAUSED / OVER / VICTORY and Select --> MENU[Enter MENU]
    M -- Otherwise --> B
    NEW --> B
    RES --> B
    PAUSE --> B
    PLAY --> B
    MENU --> B
```

OnOff is mapped to Enter, A to Space, B to J, and Select to M. OnOff is an application control; this flow does not implement board power disconnection. A quit event clears `running`; remaining work in the current iteration can finish before the loop exits.

## Gameplay simulation

```mermaid
flowchart TD
    A([Begin next simulation step]) --> B{PLAYING and level menu closed?}
    B -- Yes --> C[Story_Update]
    C --> D{Story locks gameplay?}
    D -- Yes --> E[Clear shots and bow input; reset projectiles; update story-related parry timer]
    D -- No --> F[Update invincibility, hit flash, collision grace and room timers]
    F --> G{Player HP greater than zero?}
    G -- Yes --> H[Update movement, sprint, melee and potion state]
    H --> I[Resolve room obstacles and player bounds]
    I --> J[Resolve melee, arrows and projectile updates; recharge ammunition]
    J --> K{Shot or item requested and input focused?}
    K -- Yes --> L[Use selected potion or fire projectile]
    K -- No --> M
    L --> M{Enemy updates allowed by story / rescue state?}
    G -- No --> M
    M -- Yes --> N[Update enemies and enemy projectiles]
    M -- No --> O
    N --> O{Coffin boss dead in normal story?}
    O -- Yes --> P[Enter return-home story; enable walking-only mode; clear projectiles]
    O -- No --> Q
    P --> Q{Player HP equals zero?}
    Q -- Yes --> R[Stop movement and attacks; clear projectiles; advance death animation]
    Q -- No --> S
    R --> S[Update running effects, story collision and soul collection]
    S --> T[Stage_Update: room transitions and progression]
    T --> U{Stage changed?}
    U -- Yes --> V[Reset bow input]
    U -- No --> W
    V --> W{Stage complete outside return story?}
    W -- Yes --> WIN[Set VICTORY]
    W -- No --> DEATH
    WIN --> DEATH{Death animation finished?}
    DEATH -- Yes --> OVER[Set GAME_OVER]
    DEATH -- No --> CLEAR
    OVER --> CLEAR[Clear one-shot shoot request]
    B -- No --> CLEAR
    E --> CLEAR
    CLEAR --> NEXT{More steps and still PLAYING with level menu closed?}
    NEXT -- Yes --> A
    NEXT -- No --> EXIT([Restore frame delta; continue to audio and rendering])
```

Story progression is grouped under `Story_Update`; combat and room functions are grouped by their role. This view covers the main-loop decisions rather than every enemy's internal animation state.

## LCD presentation

```mermaid
flowchart TD
    A([SDL_RenderPresent]) --> B[Record timing; reset transfer counters]
    B --> C[Select next tile from 20 by 15 grid]
    C --> D[Compute hash for 16 by 16 RGB565 pixels]
    D --> E{First frame or hash changed?}
    E -- Yes --> F[Copy tile into temporary 512-byte buffer]
    F --> G[ILI9341_Draw_RGB565: set rectangle and transmit high byte first via polling SPI1]
    G --> H[Store hash; update changed-tile and byte counters]
    E -- No --> I
    H --> I{End of tile row?}
    I -- Yes --> J[DA_AudioPump]
    I -- No --> K
    J --> K{More tiles?}
    K -- Yes --> C
    K -- No --> L[Mark hashes valid; record presentation duration]
    L --> M([Return to game loop])
```

The framebuffer is 320 by 240 RGB565 pixels and occupies 153,600 bytes. Display transfer is polling-based, despite generated SPI1 DMA configuration being present.

## SysTick interrupt: input and vibration

```mermaid
flowchart TD
    A([SysTick interrupt — nominally every 1 ms]) --> B[SysTick_Handler: HAL_IncTick]
    B --> C[DA_InputTick]
    C --> D{Input ready?}
    D -- No --> RET([Return from interrupt])
    D -- Yes --> E{Vibration deadline reached?}
    E -- Yes --> F[Set vibration GPIO LOW; clear deadline]
    E -- No --> G
    F --> G[Select next of eight buttons; read active-low GPIO]
    G --> H{Raw state changed?}
    H -- Yes --> I[Store raw state and transition time]
    H -- No --> J
    I --> J{Different from stable state and unchanged for at least 15 ms?}
    J -- Yes --> K{Event queue has space?}
    K -- Yes --> L[Accept stable state; enqueue timestamped press or release; memory barrier; publish index]
    K -- No --> M
    J -- No --> M{More buttons?}
    L --> M
    M -- Yes --> G
    M -- No --> RET
```

The queue has 32 slots with capacity for 31 pending events. If full, this iteration does not accept the transition; a later sample may retry while the condition persists. `DA_Feedback` in the foreground activates vibration on damage and sets a 250 ms deadline in the current code.

## Audio interrupt and foreground servicing

```mermaid
flowchart TD
    INIT([DA_AudioInit]) --> ZERO[Clear DMA buffer and refill flags]
    ZERO --> START[HAL_I2S_Transmit_DMA in circular mode]
    START --> OK{Start successful?}
    OK -- No --> ERR[Record HAL error; return failure]
    OK -- Yes --> RUN[DMA streams audio buffer to I2S2]
    RUN --> IRQ([DMA half-transfer or transfer-complete event])
    IRQ --> ISR[DMA1_Stream4_IRQHandler]
    ISR --> HAL[HAL_DMA_IRQHandler with hdma_spi2_tx]
    HAL --> CB{Completed half?}
    CB -- First --> HALF[HAL_I2S_TxHalfCpltCallback: complete 0]
    CB -- Second --> FULL[HAL_I2S_TxCpltCallback: complete 1]
    HALF --> SILENCE[Clear consumed half to silence]
    FULL --> SILENCE
    SILENCE --> PENDING{Previous refill still pending?}
    PENDING -- Yes --> COUNT[Increment underrun counter]
    PENDING -- No --> FLAG
    COUNT --> FLAG[Set refill bit; return from interrupt]
    FLAG -. DMA continues independently .-> RUN
    FLAG -. Shared refill flag .-> CHECK

    PUMP([Foreground calls DA_AudioPump]) --> GUARD{Already busy or audio not started?}
    GUARD -- Yes --> RETURN([Return])
    GUARD -- No --> OPEN[Set busy; open queued music / SFX when needed; mount SD with retry]
    OPEN --> CHECK[For each half: briefly mask interrupts; read and clear refill bit; restore prior interrupt mask]
    CHECK --> NEED{Refill needed?}
    NEED -- Yes --> READ[fill_half: zero mix; read music; loop music at EOF; mix up to three SFX voices]
    READ --> SAT[Clamp mixed samples to signed 16-bit range]
    SAT --> SAFE{Target half inactive and DMA boundary sufficiently far away?}
    SAFE -- Yes --> COPY[Copy mix to DMA buffer half]
    SAFE -- No --> UNDER[Increment underrun counter; skip copy]
    NEED -- No --> NEXT
    COPY --> NEXT{More halves?}
    UNDER --> NEXT
    NEXT -- Yes --> CHECK
    NEXT -- No --> DONE[Clear busy]
    DONE --> RETURN
```

DMA has priority 0 and SysTick priority 15. Audio callbacks clear samples and set flags; file access and mixing occur in the foreground. The DMA buffer contains two halves of 4096 signed 16-bit values, totalling 16,384 bytes. `DA_AudioPump` is serviced during event polling, LCD presentation, software delays and audio selection.

## SD file access

```mermaid
flowchart TD
    A([FatFs mount / open / read request]) --> B[DA_SPI_Driver selected by MX_FATFS_Init]
    B --> C{Card initialized?}
    C -- No --> D[Set SD CS; deselect LCD; save SPI speed]
    D --> E[Generate slow startup clocks using GPIO; send CMD0 and card initialization commands]
    E --> F{Initialization successful?}
    F -- No --> FAIL[Record status / error; restore SPI; return failure]
    F -- Yes --> G[Restore hardware SPI; record card addressing mode]
    G --> H
    C -- Yes --> H[For read request: deselect LCD; save and set SD SPI speed]
    H --> I[Send CMD17 for requested sector]
    I --> J{Valid response and data token within timeout?}
    J -- No --> FAIL2[Record read error]
    J -- Yes --> K[Receive 512 bytes through SPI1; consume CRC bytes]
    K --> L{More sectors?}
    L -- Yes --> I
    L -- No --> END[Release SD CS; restore SPI configuration; return result]
    FAIL2 --> END
```

This is a logical overview of mount/read behavior; command helpers contain additional bounded waits and card-type checks. The driver is read-only. LCD and SD transactions occur in the foreground with separate chip selects. SDMMC initialization and handlers remain generated in the project but are not the FatFs file-transfer path shown here.

## Source map

| Flow | Source under D:/watt/cube/gameboy |
|---|---|
| Startup and fatal error handling | Core/Src/main.c |
| Game loop, state changes, simulation and drawing | Core/Inc/dogalive/src/main.c |
| Input, vibration, time adapter and tile renderer | Core/Src/dogalive_platform.c |
| SysTick and DMA ISR dispatch | Core/Src/stm32f7xx_it.c |
| NVIC priorities | Core/Src/dma.c and gameboy.ioc |
| Audio mixing, refill logic and I2S callbacks | Core/Src/dogalive_audio.c |
| LCD commands and pixel transfers | Core/Src/ili9341.c |
| FatFs binding and SD reads | FATFS/App/fatfs.c and Core/Src/dogalive_sd_spi.c |

ADC, PWM, UART and dedicated status LED operations are not part of these implemented flows. Source inspection does not establish hardware test results.
