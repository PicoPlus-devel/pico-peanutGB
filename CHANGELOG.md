# CHANGELOG

**v0.19** adds a graphical menu to the RP2350 boards, with the box art and details of the selected game beside the list, settings that open over the running game, three color themes and a splash screen with a tune. The metadata pack has new bezels.

# General Info

Besides HDMI, LCD screens are supported, starting with the Fruit Jam Touch Deck and the PicoPocket handhelds.

[Binaries for each configuration and PCB design are at the end of this page](#downloads___).

[See the setup section in the pico-infonesPlus readme for how to install and wire up](https://github.com/PicoPlus-devel/pico-infonesPlus#setup)

# v0.19 Release notes

## What's new

Boards with an RP2350 (such as the Raspberry Pi Pico 2) have a new, graphical menu. The buttons work as before. Boards with an RP2040 keep the text menu.

![The graphical menu: list of games, game information, settings during a game and splash screen](https://github.com/PicoPlus-devel/pico-peanutGB/raw/master/assets/screenshots/menu.png)

- **Game list.** The box art, genre, year, developer, rating and number of players of the selected game are shown beside the list. This needs the [metadata pack](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/GBMetadata.zip) on the SD card; without it, a QR code leads to the download. With *Box art in list* turned off in the settings menu, the list uses the full width of the screen.
- **Game information.** START shows the box art with the full description, which can now be scrolled.
- **Settings.** The settings are grouped, with switches and sliders. During a game they open over the game, which remains visible behind them. The recently played games, the controller test, USB drive mode, messages and the progress screen have the same look.
- **No SAVE button.** The graphical menu saves changed settings when the settings are closed. *UNDO* takes the changes back, and *DEFAULT* restores the default values.
- **Themes.** Choose Dark, Light or NES grey with Theme in the settings menu. This replaces the two settings for the text and background color; colors chosen before are no longer used.
- **Splash screen.** A new splash screen, with games playing on both Game Boys, a short 8-bit tune and a small firework. *Startup tune* in the settings menu turns it off.
- **Button clicks.** The menu can click when a button is pressed. Turn it on with *Button clicks* in the settings menu.
- **New bezels.** The [metadata pack](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/GBMetadata.zip) has new bezels for all games. They show the game in the screen of a Game Boy or Game Boy Color, with sharper artwork that fills the whole screen around it. To get them, download the pack again and copy it over the old one on the SD card. Set *Border* to *Game-Specific* to see them.
- **Bezels for picture size 3x and Fit** (boards with HSTX video, and LCD screens on RP2350 boards). The narrow space beside a game at these sizes now shows a bezel that fits there: the artwork of the game's bezel, without the logos that were cut off, or the front of a Game Boy or Game Boy Color from the set that Gavin Knight made for 4:3 screens. On LCD screens this space was black.
- **The border can be turned off.** *Border* in the settings menu has a new choice, *Off*.

The settings menu also has a new option *Reboot*, on all boards. *System info*, in the graphical menu, shows the version, the board configuration, the available space on the SD card, in flash memory, in SRAM and in PSRAM, and a QR code with the link to GitHub.

See [Graphical menu](https://github.com/PicoPlus-devel/pico-peanutGB/blob/master/README.md#graphical-menu-rp2350).

## Fixes

- **Xbox One and Xbox 360 controllers.** The menu showed the names of the A and B buttons the wrong way round.
- **Quit game and Reset game** in the settings menu no longer react to LEFT and RIGHT, only to the play button. This applies to all boards.
- **Boards with PSRAM:** after quitting a 4 MB game, that game and other games of this size were missing from the list until the next restart.
- The message for a game that does not fit in flash memory showed wrong numbers.
- **Boards with an RP2040 and more than 2 MB of flash memory, such as the Waveshare RP2040-PiZero:** the emulator stopped while it wrote a large game to flash memory.
- **RP2040 with HDMI: no more red flicker during a game.** Busy games, such as Kirby's Dream Land, showed red bands and dropped to about 40 frames per second at times.
- RP2040 with HDMI: no more red flashes in the menu, when a game starts, when the settings menu opens during a game, or when the screen saver starts.
- RP2040: on the game information screen, the texts of a game without box art were printed over each other.
- RP2040: the screen saver skips a picture that is too large for the memory. The emulator stopped on it before.
- PicoPocket: the speaker no longer pops when sound starts and stops.
- PicoPocket with a Pico 2: the sound no longer drops out for a moment every few seconds.
- RP2350 boards: the sound of a WAV file played in the menu no longer has a very short gap every six seconds.
- PicoPocket: the controller test in the settings menu shows the built-in buttons, and SELECT + UP leaves it. Before, it did not react and the board had to be switched off.
- LCD screens on RP2350 boards: the border no longer appears at another size for a moment when a game starts.
- RP2040: on the game information screen, the text beside the box art lines up with the text below it, and a description that is too long ends with "...".
- The screen saver never showed about one in sixteen of the box art pictures.
- After games had been removed from the SD card, the game list sometimes showed unreadable characters.
- When the board was reset while it read the SD card, the card was sometimes not found until the next reset.

# v0.18 Release notes

## What's new

- **Adafruit Fruit Jam Touch Deck.** The emulator now runs on an Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display instead of a monitor. Picture size works on the display as well, and games start at the Fit size. Sound comes from the speaker or the headphone jack of the Fruit Jam. See [Fruit Jam Touch Deck](https://github.com/PicoPlus-devel/pico-peanutGB#fruit-jam-touch-deck).
- **PicoPocket and PicoPocket Royale.** The emulator now runs on these handhelds, with a Raspberry Pi Pico 2 or a Raspberry Pi Pico (Game Boy games only), using their own display, buttons and speaker. If the colors look wrong, switch on Invert Colors in the settings menu. See [PicoPocket and PicoPocket Royale](https://github.com/PicoPlus-devel/pico-peanutGB/blob/main/README.md#picopocket-and-picopocket-royale).
- **USB controllers.** A USB controller that briefly stopped responding stayed unresponsive until it was plugged in again. It now recovers by itself.
- **Button layout.** New *Button Layout* setting, as in pico-infonesPlus. With SNES, a controller with four face buttons plays the Game Boy's B and A on its left and bottom button (SNES: Y and B). NES, the default, keeps the buttons of a USB controller as they were. A SNES controller on the GPIO port now follows the setting as well; with NES it uses B and A, like a USB controller.
- **Volume.** *Fruit Jam Volume Control* in the settings menu is now called *Volume* and also sets the level of the PicoPocket handhelds and the audio jack of the Olimex RP2040-PICO-PC. A short tune plays while it is selected, so you can hear the level. START + LEFT/RIGHT changes it during a game, as on the Fruit Jam.

# previous changes

See [HISTORY.md](https://github.com/PicoPlus-devel/pico-peanutGB/blob/master/HISTORY.md)


<a name="downloads___"></a>
## Downloads by configuration

Binaries for each configuration are listed below. Binaries for Pico(2) also work for Pico(2)-w. No blinking led however on the -w boards.
For some configurations risc-v binaries are available. It is recommended however to use the arm binaries. 

### Standalone boards

| Board | Binary | Readme | |
|:--|:--|:--|:--|
| Adafruit Metro RP2350 | [PicoPeanutGB_AdafruitMetroRP2350_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitMetroRP2350_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#adafruit-metro-rp2350) | |
| Adafruit Fruit Jam | [PicoPeanutGB_AdafruitFruitJam_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitFruitJam_arm_piousb.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#adafruit-fruit-jam)| |
| Adafruit Fruit Jam with the Fruit Jam Touch Deck | [PicoPeanutGB_AdafruitFruitJamTouchDeck_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitFruitJamTouchDeck_arm_piousb.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#fruit-jam-touch-deck)| |
| PicoPocket and PicoPocket Royale with a Pico 2 | [PicoPeanutGB_PicoPocket_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PicoPocket_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#picopocket-and-picopocket-royale) |  |
| PicoPocket and PicoPocket Royale with a Pico **(RP2040, DMG only)** | [PicoPeanutGB_PicoPocketRP2040_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PicoPocketRP2040_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#picopocket-and-picopocket-royale) |  |
| Waveshare RP2350-PiZero | [PicoPeanutGB_WaveShareRP2350PiZero_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_WaveShareRP2350PiZero_arm_piousb.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#waveshare-rp2040rp2350-pizero-development-board)| [3-D Printed case](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#3d-printed-case-for-rp2040rp2350-pizero) |
| [SpotPear HDMI](https://spotpear.com/index/product/detail/id/1207.html) | [PicoPeanutGB_SpotpearHDMI_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_SpotpearHDMI_pico2_arm.uf2) | — | |
| Adafruit Feather RP2040 DVI **(RP2040, DMG only)** | [PicoPeanutGB_AdafruitFeatherDVI_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitFeatherDVI_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#adafruit-feather-rp2040-with-dvi-hdmi-output-port-setup) | |
| Waveshare RP2040-PiZero **(RP2040, DMG only)** | [PicoPeanutGB_WaveShareRP2040PiZero_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_WaveShareRP2040PiZero_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#waveshare-rp2040rp2350-pizero-development-board)| [3-D Printed case](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#3d-printed-case-for-rp2040rp2350-pizero) |

### Breadboard

| Board | Binary | Readme |
|:--|:--|:--|
| Pico 2 | [PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard) |
| Pico 2 W | [PicoPeanutGB_AdafruitDVISD_pico2_w_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico2_w_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard) |
| Pimoroni Pico Plus 2 | [PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard) |
| Pico **(RP2040, DMG only)** | [PicoPeanutGB_AdafruitDVISD_pico_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-with-adafruit-hardware-and-breadboard) |


### PCB Pico2

| Board | Binary | Readme |
|:--|:--|:--|
| Pico 2 | [PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico2_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#picones-pcb) |
| Pico 2 W | [PicoPeanutGB_AdafruitDVISD_pico2_w_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico2_w_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#picones-pcb) |
| Pico **(RP2040, DMG only)** | [PicoPeanutGB_AdafruitDVISD_pico_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_AdafruitDVISD_pico_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-peanutGB#picones-pcb) |

PCB with NES controller ports: [pico_nesPCB_v2.6.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/pico_nesPCB_v2.6.zip)

PCB with SNES controller ports: [pico_nesPCB_v2.8_SNES_PORTS.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/pico_nesPCB_v2.8_SNES_PORTS.zip)

3D-printed case designs for PCB:

[https://www.thingiverse.com/thing:6689537](https://www.thingiverse.com/thing:6689537). 
For the latest two player PCB 2.0, you need:

- Top_v2.0_with_Bootsel_Button.stl. This allows for software upgrades without removing the cover. (*)
- Base_v2.0.stl
- Power_Switch.stl.
(*) in case you don't want to access the bootsel button on the Pico, you can choose Top_v2.0.stl

### PCB WS RP2350-Zero (PCB required)

| Board | Binary | Readme |
|:--|:--|:--|
| Waveshare RP2350-Zero | [PicoPeanutGB_WaveShareRP2350ZeroWithPCB_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_WaveShareRP2350ZeroWithPCB_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#pcb-with-waveshare-rp2040rp2350-zero) |

PCB: [Gerber_PicoNES_Mini_PCB_v2.0.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/Gerber_PicoNES_Mini_PCB_v2.0.zip)

3D-printed case designs for PCB WS2XX0-Zero:
[https://www.thingiverse.com/thing:7041536](https://www.thingiverse.com/thing:7041536)

### PCB Waveshare RP2350-USBA with PCB
[Binary](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_WaveShare2350USBA_arm_piousb.uf2)

PCB: [Gerber_PicoNES_Micro_v1.2.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/Gerber_PicoNES_Micro_v1.2.zip)

[Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#pcb-with-waveshare-rp2350-usb-a)

[Build guide](https://www.instructables.com/PicoNES-RaspberryPi-Pico-Based-NES-Emulator/)


### Pimoroni Pico DV

| Board | Binary | Readme |
|:--|:--| :--|
| Pico 2/Pico 2 w | [PicoPeanutGB_PimoroniDVI_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PimoroniDVI_pico2_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-for-pimoroni-pico-dv-demo-base) |
| Pimoroni Pico Plus 2 | [PicoPeanutGB_PimoroniDVI_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PimoroniDVI_pico2_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-for-pimoroni-pico-dv-demo-base) |
| Pico **(RP2040, DMG only)** | [PicoPeanutGB_PimoroniDVI_pico_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PimoroniDVI_pico_arm.uf2) | [Readme](https://github.com/PicoPlus-devel/pico-infonesPlus/blob/main/README.md#raspberry-pi-pico-or-pico-2-setup-for-pimoroni-pico-dv-demo-base) |

> [!NOTE]
> On Pico W and Pico2 W, the CYW43 driver (used only for blinking the onboard LED) causes a DMA conflict with I2S audio on the Pimoroni Pico DV Demo Base, leading to emulator lock-ups. For now, no Pico W or Pico2 W binaries are provided; please use the Pico or Pico2 binaries instead.

### Murmulator M1

For more info about the Murmulator see this website: https://murmulator.ru/ and [#150](https://github.com/PicoPlus-devel/pico-infonesPlus/issues/150)

| Board | Binary |
|:--|:--|
| Pico 2/Pico 2 w | [PicoPeanutGB_MurmulatorM1_pico2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_MurmulatorM1_pico2_arm.uf2) |

### Murmulator M2

For more info about the Murmulator see this website: https://murmulator.ru/ and [#150](https://github.com/PicoPlus-devel/pico-infonesPlus/issues/150)

| Board | Binary |
|:--|:--|
| Pico/Pico w | [PicoPeanutGB_MurmulatorM2_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_MurmulatorM2_arm.uf2) |

### Olimex RP2040-PICO-PC

| Board | Binary |
|:--|:--|
| Pico 2 | [PicoPeanutGB_OlimexPicoPC_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_OlimexPicoPC_arm.uf2) |

There is no Pico 2 W binary for this board.

### Pico Computer 3

For more info about the Pico Computer 3 see https://github.com/UKTailwind/Pico-Computer-3

| Board | Binary |
|:--|:--|
| Pico Computer 3 (PC3) | [PicoPeanutGB_PicoComputer3_arm.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_PicoComputer3_arm.uf2) |

### PCB Waveshare RP2350-PiZero

For more info about this PCB, designed by Liu Szuping, see [PCB with Waveshare RP2350-PiZero](https://github.com/PicoPlus-devel/pico-infonesPlus#pcb-with-waveshare-rp2350-pizero). The PCB design is not yet available.

| Board | Binary |
|:--|:--|
| Waveshare RP2350-PiZero (*) | [PicoPeanutGB_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/PicoPeanutGB_WaveShareRP2350PiZeroLiuPCB_arm_piousb.uf2) |

This binary is only for the RP2350-PiZero on this PCB.

(*) If you fitted this board with PSRAM and it has a non-Winbond flash chip, apply the [flash_config fix](https://github.com/PicoPlus-devel/pico-infonesPlus#psram-with-a-non-winbond-flash-chip) before flashing the emulator.

### Other downloads

- Metadata: [GBMetadata.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/GBMetadata.zip)


Extract the zip file to the root folder of the SD card. Select a game in the menu and press START to show more information and box art. Works for most official released games. Screensaver shows floating random cover art.

- PCB Gerber files. Upload the zip file unchanged to a PCB manufacturer. See the [PCB README](https://github.com/PicoPlus-devel/pico_shared/blob/main/PCB/README.md) for parts lists and build instructions.
  - PicoNES v2.6, NES controller ports: [pico_nesPCB_v2.6.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/pico_nesPCB_v2.6.zip)
  - PicoNES v2.8, SNES controller ports: [pico_nesPCB_v2.8_SNES_PORTS.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/pico_nesPCB_v2.8_SNES_PORTS.zip)
  - PicoNES Mini (Waveshare RP2350-Zero): [Gerber_PicoNES_Mini_PCB_v2.0.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/Gerber_PicoNES_Mini_PCB_v2.0.zip)
  - PicoNES Micro (Waveshare RP2350-USB-A): [Gerber_PicoNES_Micro_v1.2.zip](https://github.com/PicoPlus-devel/pico-peanutGB/releases/latest/download/Gerber_PicoNES_Micro_v1.2.zip)
