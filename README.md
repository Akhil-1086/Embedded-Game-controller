# Treasure Arcade

Treasure Arcade is a portrait game collection for a Raspberry Pi Pico 2 and a 240×320 SPI TFT using an ILI9341-compatible controller. It includes Treasure Quest, Snake, and Bounce.

## Hardware wiring

| Pico GPIO | Connection |
|---|---|
| GP2–GP7 | UP, DOWN, LEFT, RIGHT, ACTION, MENU buttons, respectively |
| GP15 | Passive buzzer PWM signal |
| GP16 / GP17 | SPI0 MISO / display CS |
| GP18 / GP19 | SPI0 SCK / MOSI |
| GP20 / GP21 / GP22 | Display D/C / RESET / BACKLIGHT |

Connect each button between its GPIO and GND. The firmware enables internal pull-ups and reads a button as pressed when its pin is low. Connect all grounds together.

Check the exact TFT board before powering it. Some breakouts accept 5 V on VCC and include level shifting; bare display modules may require regulated 3.3 V and 3.3 V logic. GP22 should drive only a backlight input whose current is within the GPIO limit; use a transistor/current driver when required. Use a suitable transistor driver for a buzzer that draws more current than a GPIO can safely supply. The SPI clock is set to 40 MHz; lower `DISPLAY_SPI_BAUD_HZ` in `include/hardware_config.h` if the module or wiring is unreliable. Backlight polarity may differ by module. CMake selects the driver with `TQ_DISPLAY_DRIVER`; a different controller can implement the `include/display.h` interface and be selected with `-DTQ_DISPLAY_DRIVER=path/to/driver.c`.

## Build

Install Raspberry Pi Pico SDK 2.3 or newer, CMake, Ninja, and the ARM GNU toolchain. SDK 2.3+ supplies the `pico_low_power` component used for dormant GPIO wake ([official SDK header](https://github.com/raspberrypi/pico-sdk/blob/master/src/rp2_common/pico_low_power/include/pico/low_power.h)). In PowerShell, point `PICO_SDK_PATH` at the SDK checkout, then run:

```powershell
cd "C:\path\to\treasure-arcade"
$env:PICO_SDK_PATH = "C:\path\to\pico-sdk"
cmake -S . -B build -G Ninja -DPICO_BOARD=pico2
cmake --build build --parallel
```

The build produces `build\treasure_quest.uf2` and a linker map at `build\treasure_quest.map`. The UF2 and map are useful for checking flash and SRAM usage. The score store reserves the final 4 KiB sector of flash. The default assumes a 2 MiB Pico flash chip; change `-DTQ_FLASH_SIZE_BYTES=...` at configure time if your board has a different capacity. Confirm the firmware image ends before the reserved score sector.

## Flash

1. Hold **BOOTSEL** while connecting the Pico to the computer over USB. It appears as the `RPI-RP2` drive.
2. Copy the generated UF2 to that drive, replacing `E:` with the drive letter shown on your computer:

   ```powershell
   Copy-Item .\build\treasure_quest.uf2 E:\
   ```

3. The Pico reboots and starts the game. To update it, repeat the BOOTSEL and copy steps.

## Controls and goal

- The game picker offers Treasure Quest, Snake, and Bounce. Selecting a game opens its menu before play; MENU opens the same menu while playing, with Continue, New Game, Music, Sleep, Best Scores, Settings, and Back.
- In Snake, choose one of three levels before playing. Use the arrows to steer, collect normal food for 10 points, and catch the timed bonus fruit for 50 points. ACTION restarts after a crash.
- Bounce is a small red-ball platform adventure: use LEFT/RIGHT to roll, UP to jump, and ACTION to inflate or deflate. Collect every ring to open the exit; avoid spikes, use checkpoints, and MENU opens the game menu.
- Best scores for Treasure Quest, Snake, and Bounce are saved in flash and shown during play and on the Best Scores page. Treasure Quest coins stay silent; diamonds, Snake food/fruit, and Bounce collectibles use short buzzer beeps.
- In Treasure Quest, arrows move/select, ACTION activates, and MENU opens the game menu. Choose Continue to return to the current run or Back to return to the picker.
- Live FPS is shown during gameplay. The optional debug overlay in Settings also shows render/display timing and transferred pixels.
- Treasure Quest still has three levels, collectibles, doors, traps, an enemy, high scores, sound, pause, and sleep. Sleep turns off the backlight and enters dormant mode; release ACTION, then press ACTION to wake.
- The enemy now detects the player by distance and line of sight, remembers the last seen position briefly, and uses shortest-path search around walls. It gets faster and more alert on each level; later maps also have additional traps.
- Snake has three selectable layouts with increasing obstacle density. A bonus fruit appears after every third regular food and expires after seven seconds.
- Bounce has three compact tile levels with rings, an exit gate, spikes, checkpoints, water, size pumps, and breakable blocks. The small ball floats in water; the large ball breaks blocks. It is drawn directly into the framebuffer and uses no external engine or assets.

Continue resumes an in-memory run during the current powered session. Best scores for all three games are stored in the reserved flash sector when a run ends or you open its game menu.

## Implementation and memory

Gameplay and input run on Core 0 at a 60 Hz target. Core 1 owns the ILI9341 SPI DMA transfer. Two RGB565 buffers are used: the rendered frame and a copy of the last displayed frame. The display worker compares them and sends only changed row spans when that is faster than a full-screen update. The extra buffer requires a Pico 2 (RP2350); the current build does not fit an RP2040's SRAM.

All three games can use partial updates to approach 60 displayed FPS. At 40 MHz, a full 240×320 RGB565 frame takes about 31 ms before command overhead, making about 32 full frames per second the theoretical ceiling. The on-screen FPS readout and optional debug overlay report the actual rate on the target display. Reduce `DISPLAY_SPI_BAUD_HZ` if the panel or wiring shows artifacts.

## Hardware check

After flashing, check the game picker, play all three games, and verify Treasure Quest movement, collectibles, doors, enemy pursuit, pause, high scores, and sleep/wake. Check Snake's level selection, obstacle layouts, regular food, and bonus fruit. In Bounce, try the rings, exit, size switching, breakable blocks, water, spikes, and checkpoint. Check each button separately and confirm the buzzer driver stays within its electrical limits. The actual FPS depends on the display module and wiring, so watch the in-game readout.

## Phase checklist

- [x] Phase 1: Pico SDK/CMake setup, display init, GPIO buttons, buzzer PWM, graphics bring-up screen.
- [x] Phase 2: RGB565 framebuffer, primitives, text, transparent animated sprite sheets, tile renderer, SPI DMA, timing/FPS overlay.
- [x] Phase 3: Main menu, player movement, three tilemaps, wall/door collision.
- [x] Phase 4: Diamonds, coins, keys/doors, enemy, traps, scoring, level progression, pause, game over, victory, high scores.
- [x] Phase 5: Core 0/Core 1 ownership and DMA synchronization, flash high score, sound effects, dormant sleep/wake.
- [x] Phase 6: Portrait layout and game picker with Snake.
- [x] Phase 7: 60 Hz update target, dirty-row display transfers, live FPS history and timing analysis.
- [x] Phase 8: Add a third portrait game, Bounce, and give Snake three selectable obstacle levels plus bonus fruit.
- [ ] Phase 9: Hardware validation, measured performance, SPI tuning, button reliability, DMA/flash stress, long-run stability.

The game changes need the Pico 2, attached display and controls, and long-run checks on the target hardware. The source includes live measurements, but actual stability and FPS results must be gathered on the device.
