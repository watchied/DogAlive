# STM32 mixed audio update — 2026-10-18

Copy the complete `D:\watt\cube\gameboy\SDCard\DOGALIVE` folder to the root of a FAT32 microSD card. Keep these names:

```
DOGALIVE/BOSS.PCM
DOGALIVE/ENDING.PCM
DOGALIVE/SFX/000.PCM ... 092.PCM
```

Music is stereo signed 16-bit little-endian at 43831 Hz; effects are mono at that same rate. The export uses the PC game's recorded overrides and original synthesized fallbacks. Normal slash, charged slash and parry are included. The mixer supports three concurrent effects plus music and duplicates mono effects to both I2S channels. Original PC files are unchanged.

## Wiring

| Device pin | STM32 |
|---|---|
| SD CS | PA4 |
| SD SCK | PA5 (shared with LCD) |
| SD MOSI/DI | PA7 (shared with LCD) |
| SD MISO/DO | PA6 |
| LCD CS | PD14 (separate from SD CS) |
| MAX98357A BCLK | PB13 |
| MAX98357A LRC/WS | PB12 |
| MAX98357A DIN | PB15 |
| Grounds | Common GND |

The amplifier must have appropriate power and its SD/EN input must not hold it in shutdown. Connect the speaker across the amplifier's speaker outputs, not a speaker output to ground. Check the breakout's own power/enable labels.

The firmware uses Philips I2S and 16-bit data in 32-bit slots. See [MAX98357A documentation](https://www.analog.com/en/products/max98357a.html). The read-only SD SPI driver follows the initialization sequence described in [Elm-Chan's MMC/SD guide](https://elm-chan.org/docs/mmc/mmc_e.html).

## Implementation and verification

- FATFS selects `DA_SPI_Driver` in its retained user block; the old SDMMC driver is no longer the mounted storage driver. Generated SDMMC configuration is retained but does not read the card.
- SD and LCD transactions run in the foreground with separate chip selects. SD restores the display SPI clock after transactions. Initial SD clocks use slow GPIO SPI because APB2/256 exceeds 400 kHz.
- PA4 is configured high before display initialization and is also recorded in the IOC.
- The 16 KiB DMA buffer is explicitly placed at 0x2007C000. Normal RAM/stack ends below this reserved area. Data cache remains disabled; instruction cache is unchanged.
- Host mixer regression checks cover music + effects, stereo duplication, saturation, EOF, pause and active DMA-half protection.
- Hardware SD reads, signal quality, amplifier output and real-time underruns still require an on-board test. The software build alone does not confirm audible output.

Debugger variables: `dogalive_sd_error`, `dogalive_audio_error` (FatFS result), `dogalive_sfx_error`, `dogalive_audio_hal_error`, `dogalive_sfx_played`, `dogalive_audio_underruns`.

Run the newly built game in CubeIDE, copy the sound folder to the card, and start the game. Effects should play during gameplay; boss music is selected during the boss encounter. If silent, report the debugger variables above.

Use `export_sfx.py` to refresh sound assets. `prepare.py` applies the audio hooks for future game-source updates. Do not rerun the one-time `install_audio.py` over an already patched project.
