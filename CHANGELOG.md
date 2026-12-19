# CHANGELOG

**v0.18** adds support for the Adafruit Fruit Jam Touch Deck and the PicoPocket handhelds and a *Button Layout* setting, extends the volume setting to more boards, and lets USB controllers recover by themselves when they briefly stop responding.

# General Info

Besides HDMI, LCD screens are supported, starting with the Fruit Jam Touch Deck and the PicoPocket handhelds.

[Binaries for each configuration and PCB design are at the end of this page](#downloads___).

[See the setup section in the pico-infonesPlus readme for how to install and wire up](https://github.com/PicoPlus-devel/pico-infonesPlus#setup)

# v0.18 Release notes

## What's new

- **Adafruit Fruit Jam Touch Deck.** The emulator now runs on an Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562) display instead of a monitor. Picture size works on the display as well, and games start at the Fit size. Sound comes from the speaker or the headphone jack of the Fruit Jam. See [Fruit Jam Touch Deck](https://github.com/PicoPlus-devel/pico-peanutGB#fruit-jam-touch-deck).
- **PicoPocket and PicoPocket Royale.** The emulator now runs on these handhelds, with a Raspberry Pi Pico 2 or a Raspberry Pi Pico (Game Boy games only), using their own display, buttons and speaker. If the colors look wrong, switch on Invert Colors in the settings menu. See [PicoPocket and PicoPocket Royale](https://github.com/PicoPlus-devel/pico-peanutGB/blob/main/README.md#picopocket-and-picopocket-royale).
- **USB controllers.** A USB controller that briefly stopped responding stayed unresponsive until it was plugged in again. It now recovers by itself.
- **Button layout.** New *Button Layout* setting, as in pico-infonesPlus. With SNES, a controller with four face buttons plays the Game Boy's B and A on its left and bottom button (SNES: Y and B). NES, the default, keeps the buttons of a USB controller as they were. A SNES controller on the GPIO port now follows the setting as well; with NES it uses B and A, like a USB controller.
- **Volume.** *Fruit Jam Volume Control* in the settings menu is now called *Volume* and also sets the level of the PicoPocket handhelds and the audio jack of the Olimex RP2040-PICO-PC. A short tune plays while it is selected, so you can hear the level. START + LEFT/RIGHT changes it during a game, as on the Fruit Jam.

# v0.17.1 Release notes

## Fixes

- **Boards with a Raspberry Pi Pico (RP2040):** the picture could freeze, for example when the screen saver started.

# v0.17 Release notes

## What's new

- **Picture size.** On boards with HSTX video, the Game Boy picture can now be shown larger: 3x, with the border still around it, or Fit, which fills the height of the screen. Choose it under Picture size in the settings menu, or press START + UP or START + DOWN during a game. Other boards are unchanged.

# previous changes

See [HISTORY.md](https://github.com/PicoPlus-devel/pico-peanutGB/blob/main/HISTORY.md)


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




