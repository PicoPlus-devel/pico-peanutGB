/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/divider.h"
#include "hardware/clocks.h"
#include "hardware/vreg.h"
#include "hardware/watchdog.h"
#include "ff.h"
#include "tusb.h"
#include "gamepad.h"
#include "gpio_gamepad.h"
#include "pwm_audio.h"
#include "menu.h"
#include "nespad.h"
#include "wiipad.h"
#include "FrensHelpers.h"
// pico-bootLoader attract mode may start this application with a random game from here
// (bootloader builds only, see pico_shared/attract.h).
FRENS_ATTRACT_DIRS("/roms/GB");
#include "settings.h"
#include "FrensFonts.h"
#include "menu_settings.h"
#include "mytypes.h"
#include "gb.h"
#include "vumeter.h"
#ifndef CPUKFREQKHZ
// #define CPUKFREQKHZ 266000
#define CPUKFREQKHZ 252000
#endif

// Visibility configuration for options menu (Game Boy specific)
// 1 = show option line, 0 = hide. Options not listed here default to 0.
const int8_t g_settings_visibility_gb[MOPT_COUNT] = {
    [MOPT_EXIT_GAME]               = 0,                    // Exit Game, or back to menu. Always visible when in-game.
    [MOPT_RESET_GAME]              = 0,                    // Reset Game
    [MOPT_REBOOT_TO_LOADER]        = BOOTLOADER_BUILD,     // Return to emuLoader picker (only when built for the loader)
    // -1, not 0: the in-game menu force-shows Exit Game, Reset Game and Save /
    // Restore State whatever this array says, so 0 only hides a row in the file
    // browser. This port has no save-state implementation at all, so the row has
    // to be suppressed outright, which is what -1 does.
    [MOPT_SAVE_RESTORE_STATE]      = -1,                   // Save / Restore State
    [MOPT_SCREENMODE]              = 1,                    // Screen Mode
    [MOPT_SCANLINES]               = 0,                    // Scanlines toggle (superseded by Screen Mode)
    [MOPT_SCANLINE_TYPE]           = HSTX,                 // Scanline Type (HSTX only)
    [MOPT_FPS_OVERLAY]             = 1,                    // FPS Overlay
    [MOPT_AUDIO_ENABLE]            = 0,                    // Audio Enable
    [MOPT_FRAMESKIP]               = 0,                    // Frame Skip
    [MOPT_DISPLAY_MODE]            = HSTX && ENABLEDVI,    // Display Mode (HDMI or DVI, only when HSTX is enabled, because non-HSTX builds always use HDMI)
    [MOPT_EXTERNAL_AUDIO]          = EXT_AUDIO_IS_ENABLED, // External Audio
    [MOPT_FONT_COLOR]              = 1,                    // Font Color
    [MOPT_FONT_BACK_COLOR]         = 1,                    // Font Back Color
    [MOPT_FRUITJAM_VUMETER]        = ENABLE_VU_METER,      // VU Meter
    [MOPT_VOLUME_CONTROL]          = FRENS_VOLUME_CONTROL, // Volume (DAC or PWM output)
    [MOPT_DMG_PALETTE]             = 1,                    // DMG Palette
    [MOPT_BORDER_MODE]             = 1,                    // Border Mode (Super Game Boy style borders)
    [MOPT_RAPID_FIRE_ON_A]         = 0,                    // Rapid Fire on A
    [MOPT_RAPID_FIRE_ON_B]         = 0,                    // Rapid Fire on B
    [MOPT_AUTO_INSERT_FDS_DISK_A]  = 0,                    // Auto Insert Disk A (NES only)
    [MOPT_AUTO_SWAP_FDS_DISK]      = 0,                    // Auto Swap FDS (NES only)
    [MOPT_FDS_DISK_SWAP]           = 0,                    // FDS Disk Swap (NES only)
    [MOPT_OVERCLOCK]               = 0,                    // Overclock (CPU high clock toggle)
    [MOPT_FM_AUDIO]                = 0,                    // YM2413 FM (SMS only)
    [MOPT_ENTER_BOOTSEL_MODE]      = 1,                    // Enter bootsel mode
    [MOPT_CONTROLLER_TEST]         = 1,                    // Controller Test
    // Recent Games is rom-browser only and menu.cpp forces it visible on >= 0.
    // Set to -1 to hide it.
    [MOPT_RECENT_GAMES]            = 1,                    // Recent Games
    [MOPT_USB_DRIVE_MODE]          = 0,                    // USB Drive Mode (menu.cpp force-shows this in the rom browser)
    [MOPT_CASSETTE]                = 0,                    // Cassette (TI-99/4A only)
    [MOPT_DISK]                    = 0,                    // Disk (TI-99/4A only)
    [MOPT_SERIAL_KEYBOARD]         = 0,                    // Serial keyboard (TI-99/4A only)
    [MOPT_SPRITE_LIMIT]            = 0,                    // Sprite Limit (NES only)
    [MOPT_MENU_OVERSCAN]           = 0,                    // Overscan in menu (menu.cpp force-shows this below the menu colors)
    [MOPT_GENESIS_PAD]             = 0,                    // Genesis pad type (Genesis only)
    [MOPT_NES_PALETTE]             = 0,                    // Palette (NES only)
    [MOPT_BUTTON_LAYOUT]           = 1,                    // NES or SNES: B and A on a SNES pad's B and A, or its Y and B
};
const uint8_t g_available_screen_modes_gb[] = {
        0,   // SCANLINE_8_7,
        0,  // NOSCANLINE_8_7,
        1,  // SCANLINE_1_1,
        1   //NOSCANLINE_1_1
};

extern const unsigned char EmuOverlay_444[];
extern const unsigned char EmuOverlay_555[];
#if HSTX && HSTX_ZOOM
#include "side_bezel.h"
extern "C" const side_bezel_t SideBezelGB, SideBezelGBC;
#endif
char *romName;
bool showSettings = false;
bool isFatalError = false;

static uint32_t start_tick_us = 0;
static uint32_t fps = 0;
static char fpsString[3] = "00";
#define fpsfgcolor 0;     // black
#define fpsbgcolor 0xFFF; // white

#define MARGINTOP (24 * 2)
#define MARGINBOTTOM (24 * 2)

#define LEFTMARGIN 80
#define FPSLEFTMARGIN 40
// Picture size (Normal / 3x / Fit): the HSTX scan-out magnifies the picture (HSTX_ZOOM); the RP2040
// LCD's line engine stretches its columns (LCD_LINES_VIEW_ZOOM) and gets the lines it repeats.
#if (HSTX && HSTX_ZOOM) || FRENS_LCD_LINES
#define GB_ZOOM 1
#else
#define GB_ZOOM 0
#endif
#if GB_ZOOM
// With the picture magnified (applyZoom) the frame rate moves into the bezel
// left of it: Fit leaves columns 0..25 of the framebuffer visible there. The LCD
// (FRENS_LCD) gets that part once, not with every frame, so there it goes into
// the top left corner of the picture: lcd_draw_line() draws the digits after the
// pixels of the line.
#if FRENS_LCD
#define FPSLEFTMARGIN_ZOOMED (LEFTMARGIN + 8)
#else
#define FPSLEFTMARGIN_ZOOMED 8
#endif
static int fpsLeftMargin = FPSLEFTMARGIN;
#else
static constexpr int fpsLeftMargin = FPSLEFTMARGIN;
#endif

#define FPSSTART (((MARGINTOP + 7) / 8) * 8)
#define FPSEND ((FPSSTART) + 8)

static bool reset = false;
static bool resetGame = false;
#ifndef NORENDER
#define NORENDER 0 // 0 is render frames in emulation loop
#endif

// RP2040 with PicoDVI: a picture of the console in memory during a game (startStream)
#define GB_OWN_PICTURE (FRENS_VIDEO_PICODVI && !FRENS_VIDEO_FB_RUNTIME && !NORENDER)
#define GB_COLUMNS 160
#define GB_LINES 144

constexpr uint32_t CPUFreqKHz = CPUKFREQKHZ; // 252000;
Frens::Video::Line currentLine_{}; // the line being drawn (px: its first pixel)
#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
// Cached Wii pad state updated once per frame in ProcessAfterFrameIsRendered()
static uint16_t wiipad_raw_cached = 0;
#endif
void loadoverlay()
{
    if (!Frens::isFrameBufferUsed())
    {
        return;
    }
    char CRC[9];
    static const char *borderdirs = "ABCDEFGHIJKLMNOPQRSTUVWY";
    static char PATH[FF_MAX_LFN + 1];
    static char CHOSEN[FF_MAX_LFN + 1];
    char *overlay =
#if !HSTX
        (char *)EmuOverlay_444;
#else
        (char *)EmuOverlay_555;
#endif
    ;
#if HSTX && HSTX_ZOOM
    // beside a magnified picture, in place of overlay
    const side_bezel_t *sideBezel = emu_is_color_game() ? &SideBezelGBC : &SideBezelGB;
#else
    const struct side_bezel *sideBezel = nullptr;
#endif
    int fldIndex;
    if (settings.flags.borderMode == FrensSettings::NOBORDER)
    {
        Frens::clearOverLay();
        return;
    }
    if (settings.flags.borderMode == FrensSettings::DEFAULTBORDER)
    {
        Frens::loadOverLay(nullptr, overlay, sideBezel);
        return;
    }

    if (settings.flags.borderMode == FrensSettings::THEMEDBORDER)
    {
        snprintf(CRC, sizeof(CRC), "%08X", Frens::getCrcOfLoadedRom());
        snprintf(CHOSEN, (FF_MAX_LFN + 1) * sizeof(char), "/metadata/GB/Images/Bezels/%c/%s%s", CRC[0], CRC, FILEXTFORSEARCH);
        printf("Loading bezel: %s\n", CHOSEN);
    }
    else
    {
        fldIndex = (rand() % strlen(borderdirs));
        snprintf(PATH, (FF_MAX_LFN + 1) * sizeof(char), "/metadata/GB/Images/Borders/%c", borderdirs[fldIndex]);
        printf("Scanning random folder: %s\n", PATH);
        FRESULT fr = Frens::pick_random_file_fullpath(PATH, CHOSEN, (FF_MAX_LFN + 1) * sizeof(char));
        if (fr != FR_OK)
        {
            printf("Failed to pick random file from %s: %d\n", PATH, fr);
            Frens::loadOverLay(nullptr, overlay, sideBezel);
            return;
        }
    }
    Frens::loadOverLay(CHOSEN, overlay, sideBezel);
}
#if GB_ZOOM
// ---------------------------------------------------------------------------
// Picture size (HSTX boards and the RP2040 LCD): Normal, 3x or Fit.
//
// The HSTX scan-out magnifies the 160x144 picture where it already is in the
// framebuffer (hstx_setZoom, pico_shared/drivers/pico_hdmi/hstx_zoom.h), so no
// buffer is added and the drawing code stays as it is. 3x shows every Game Boy
// pixel on 3x3 screen pixels (480x432) with the bezel around it; Fit fills the
// screen height (534x480, pixels 3 or 4 wide) with the bezel left and right.
// On the RP2040 LCD (FRENS_LCD_LINES) the line engine stretches the 160 columns
// (LCD_LINES_VIEW_ZOOM) and infogb_plot_line() sends a line to one or two rows:
// 240x216 and 266x240 on the 320x240 screen, without a bezel.
// The zoom is off while a menu is shown, as the menus draw at the normal layout.
//
// A row of the settings menu (menuSetEmulatorOptions) and START+UP / START+DOWN
// change it. It is kept in a file of its own as "name=value" lines, so the
// shared settings file stays as it is. Like the other hotkeys, START+UP/DOWN do
// not write to the card at once: the choice is saved when the settings menu
// opens and when the game ends.
// ---------------------------------------------------------------------------
#define GB_SETTINGS_FILE "/settings_GBx.dat"
#define GB_LCD_WIDTH 160
#define GB_LCD_HEIGHT 144
static const char *const zoomNames[] = {"Normal", "3x", "Fit"};
#if FRENS_LCD_LINES
// On the 320x240 LCD, half the HDMI sizes: 3x (480x432) is 240x216, Fit (533x480) 266x240.
static const struct
{
    uint8_t num, den;
} zoomScale[] = {{1, 1}, {3, 2}, {5, 3}};
#define ZOOM_CHOICES ((int)(sizeof(zoomScale) / sizeof(zoomScale[0])))
// The rows the picture takes: GB line g starts at row lcdZoomTop + lcdZoomRow[g] (applyZoom).
static uint8_t lcdZoomRow[GB_LCD_HEIGHT + 1];
static int lcdZoomTop = MARGINTOP;
#else
static const int zoomModes[] = {HSTX_ZOOM_OFF, HSTX_ZOOM_3X, HSTX_ZOOM_10_3};
#define ZOOM_CHOICES ((int)(sizeof(zoomModes) / sizeof(zoomModes[0])))
#endif
// Without a file, and what DEFAULT in the settings menu selects: Normal on HDMI, Fit on the
// Touch Deck's small LCD (FRENS_LCD), where only Fit gives the picture the whole screen height.
#if FRENS_LCD
#define ZOOM_DEFAULT 2 // Fit
#else
#define ZOOM_DEFAULT 0 // Normal
#endif
static int zoomChoice = ZOOM_DEFAULT;      // index into zoomModes
static int zoomChoiceSaved = ZOOM_DEFAULT; // what the file holds

static void gb_settings_save()
{
    if (zoomChoice == zoomChoiceSaved)
    {
        return;
    }
    char text[32];
    int n = snprintf(text, sizeof(text), "zoom=%d\n", zoomChoice);
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL)); // too large for the stack, below the menu
    UINT bw;
    if (f_open(fil, GB_SETTINGS_FILE, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK)
    {
        if (f_write(fil, text, n, &bw) == FR_OK && bw == (UINT)n)
        {
            zoomChoiceSaved = zoomChoice;
        }
        f_close(fil);
    }
    Frens::f_free(fil);
}

static void gb_settings_load()
{
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    char text[128];
    UINT n = 0;
    if (f_open(fil, GB_SETTINGS_FILE, FA_READ) != FR_OK)
    {
        Frens::f_free(fil);
        return;
    }
    f_read(fil, text, sizeof(text) - 1, &n);
    f_close(fil);
    Frens::f_free(fil);
    text[n] = 0;
    // By hand rather than with sscanf, which would pull in newlib's scanf and
    // locale: about 20 KB of flash and 364 bytes of SRAM for one digit.
    for (char *line = text; *line;)
    {
        if (strncmp(line, "zoom=", 5) == 0 && line[5] >= '0' && line[5] < '0' + ZOOM_CHOICES &&
            (line[6] == 0 || line[6] == '\r' || line[6] == '\n'))
        {
            zoomChoice = line[5] - '0';
        }
        line += strcspn(line, "\n"); // to the next line
        if (*line)
        {
            line++;
        }
    }
    zoomChoiceSaved = zoomChoice;
}

// The picture magnified as chosen (on), or at the normal layout (off: a menu)
#if FRENS_LCD_LINES
static void applyZoom(bool on)
{
    const int c = on ? zoomChoice : 0;
    const int num = zoomScale[c].num, den = zoomScale[c].den;
    const int w = GB_LCD_WIDTH * num / den, h = GB_LCD_HEIGHT * num / den;
    // Core0 makes the lines; the engine takes the new view at its next frame.
    for (int g = 0; g <= GB_LCD_HEIGHT; g++)
        lcdZoomRow[g] = (uint8_t)((g * num + den - 1) / den);
    lcdZoomTop = c == 0 ? MARGINTOP : (LCD_LINES_HEIGHT - h) / 2;
    if (c == 0)
    {
        lcd_lines_set_margins(MARGINTOP, MARGINBOTTOM);
        lcd_lines_set_view(LCD_LINES_VIEW_ORIGINAL);
    }
    else
    {
        lcd_lines_set_zoom(LEFTMARGIN, GB_LCD_WIDTH, w);
        lcd_lines_set_margins(lcdZoomTop, LCD_LINES_HEIGHT - lcdZoomTop - h);
        lcd_lines_set_view(LCD_LINES_VIEW_ZOOM);
    }
    if (on)
        printf("Picture size: %s (%dx%d)\n", zoomNames[zoomChoice], w, h);
    else
        printf("Picture size: Normal for the menu (%s kept)\n", zoomNames[zoomChoice]);
    fpsLeftMargin = c == 0 ? FPSLEFTMARGIN : FPSLEFTMARGIN_ZOOMED;
}
#else
static void applyZoom(bool on)
{
    int mode = on ? zoomModes[zoomChoice] : HSTX_ZOOM_OFF;
    if (!hstx_setZoom(mode, LEFTMARGIN, MARGINTOP, GB_LCD_WIDTH, GB_LCD_HEIGHT))
    {
        printf("Picture size %s does not fit, shown as Normal\n", zoomNames[zoomChoice]);
        mode = HSTX_ZOOM_OFF;
    }
    else if (on)
    {
        printf("Picture size: %s\n", zoomNames[zoomChoice]);
    }
    else
    {
        printf("Picture size: Normal for the menu (%s kept)\n", zoomNames[zoomChoice]);
    }
    fpsLeftMargin = mode == HSTX_ZOOM_OFF ? FPSLEFTMARGIN : FPSLEFTMARGIN_ZOOMED;
}
#endif

static int opt_zoom_get(void)
{
    return zoomChoice;
}

// SAVE in the settings menu. A running game picks it up when the menu closes.
static void opt_zoom_set(int choice)
{
    zoomChoice = choice;
    gb_settings_save();
}

static const MenuEmulatorOption gbOptions[] = {
    {"Picture size", "Normal, 3x or Fit (Start+Up/Down)", ZOOM_CHOICES, zoomNames, ZOOM_DEFAULT, opt_zoom_get,
     opt_zoom_set},
};
#endif
// ---------------------------------------------------------------------------
// Audio output
//
// Every sink consumes exactly 44100 stereo frames per second, and the HDMI/DVI
// signal is exactly 60.000 Hz (25.2MHz / (800*525)), so 735 frames per video
// frame is the equilibrium rate. The emulator is not paced at 60 Hz though --
// hstx_paceFrame() targets 59.8261 Hz and waits two vsyncs roughly once every
// 344 frames -- so a fixed count drifts. Instead of tracking the pacer's
// constant, the count is nudged against the sink's own fill level, which
// self-corrects for pacing, clock drift and 59.94 vs 60.00 sinks alike.
//
// Previously the emulator produced a fixed 738 samples per frame:
//   - HSTX and DVI pushed all 738 unresampled (~44152/s), so the ring climbed
//     to HSTX_AUDIO_DI_HIGH_WATERMARK and dropped 4-sample packets from then on;
//   - I2S resampled 738->735 assuming exactly 60.00fps (~43972/s), so its ring
//     starved and the DMA stalled and restarted every few seconds.
// Both are audible as periodic ticks once the buffer reaches its limit.
//
// With the count correct at the source, the linear-interpolation resampler that
// used to sit in the I2S path is gone: the APU is asked for exactly the number
// of samples wanted, which is both cheaper and cleaner than interpolating.
// ---------------------------------------------------------------------------
#define AUDIO_BASE_SAMPLES_PER_FRAME 735
#define AUDIO_RATE_TRIM_MAX 8   // clamped so budget stays <= AUDIO_FRAME_MAX_SAMPLES
#define AUDIO_RATE_TRIM_SCALE 32

// Proportional trim towards `target`, both in stereo frames.
static inline int audioBudgetFor(int level, int target)
{
    int adj = (target - level) / AUDIO_RATE_TRIM_SCALE;
    if (adj > AUDIO_RATE_TRIM_MAX)
        adj = AUDIO_RATE_TRIM_MAX;
    else if (adj < -AUDIO_RATE_TRIM_MAX)
        adj = -AUDIO_RATE_TRIM_MAX;
    return AUDIO_BASE_SAMPLES_PER_FRAME + adj;
}

#if FRENS_LCD_LINES
// The RP2040 LCD: its PWM output, the DAC, or nothing (lcd_lines_audio_*). Same level as DVI.
static inline int audioBudgetLcd()
{
    return audioBudgetFor(lcd_lines_audio_level(), lcd_lines_audio_target());
}

static inline void audioPushLcd(const uint32_t *samples, int count)
{
    for (int i = 0; i < count; ++i)
    {
        uint32_t packed = samples[i];
        int16_t l = static_cast<int16_t>(packed >> 16);
        int16_t r = static_cast<int16_t>(packed & 0xFFFF);
        lcd_lines_audio_push(l >> 2, r >> 2);
    }
}
#elif !HSTX
static inline int audioBudgetDVI()
{
    auto &ring = dvi_->getAudioRingBuffer();
    int capacity = (int)ring.getBufferSize();
    int level = capacity - (int)ring.getFullWritableSize() - 1;
    return audioBudgetFor(level, capacity / 2);
}

static inline void audioPushDVI(const uint32_t *samples, int count)
{
    int i = 0;
    while (i < count)
    {
        auto &ring = dvi_->getAudioRingBuffer();
        int writable = (int)ring.getWritableSize();
        if (!writable)
            return; // no space, drop remaining (should not happen once locked)
        int n = std::min(count - i, writable);
        auto p = ring.getWritePointer();
        for (int j = 0; j < n; ++j)
        {
            uint32_t packed = samples[i + j];
            int16_t l = static_cast<int16_t>(packed >> 16);
            int16_t r = static_cast<int16_t>(packed & 0xFFFF);
            *p++ = {(int16_t)(l >> 2), (int16_t)(r >> 2)};
        }
        ring.advanceWritePointer(n);
        i += n;
    }
}
#else
static inline int audioBudgetHSTX()
{
#if FRENS_LCD && PWM_AUDIO_IS_ENABLED
    return audioBudgetFor(pwm_audio_queued_frames(), PWM_AUDIO_TARGET_FRAMES);
#else
    // The DI ring holds DI_RING_BUFFER_SIZE (256) packets of 4 samples;
    // hstx_push_audio_sample() discards a batch once the level reaches
    // HSTX_AUDIO_DI_HIGH_WATERMARK (200 packets). Hold ~64 packets, ~5.8ms.
    int level = (int)hstx_di_queue_get_level() * 4;
    return audioBudgetFor(level, 64 * 4);
#endif
}

static inline void audioPushHSTX(const uint32_t *samples, int count)
{
    for (int i = 0; i < count; ++i)
    {
        uint32_t packed = samples[i];
        int16_t l = static_cast<int16_t>(packed >> 16);
        int16_t r = static_cast<int16_t>(packed & 0xFFFF);
#if ENABLE_VU_METER
        if (settings.flags.enableVUMeter)
        {
            addSampleToVUMeter(l);
        }
#endif
        hstx_push_audio_sample(l >> 2, r >> 2);
    }
}
#endif

#if EXT_AUDIO_IS_ENABLED
#ifndef I2S_AUDIO_RING_SIZE
#define I2S_AUDIO_RING_SIZE 1024
#endif
static inline int audioBudgetI2S()
{
    int level = I2S_AUDIO_RING_SIZE - 1 - EXT_AUDIO_GET_FREE();
    return audioBudgetFor(level, I2S_AUDIO_RING_SIZE / 2);
}

// Gain: either a shift (fast) or a Q15 multiplier (define AUDIO_OUTPUT_GAIN_Q15).
#ifndef AUDIO_OUTPUT_GAIN_SHIFT
#define AUDIO_OUTPUT_GAIN_SHIFT 2 // ~ /4, matches the DVI and HSTX paths
#endif

static inline void audioPushI2S(const uint32_t *samples, int count)
{
    // Gentle DC blocker: y[n] = x[n] - x[n-1] + a*y[n-1], a ~ 0.99976 in Q15
    // (corner ~1.7Hz at 44.1kHz). State persists across frames and slices.
    struct DcBlockState
    {
        int32_t yl = 0;
        int32_t yr = 0;
        int16_t xl_prev = 0;
        int16_t xr_prev = 0;
    };
    static DcBlockState dcState{};
    constexpr int32_t kDcCoeffQ15 = 32760;

    auto dc_block = [](int16_t x, int16_t &x_prev, int32_t &y_prev) -> int16_t
    {
        int32_t y = (int32_t)x - (int32_t)x_prev + (int32_t)(((int64_t)kDcCoeffQ15 * y_prev) >> 15);
        x_prev = x;
        if (y > 32767)
            y = 32767;
        else if (y < -32768)
            y = -32768;
        y_prev = y;
        return (int16_t)y;
    };

    for (int i = 0; i < count; ++i)
    {
        uint32_t packed = samples[i];
        int16_t l = static_cast<int16_t>(packed >> 16);
        int16_t r = static_cast<int16_t>(packed & 0xFFFF);

        l = dc_block(l, dcState.xl_prev, dcState.yl);
        r = dc_block(r, dcState.xr_prev, dcState.yr);

#ifdef AUDIO_OUTPUT_GAIN_Q15
        l = (int16_t)(((int32_t)l * AUDIO_OUTPUT_GAIN_Q15) >> 15);
        r = (int16_t)(((int32_t)r * AUDIO_OUTPUT_GAIN_Q15) >> 15);
#else
        l = (int16_t)(l >> AUDIO_OUTPUT_GAIN_SHIFT);
        r = (int16_t)(r >> AUDIO_OUTPUT_GAIN_SHIFT);
#endif

        EXT_AUDIO_ENQUEUE_SAMPLE(l, r);
#if ENABLE_VU_METER
        if (settings.flags.enableVUMeter)
        {
            addSampleToVUMeter(l);
        }
#endif
    }
}
#endif // EXT_AUDIO_IS_ENABLED

// Which sink is live can change between frames (headphone jack), so the budget
// query and the pushes select it the same way.
static inline bool audioUseExternal()
{
#if EXT_AUDIO_IS_ENABLED
    return settings.flags.useExtAudio == 1 || Frens::isHeadPhoneJackConnected();
#else
    return false;
#endif
}

// Called by gb.c once per video frame, before the frame is emulated.
int __not_in_flash_func(emu_audio_frame_budget)()
{
#if EXT_AUDIO_IS_ENABLED
    if (audioUseExternal())
        return audioBudgetI2S();
#endif
#if FRENS_LCD_LINES
    return audioBudgetLcd();
#elif !HSTX
    return audioBudgetDVI();
#else
    return audioBudgetHSTX();
#endif
}

// Called by gb.c several times per video frame, as the frame is emulated.
void __not_in_flash_func(emu_audio_output)(const uint32_t *samples, int count)
{
#if EXT_AUDIO_IS_ENABLED
    if (audioUseExternal())
    {
        audioPushI2S(samples, count);
        return;
    }
#endif
#if FRENS_LCD_LINES
    audioPushLcd(samples, count);
#elif !HSTX
    audioPushDVI(samples, count);
#else
    audioPushHSTX(samples, count);
#endif
}

static DWORD prevButtons[2]{};
static DWORD prevButtonssystem[2]{};
static DWORD prevOtherButtons[2]{};

static int rapidFireMask[2]{};
static int rapidFireCounter = 0;
void processinput(bool fromMenu, DWORD *pdwPad1, DWORD *pdwPad2, DWORD *pdwSystem, bool ignorepushed, char *gamepadType = nullptr)
{
    // pwdPad1 and pwdPad2 are only used in menu and are only set on first push
    *pdwPad1 = *pdwPad2 = *pdwSystem = 0;
    unsigned long pushed;

    // Button Layout = SNES (as in pico-infonesPlus): on a pad with four face buttons
    // the Game Boy's B and A are the left and bottom button (SNES Y and B) instead
    // of the bottom and right one. Only the game sees that: v below keeps the NES
    // layout for the button combinations, so they work in both layouts like the
    // menu does.
    const bool snesLayout = settings.flags.snesButtonLayout;
    for (int i = 0; i < 2; i++)
    {
        int nespadbuttons = 0;
        int nespadgame = 0; // the same for the game
        auto &dst = (i == 0) ? *pdwPad1 : *pdwPad2;
        auto &gp = io::getCurrentGamePadState(i);
        // The handheld's own buttons (FRENS_GPIO_GAMEPAD, else none) are player 1's too:
        // a pad with two game buttons in the NES layout, whatever the Button Layout.
        const uint32_t local = (i == 0) ? io::readGpioGamePad() : 0;
        const uint32_t buttons = gp.buttons | local;
        int v = (buttons & io::GamePadState::Button::LEFT ? LEFT : 0) |
                (buttons & io::GamePadState::Button::RIGHT ? RIGHT : 0) |
                (buttons & io::GamePadState::Button::UP ? UP : 0) |
                (buttons & io::GamePadState::Button::DOWN ? DOWN : 0) |
                (buttons & io::GamePadState::Button::A ? A : 0) |
                (buttons & io::GamePadState::Button::B ? B : 0) |
                (buttons & io::GamePadState::Button::SELECT ? SELECT : 0) |
                (buttons & io::GamePadState::Button::START ? START : 0) | 0;
        // g: what the game sees. Button::B and Button::Y are the bottom and left
        // button of the pads that set snesFaceButtons.
        int g = v;
        if (snesLayout && gp.snesFaceButtons)
        {
            g = (v & ~(A | B)) |
                (local & io::GamePadState::Button::A ? A : 0) |
                (local & io::GamePadState::Button::B ? B : 0) |
                (gp.buttons & io::GamePadState::Button::B ? A : 0) |
                (gp.buttons & io::GamePadState::Button::Y ? B : 0);
        }
        if (i == 0)
        {
            if (gamepadType)
            {
                strcpy(gamepadType, gp.GamePadName);
            }
#if NES_PIN_CLK != -1
            nespadbuttons = nespad_states[0];
            // A NES pad shifts out A and B; a SNES pad its B and Y in their place,
            // which is the SNES layout. In the NES layout its B and A count by name.
            if (snesLayout || nespad_padtype[0] != NESPAD_TYPE_SNES)
            {
                nespadgame = nespad_states[0];
            }
            else
            {
                const uint16_t ext = nespad_states_ext[0];
                nespadgame = ext & (NESPAD_SELECT | NESPAD_START | NESPAD_UP | NESPAD_DOWN | NESPAD_LEFT | NESPAD_RIGHT);
                if (ext & (1u << 8)) nespadgame |= NESPAD_A;
                if (ext & (1u << 0)) nespadgame |= NESPAD_B;
            }
#endif

#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
            nespadbuttons |= wiipad_raw_cached;
            // wiipad_read() has b (bottom) in bit 1 and y (left) in bit 9.
            nespadgame |= snesLayout ? ((wiipad_raw_cached & ~(NESPAD_A | NESPAD_B)) |
                                        (wiipad_raw_cached & NESPAD_B ? NESPAD_A : 0) |
                                        (wiipad_raw_cached & (1 << 9) ? NESPAD_B : 0))
                                     : wiipad_raw_cached;
#endif
            if (nespadbuttons > 0)
            {

                v |= ((nespadbuttons & NESPAD_UP ? UP : 0) |
                      (nespadbuttons & NESPAD_DOWN ? DOWN : 0) |
                      (nespadbuttons & NESPAD_LEFT ? LEFT : 0) |
                      (nespadbuttons & NESPAD_RIGHT ? RIGHT : 0) |
                      (nespadbuttons & NESPAD_A ? A : 0) |
                      (nespadbuttons & NESPAD_B ? B : 0) |
                      (nespadbuttons & NESPAD_SELECT ? SELECT : 0) |
                      (nespadbuttons & NESPAD_START ? START : 0) | 0);
            }
            if (nespadgame > 0)
            {
                g |= ((nespadgame & NESPAD_UP ? UP : 0) |
                      (nespadgame & NESPAD_DOWN ? DOWN : 0) |
                      (nespadgame & NESPAD_LEFT ? LEFT : 0) |
                      (nespadgame & NESPAD_RIGHT ? RIGHT : 0) |
                      (nespadgame & NESPAD_A ? A : 0) |
                      (nespadgame & NESPAD_B ? B : 0) |
                      (nespadgame & NESPAD_SELECT ? SELECT : 0) |
                      (nespadgame & NESPAD_START ? START : 0) | 0);
            }
        }
        auto p1 = v;
        if (ignorepushed == false)
        {
            pushed = v & ~prevButtons[i];
        }
        else
        {
            pushed = v;
        }
        if (p1 & START)
        {
            // Toggle frame rate display
            if (pushed & A)
            {
                settings.flags.displayFrameRate = !settings.flags.displayFrameRate;
                // FrensSettings::savesettings();
                loadoverlay(); // reload overlay to show or hide fps
                // printf("FPS: %s\n", fps_enabled ? "ON" : "OFF");
            } else if (pushed & B)
            {
                // toggle DMG palette
                settings.flags.dmgLCDPalette = (settings.flags.dmgLCDPalette + 1) % 3;
                emu_set_dmg_palette_type((dmg_palette_type_t)settings.flags.dmgLCDPalette);
                printf("DMG LCD Palette: %d:", settings.flags.dmgLCDPalette);
                switch ((dmg_palette_type_t)settings.flags.dmgLCDPalette)
                {
                case DMG_PALETTE_GREENLCD:
                    printf(" Green\n");
                    break;
                case DMG_PALETTE_COLOR:
                    printf(" Color\n");
                    break;
                case DMG_PALETTE_GRAYSCALE:
                    printf(" Grayscale\n");
                    break;
                default:
                    break;
                }
                // FrensSettings::savesettings();
            } else if (pushed & LEFT) {
#if FRENS_VOLUME_CONTROL
               settings.volumeLevel = std::max(FRENS_VOLUME_MIN, settings.volumeLevel - 1);
               Frens::setVolume(settings.volumeLevel);
#endif
            } else if (pushed & RIGHT) {
#if FRENS_VOLUME_CONTROL
               settings.volumeLevel = std::min(FRENS_VOLUME_MAX, settings.volumeLevel + 1);
               Frens::setVolume(settings.volumeLevel);
#endif
            }
#if GB_ZOOM
            else if (pushed & (UP | DOWN))
            {
                // Picture size: UP the next, DOWN the previous
                zoomChoice = (zoomChoice + ((pushed & UP) ? 1 : ZOOM_CHOICES - 1)) % ZOOM_CHOICES;
                applyZoom(true);
                if (settings.flags.displayFrameRate || HSTX)
                {
                    loadoverlay(); // wipe the frame rate digits at their old position; the bezel depends on the size
                }
            }
#endif
        }
        if (p1 & SELECT)
        {
            if (pushed & B)
            {
                // toggle settings.bordermode between enum values
                settings.flags.borderMode = (settings.flags.borderMode + 1) % (FrensSettings::NOBORDER + 1);
                printf("Border mode: %d\n", settings.flags.borderMode);
                // FrensSettings::savesettings();
                loadoverlay();
            }
            // else if (pushed & A)
            // {
            //     loadoverlay(); // reload overlay to show or hide fps
            // }
            else if (pushed & START)
            {
                // reset = true;
                // printf("Reset pressed\n");
                showSettings = true;
            }
            else if (pushed & UP)
            {
#if !HSTX
                Frens::screenMode(-1);
#if FRENS_LCD_LINES
                applyZoom(true); // the screen mode sets the LCD's view
#endif
#else
                Frens::toggleScanLines();
#endif
            }
            else if (pushed & DOWN)
            {
#if !HSTX
                Frens::screenMode(+1);
#if FRENS_LCD_LINES
                applyZoom(true); // the screen mode sets the LCD's view
#endif
#else
                Frens::toggleScanLines();
#endif
            }
            else if (pushed & LEFT)
            {
                // Toggle audio output, ignore if HSTX is enabled, because HSTX must use external audio
#if EXT_AUDIO_IS_ENABLED && !HSTX
                settings.flags.useExtAudio = !settings.flags.useExtAudio;
                if (settings.flags.useExtAudio)
                {
                    printf("Using I2S Audio\n");
                }
                else
                {
                    printf("Using DVIAudio\n");
                }

#elif !FRENS_LCD
                settings.flags.useExtAudio = 0;
#endif
                // On the LCD (FRENS_LCD) sound always goes to the DAC: there is no HDMI audio to
                // switch to.
                // FrensSettings::savesettings();
            }
#if ENABLE_VU_METER
            else if (pushed & RIGHT)
            {
                settings.flags.enableVUMeter = !settings.flags.enableVUMeter;
                // FrensSettings::savesettings();
                // printf("VU Meter %s\n", settings.flags.enableVUMeter ? "enabled" : "disabled");
                turnOffAllLeds();
            }
#endif
        }

        prevButtons[i] = v;
        // return only on first push
        if (pushed)
        {
            dst = v;
        }
        if (!fromMenu && i == 0)
        {
            emu_set_gamepad(~g);
        }
    }
}
int ProcessAfterFrameIsRendered(bool frommenu)
{

#if NES_PIN_CLK != -1
    nespad_read_start();
#endif
    auto count = Frens::Video::frameCount();
    auto onOff = hw_divider_s32_quotient_inlined(count, 60) & 1;
    Frens::blinkLed(onOff);
#if NES_PIN_CLK != -1
    nespad_read_finish(); // Sets global nespad_state var
#endif
    // nespad_read_finish(); // Sets global nespad_state var
    tuh_task();
    // Frame rate calculation
    if (settings.flags.displayFrameRate)
    {
        // 1-second windowed average, as pico-pcePlus does. A per-frame value jitters by one around
        // 60 where frames are paced by lines rather than by a vsync (the RP2040 LCDs), and on the
        // Pico-Eval-Board, which shows the even rows of one frame and the odd rows of the next, the
        // two values then mix into an unreadable digit.
        static uint32_t fpsFrames = 0;
        fpsFrames++;
        const uint32_t elapsed_us = Frens::time_us() - start_tick_us;
        if (elapsed_us >= 1000000)
        {
            fps = (uint32_t)((fpsFrames * 1000000ull + elapsed_us / 2) / elapsed_us);
            if (fps > 99)
                fps = 99; // two digits
            fpsFrames = 0;
            start_tick_us = Frens::time_us();
            fpsString[0] = '0' + (fps / 10);
            fpsString[1] = '0' + (fps % 10);
        }
    }
#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
    // Poll Wii pad once per frame (function called once per rendered frame)
    wiipad_raw_cached = wiipad_read();
#endif
#if ENABLE_VU_METER
        if (isVUMeterToggleButtonPressed())
        {
            settings.flags.enableVUMeter = !settings.flags.enableVUMeter;
            // FrensSettings::savesettings();
            // printf("VU Meter %s\n", settings.flags.enableVUMeter ? "enabled" : "disabled");
            turnOffAllLeds();
        }
#endif
    if (showSettings)
    {
        showSettings = false;
#if GB_ZOOM
        applyZoom(false);   // the menu draws at the normal layout
        gb_settings_save(); // a size chosen with START+UP/DOWN
#endif
        FrensSettings::savesettings();
        int rval = showSettingsMenu(true);
        if (rval == 3)
        {
            reset = true;
        }
        if (rval == 5) {
           reset = resetGame = true;
        }
        emu_set_dmg_palette_type((dmg_palette_type_t)settings.flags.dmgLCDPalette); // in case palette was changed, GameBoy Specific
#if GB_ZOOM
        if (!reset)
        {
            applyZoom(true); // back in the game, at the size chosen in the menu
        }
#endif
        loadoverlay(); // reload overlay to show any changes; at the size of the game already
    }
    return count;
}

#if GB_OWN_PICTURE
// PicoDVI on the RP2040 has no memory for a framebuffer of the whole screen, and a queue of lines
// is short: when one line comes too late, the rest of the frame is red and the next frame is lost.
// So during a game core1 takes the lines from this picture of the console
// (Frens::setLineStreamFill), as in pico-ngpPlus. It is written like a ring: a line may be up to a
// whole frame ahead of the display. A line that is late after all shows the frame before.
static WORD *picture;                 // [GB_LINES][GB_COLUMNS], only during a game
static volatile uint32_t linesShown;  // by core1, all frames together
static uint32_t frameStart;           // likewise, the first line of the frame being drawn
#if EMU_FRAME_STATS
static uint32_t linesLate;
#endif

// Core1: line of the screen, 320 pixels. dst still holds the line before.
static void __not_in_flash_func(streamLine)(int line, uint16_t *dst)
{
    const unsigned l = line - MARGINTOP;
    if (l >= GB_LINES)
    {
        if (l == GB_LINES || line == 0)
            for (int i = 0; i < 320; i++)
                dst[i] = 0;
        return;
    }
    const uint32_t *s = (const uint32_t *)(picture + l * GB_COLUMNS);
    uint32_t *d = (uint32_t *)(dst + LEFTMARGIN);
    for (const uint32_t *end = s + GB_COLUMNS / 2; s < end; s += 4, d += 4)
    {
        const uint32_t a = s[0], b = s[1], c = s[2], e = s[3];
        d[0] = a;
        d[1] = b;
        d[2] = c;
        d[3] = e;
    }
    linesShown = linesShown + 1;
    const unsigned row = line - FPSSTART;
    if (row <= 8) // and the line below the digits, to clear them
    {
        const bool digits = settings.flags.displayFrameRate && row < 8;
        WORD *p = dst + fpsLeftMargin;
        for (int i = 0; i < 2; i++)
        {
            const unsigned slice = digits ? getcharslicefrom8x8font(fpsString[i], row) : 0;
            for (int bit = 0; bit < 8; bit++, p++)
            {
                WORD color = 0;
                if (digits)
                {
                    color = fpsbgcolor;
                    if (slice >> bit & 1)
                        color = fpsfgcolor;
                }
                *p = color;
            }
        }
    }
}

static void __attribute__((noinline)) startStream()
{
    picture = (WORD *)Frens::f_malloc(GB_COLUMNS * GB_LINES * sizeof(WORD));
    memset(picture, 0, GB_COLUMNS * GB_LINES * sizeof(WORD));
    linesShown = 0;
    frameStart = 0u - GB_LINES;
    Frens::setLineStreamFill(streamLine);
    // Core1 waits for a line in the queue. Give it one, the last of a frame, to see the change.
    Frens::Video::Line out;
    Frens::Video::lineBegin(out, SCREENHEIGHT - 1);
    memset(out.px, 0, 320 * sizeof(WORD));
    Frens::Video::lineEnd(out, SCREENHEIGHT - 1);
}

// Back to the queue, which the menus use
static void __attribute__((noinline)) stopStream()
{
    if (!picture)
        return;
    Frens::setLineStreamFill(nullptr);
    while (Frens::lineStreamActive())
        tight_loop_contents();
    Frens::f_free(picture);
    picture = nullptr;
}

// Waits until the display has had this line of the frame before.
static inline void waitForDisplay(uint32_t line)
{
    while ((int32_t)(frameStart + line - linesShown) >= GB_LINES)
        tight_loop_contents();
}

static inline void pictureFrame()
{
    frameStart += GB_LINES;
    if ((int32_t)(linesShown - frameStart) > GB_LINES)
        frameStart = linesShown / GB_LINES * GB_LINES; // more than a frame behind: skip
}
#endif

WORD *__not_in_flash_func(dvi_getlinebuffer)(uint_fast8_t line)
{
#if NORENDER
    static WORD tmpbuffer[512];
    currentLine_.px = tmpbuffer;
    return tmpbuffer;
#endif
#if GB_OWN_PICTURE
    waitForDisplay(line);
#if EMU_FRAME_STATS
    linesLate += (int32_t)(linesShown - (frameStart + line)) > 0;
#endif
    return picture + line * GB_COLUMNS;
#else
    Frens::Video::lineBegin(currentLine_, line + MARGINTOP);
#if FRENS_LCD_LINES
    // The LCD's line engine hands out the same eight buffers to the menus, which fill all 320
    // columns: clear the columns beside the 160-pixel picture.
    __builtin_memset(currentLine_.px, 0, LEFTMARGIN * sizeof(WORD));
    __builtin_memset(currentLine_.px + LEFTMARGIN + 160, 0, (LCD_LINES_WIDTH - LEFTMARGIN - 160) * sizeof(WORD));
#endif
    return currentLine_.px + LEFTMARGIN;
#endif
}

/**
 * Draws scanline into framebuffer.
 * GameBoy resolution is 160x144.
 *
 */
void __not_in_flash_func(infogb_plot_line)(uint_fast8_t line)
{
#if !NORENDER && !GB_OWN_PICTURE
    int origline = line;
    line += MARGINTOP;
    static uint_fast8_t prevline = MARGINTOP - 1;
    if (line == MARGINTOP)
    {
        prevline = MARGINTOP - 1;
    }
    // True when scanout recycles a small pool of line buffers rather than giving
    // every line its own storage. The GB writes only pixels LEFTMARGIN..+159 of
    // a buffer, so whatever else was in one persists into the next line it is
    // reused for -- which made the FPS digits reappear every
    // DVI_N_LINE_BUFFERS lines down the screen. On the framebuffer paths each
    // line has its own storage and the border holds the bezel, so there is
    // nothing to repair there and blanking would punch a hole in the artwork.
    // Not on the RP2040 LCD's line engine: dvi_getlinebuffer() clears the columns beside the
    // picture on every line, and the 16 pixels would cut through a magnified picture (applyZoom).
    const bool recycledLineBuffers = !Frens::Video::fbActive() && !FRENS_LCD_LINES;

    // Display frame rate
    if (settings.flags.displayFrameRate && line >= FPSSTART && line < FPSEND)
    {
        WORD *fpsBuffer = currentLine_.px + fpsLeftMargin;
        int rowInChar = line % 8;
        for (auto i = 0; i < 2; i++)
        {
            char firstFpsDigit = fpsString[i];
            char fontSlice = getcharslicefrom8x8font(firstFpsDigit, rowInChar);
            for (auto bit = 0; bit < 8; bit++)
            {
                if (fontSlice & 1)
                {
                    *fpsBuffer++ = fpsfgcolor;
                }
                else
                {
                    *fpsBuffer++ = fpsbgcolor;
                }
                fontSlice >>= 1;
            }
        }
    }
    else if (recycledLineBuffers)
    {
        // Keep the same 16 pixels deterministic on every other line, so a
        // recycled buffer cannot carry a stale glyph into it. Also clears the
        // digits when the overlay is switched off.
        WORD *fpsBuffer = currentLine_.px + fpsLeftMargin;
        for (auto i = 0; i < 16; i++)
        {
            *fpsBuffer++ = 0;
        }
    }
#if FRENS_LCD_LINES
    // The RP2040 LCD's line engine takes the rows in order. This line goes to its own rows and
    // to those of skipped lines before it (copies first): one row each at Normal, one or two
    // magnified (applyZoom).
    {
        int prevg = prevline - MARGINTOP;
        if (prevg >= origline || prevg < -1)
            prevg = origline - 1;
        const int first = lcdZoomTop + lcdZoomRow[prevg + 1];
        const int last = lcdZoomTop + lcdZoomRow[origline + 1] - 1;
        for (int r = first; r < last; r++)
        {
            Frens::Video::Line copy;
            Frens::Video::lineBegin(copy, r);
            __builtin_memcpy(copy.px, currentLine_.px, LCD_LINES_WIDTH * sizeof(WORD));
            Frens::Video::lineEnd(copy, r);
        }
        Frens::Video::lineEnd(currentLine_, last);
    }
#elif FRENS_VIDEO_LINE_QUEUE
    if (!Frens::Video::fbActive())
    {
        // whene a scanline is skipped, copy current line buffer to the skipped line.
        if (line - 1 != prevline)
        {
            auto b = dvi_->getLineBuffer();
            __builtin_memcpy(b->data(), currentLine_.lb->data(), 512 * sizeof(WORD));
            dvi_->setLineBuffer(line - 1, b);
        }
        dvi_->setLineBuffer(line, currentLine_.lb);
    }
#endif
    prevline = line;
#endif
}

bool load_rom(char *, unsigned char *)
{
    return true;
}
#if EMU_FRAME_STATS
// Frame cost report over UART, once a second.
//
// The on-screen FPS counter cannot answer "how far over budget are we?" on the
// RP2040 PicoDVI path. There is no framebuffer there, so the emulator is paced
// by dvi_getlinebuffer() blocking on a 5-deep line queue, and dvi.cpp only
// accepts a line when `line * 2 == lineCounter_` exactly. Miss one scanline
// deadline and that equality never matches again for the rest of the frame:
// every remaining line renders from listActiveError_ (red) and the loop slips a
// whole display frame. So the counter reads 30 whether the emulator is 1% or
// 90% over budget.
//
// emu_run_frame() includes that blocking, so on a normal build this measures
// the display-bound loop. Build with -DNORENDER=1 to bypass the line queue
// entirely and measure raw emulation cost instead; the difference between the
// two is the whole diagnosis.
static void reportFrameStats(uint32_t emu_us)
{
    static uint32_t acc = 0, peak = 0, n = 0;
    acc += emu_us;
    if (emu_us > peak)
        peak = emu_us;
    if (++n >= 60)
    {
        printf("emu frame: avg %lu us, peak %lu us (budget 16667, norender=%d)\n",
               (unsigned long)(acc / n), (unsigned long)peak, NORENDER);
#if !HSTX && !FRENS_LCD
        static uint32_t red;
        printf("red lines: %lu", (unsigned long)(dvi_->getMissedLines() - red)); // of the display, since the last report
        red = dvi_->getMissedLines();
#if GB_OWN_PICTURE
        printf(", late: %lu, shown: %lu", (unsigned long)linesLate, (unsigned long)linesShown);
        linesLate = 0;
#endif
        printf("\n");
#endif
        acc = peak = n = 0;
    }
}
#endif

// The size before the bezel, so that the bezel does not show at another size first. Not part of
// process(), which is in SRAM.
static void __attribute__((noinline)) startPicture()
{
#if HSTX
    memset(Frens::Video::fbBase(), 0, SCREENWIDTH * SCREENHEIGHT * sizeof(WORD));
#endif
#if GB_ZOOM
    applyZoom(true);
#endif
    loadoverlay();
#if GB_OWN_PICTURE
    startStream();
#endif
    Frens::PaceFrames60fps(true); // loading took time
}

void __not_in_flash_func(process)()
{
    DWORD pdwPad1, pdwPad2, pdwSystem; // have only meaning in menu
    emu_init_lcd();
    startPicture();
    while (reset == false)
    {
        Frens::PaceFrames60fps(false);
        //Frens::waitForVSync();
        Frens::pollHeadPhoneJack();
        processinput(false, &pdwPad1, &pdwPad2, &pdwSystem, false, nullptr);
        // Audio is rendered and pushed in slices from lcd_draw_line() while the
        // frame runs, so there is no separate output step here any more.
#if EMU_FRAME_STATS
        uint32_t emu_t0 = Frens::time_us();
#endif
#if GB_OWN_PICTURE
        pictureFrame();
#endif
        emu_run_frame();
#if GB_OWN_PICTURE
        waitForDisplay(GB_LINES - 1); // keeps the pace of a game that has its LCD off
#endif
#if EMU_FRAME_STATS
        reportFrameStats((uint32_t)(Frens::time_us() - emu_t0));
#endif
        ProcessAfterFrameIsRendered(false);
    }
#if GB_OWN_PICTURE
    stopStream();
#endif
#if GB_ZOOM
    applyZoom(false);   // the rom browser draws at the normal layout
    gb_settings_save(); // a size chosen with START+UP/DOWN
#endif
}

/// @brief
/// Start emulator. Emulator does not run well in DEBUG mode, lots of red screen flicker. In order to keep it running fast enough, we need to run it in release mode or in
/// RelWithDebugInfo mode.
/// @return

// MARK: main
int main()
{
    char selectedRom[FF_MAX_LFN];
    romName = selectedRom;
    ErrorMessage[0] = selectedRom[0] = 0;

    Frens::setClocksAndStartStdio(CPUFreqKHz, VREG_VOLTAGE_1_30);

    printf("==========================================================================================\n");
    printf("Pico-PeanutGB %s\n", SWVERSION);
    printf("Build date: %s\n", __DATE__);
    printf("Build time: %s\n", __TIME__);
    printf("CPU freq: %d kHz\n", clock_get_hz(clk_sys) / 1000);
#if FRENS_HDMI
    printf("HSTX freq: %d kHz\n", clock_get_hz(clk_hstx) / 1000);
#endif
    printf("Stack size: %d bytes\n", PICO_STACK_SIZE);
    printf("==========================================================================================\n");
    printf("Starting up...\n");
    FrensSettings::initSettings(FrensSettings::emulators::GAMEBOY);
    isFatalError = !Frens::initAll(selectedRom, CPUFreqKHz, MARGINTOP, MARGINBOTTOM, 512 * 8, false, true);
#if HSTX
    pico_hdmi_set_audio_sample_rate(44100);
#endif
    if (settings.screenMode != ScreenMode::NOSCANLINE_1_1 && settings.screenMode != ScreenMode::SCANLINE_1_1)
    {
        // force NOSCANLINE_1_1 mode for GB, as the framebuffer is only 160x144 pixels
        settings.screenMode = ScreenMode::NOSCANLINE_1_1;
        FrensSettings::savesettings();
    }
    // Must go through applyScreenMode on both display paths: it is the only
    // place that pushes scanline *type* and aspect ratio to the HSTX driver as
    // well as the on/off bit. Calling hstx_setScanLines() directly here left
    // type/aspect at their power-on defaults until the first menu exit, so a
    // game started straight from boot (non-PSRAM builds reboot into the rom,
    // skipping the menu entirely) rendered with the wrong scanline settings.
    scaleMode8_7_ = Frens::applyScreenMode(settings.screenMode);

    bool showSplash = true;
    g_settings_visibility = g_settings_visibility_gb;
    g_available_screen_modes = g_available_screen_modes_gb;
#if GB_ZOOM
    gb_settings_load();
    menuSetEmulatorOptions(gbOptions, sizeof(gbOptions) / sizeof(gbOptions[0]));
#endif
    while (true)
    {
        if (strlen(selectedRom) == 0 || reset == true)
        {
            // Free the previous game before the menu lists the directory: the list leaves out games that
            // do not fit in the free PSRAM, which would be the 4 MB game that was just played.
            // Without PSRAM this is an address in flash.
            if (Frens::isPsramEnabled())
            {
                Frens::f_free((void *)ROM_FILE_ADDR);
                ROM_FILE_ADDR = 0;
            }
#if PICO_RP2350
            menu("Pico-PeanutGB", ErrorMessage, isFatalError, showSplash, ".gb .gbc", selectedRom); 
#else
            menu("Pico-PeanutGB", ErrorMessage, isFatalError, showSplash, ".gb", selectedRom); 
#endif         
        }
      
        printf("Now playing: %s\n", selectedRom);
        printf("Initializing Game Boy Emulator\n");
        do {
            reset = false;
            resetGame = false;
            // EXT_AUDIO_MUTE_INTERNAL_SPEAKER(settings.flags.fruitJamEnableInternalSpeaker == 0);
            Frens::setVolume(settings.volumeLevel);
            emu_set_dmg_palette_type((dmg_palette_type_t)settings.flags.dmgLCDPalette);
            uint8_t *rom = reinterpret_cast<unsigned char *>(ROM_FILE_ADDR);
            if (startemulation(rom, romName, GAMESAVEDIR, ErrorMessage, HSTX))
            {
                Frens::PaceFrames60fps(true); 
                process();
                stopemulation(romName, GAMESAVEDIR);
            }
        } while (resetGame);
        selectedRom[0] = 0;
        showSplash = false;
    }
    return 0;
}
