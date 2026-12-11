/*---------------------------------------------------------*\
| RGBController_CloudNineC989M.cpp                          |
|                                                           |
|   RGBController for Cloud Nine C989M split keyboard       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include "RGBController_CloudNineC989M.h"

//0xFFFFFFFF indicates an unused entry in matrix
#define NA  0xFFFFFFFF

struct c989m_led
{
    unsigned char   index;      /* keyboard LED number (slot in key table)  */
    const char*     name;
};

/*---------------------------------------------------------*\
| LED numbers and positions from the vendor layout          |
| (LayoutK89M). Macro keys use their printed labels: the    |
| vendor layout names them Select all/Copy/Paste/Cut/Fn and |
| M1..M4/Light, checked against the keyboard.               |
\*---------------------------------------------------------*/
static const c989m_led c989m_leds[] =
{
    {   1, "Key: Esc" },
    {   2, "Key: F1" },
    {   3, "Key: F2" },
    {   4, "Key: F3" },
    {   5, "Key: F4" },
    {   6, "Key: F5" },
    {   7, "Key: F6" },
    {   8, "Key: F7" },
    {   9, "Key: F8" },
    {  10, "Key: F9" },
    {  11, "Key: F10" },
    {  12, "Key: F11" },
    {  13, "Key: F12" },
    { 112, "Key: Print Screen" },
    { 113, "Key: Scroll Lock" },
    { 115, "Key: Pause" },
    {  90, "Key: M1" },
    {  17, "Key: M6" },
    {  19, "Key: `" },
    {  20, "Key: 1" },
    {  21, "Key: 2" },
    {  22, "Key: 3" },
    {  23, "Key: 4" },
    {  24, "Key: 5" },
    {  25, "Key: 6" },
    {  26, "Key: 7" },
    {  27, "Key: 8" },
    {  28, "Key: 9" },
    {  29, "Key: 0" },
    {  30, "Key: -" },
    {  31, "Key: =" },
    { 103, "Key: Backspace" },
    { 116, "Key: Insert" },
    { 117, "Key: Home" },
    { 118, "Key: Page Up" },
    {  32, "Key: Number Pad Num Lock" },
    {  33, "Key: Number Pad /" },
    {  34, "Key: Number Pad *" },
    { 122, "Key: Number Pad -" },
    {  18, "Key: M2" },
    {  35, "Key: M7" },
    {  37, "Key: Tab" },
    {  38, "Key: Q" },
    {  39, "Key: W" },
    {  40, "Key: E" },
    {  41, "Key: R" },
    {  42, "Key: T" },
    {  43, "Key: Y" },
    {  44, "Key: U" },
    {  45, "Key: I" },
    {  46, "Key: O" },
    {  47, "Key: P" },
    {  48, "Key: [" },
    {  49, "Key: ]" },
    {  67, "Key: \\" },
    { 119, "Key: Delete" },
    { 120, "Key: End" },
    { 121, "Key: Page Down" },
    {  50, "Key: Number Pad 7" },
    {  51, "Key: Number Pad 8" },
    {  52, "Key: Number Pad 9" },
    { 123, "Key: Number Pad +" },
    {  36, "Key: M3" },
    {  53, "Key: M8" },
    {  55, "Key: Caps Lock" },
    {  56, "Key: A" },
    {  57, "Key: S" },
    {  58, "Key: D" },
    {  59, "Key: F" },
    {  60, "Key: G" },
    {  61, "Key: H" },
    {  62, "Key: J" },
    {  63, "Key: K" },
    {  64, "Key: L" },
    {  65, "Key: ;" },
    {  66, "Key: '" },
    {  85, "Key: Enter" },
    {  68, "Key: Number Pad 4" },
    {  69, "Key: Number Pad 5" },
    {  70, "Key: Number Pad 6" },
    {  54, "Key: M4" },
    {  71, "Key: M9" },
    {  73, "Key: Left Shift" },
    {  74, "Key: Z" },
    {  75, "Key: X" },
    {  76, "Key: C" },
    {  77, "Key: V" },
    {  78, "Key: B" },
    {  79, "Key: N" },
    {  80, "Key: M" },
    {  81, "Key: ," },
    {  82, "Key: ." },
    {  83, "Key: /" },
    {  84, "Key: Right Shift" },
    { 101, "Key: Up Arrow" },
    {  86, "Key: Number Pad 1" },
    {  87, "Key: Number Pad 2" },
    {  88, "Key: Number Pad 3" },
    { 106, "Key: Number Pad Enter" },
    {  72, "Key: M5" },
    {  89, "Key: M10" },
    {  91, "Key: Left Ctrl" },
    {  92, "Key: Left Windows" },
    {  93, "Key: Left Alt" },
    {  94, "Key: Left Space" },
    { 109, "Key: Right Space" },
    {  95, "Key: Right Alt" },
    {  96, "Key: Fn" },
    {  97, "Key: Menu" },
    {  98, "Key: Right Ctrl" },
    {  99, "Key: Left Arrow" },
    { 100, "Key: Down Arrow" },
    { 102, "Key: Right Arrow" },
    { 104, "Key: Number Pad 0" },
    { 105, "Key: Number Pad ." },
};

static unsigned int c989m_matrix[6][26] =
{
    {  NA,  NA,   0,  NA,   1,   2,   3,   4,   5,  NA,  NA,   6,   7,   8,   9,  10,  11,  12,  NA,  13,  14,  15,  NA,  NA,  NA,  NA },
    {  16,  17,  18,  19,  20,  21,  22,  23,  24,  NA,  25,  26,  27,  28,  29,  30,  NA,  31,  NA,  32,  33,  34,  35,  36,  37,  38 },
    {  39,  40,  NA,  41,  42,  43,  44,  45,  46,  NA,  47,  48,  49,  50,  51,  52,  53,  54,  NA,  55,  56,  57,  58,  59,  60,  61 },
    {  62,  63,  NA,  64,  65,  66,  67,  68,  69,  NA,  70,  71,  72,  73,  74,  75,  NA,  76,  NA,  NA,  NA,  NA,  77,  78,  79,  NA },
    {  80,  81,  NA,  82,  NA,  83,  84,  85,  86,  87,  NA,  88,  89,  90,  91,  92,  NA,  93,  NA,  NA,  94,  NA,  95,  96,  97,  98 },
    {  99, 100, 101,  NA, 102, 103,  NA, 104,  NA,  NA,  NA, 105,  NA,  NA, 106, 107, 108, 109,  NA, 110, 111, 112,  NA, 113, 114,  NA },
};

#define C989M_LED_COUNT     (sizeof(c989m_leds) / sizeof(c989m_leds[0]))
#define C989M_MATRIX_HEIGHT 6
#define C989M_MATRIX_WIDTH  26

/**------------------------------------------------------------------*\
    @name Cloud Nine C989M
    @category Keyboard
    @type USB
    @save :robot:
    @direct :x:
    @effects :white_check_mark:
    @detectors DetectCloudNineC989M
    @comment The keyboard stores every lighting change, and a write
        takes about a second, so there is no Direct mode. The driver
        skips unchanged writes and spaces writes at least 2 seconds
        apart. Avoid driving the Custom mode with fast animations.
\*-------------------------------------------------------------------*/

RGBController_CloudNineC989M::RGBController_CloudNineC989M(CloudNineC989MController* controller_ptr)
{
    controller                      = controller_ptr;

    name                            = controller->GetNameString();
    vendor                          = "Cloud Nine";
    type                            = DEVICE_TYPE_KEYBOARD;
    description                     = "Cloud Nine C989M Keyboard";
    location                        = controller->GetDeviceLocation();
    serial                          = controller->GetSerialString();

    mode Custom;
    Custom.name                     = "Custom";
    Custom.value                    = C989M_MODE_CUSTOM;
    Custom.flags                    = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_AUTOMATIC_SAVE;
    Custom.brightness_min           = C989M_BRIGHTNESS_MIN;
    Custom.brightness_max           = C989M_BRIGHTNESS_MAX;
    Custom.brightness               = C989M_BRIGHTNESS_MAX;
    Custom.color_mode               = MODE_COLORS_PER_LED;
    modes.push_back(Custom);

    mode Static;
    Static.name                     = "Static";
    Static.value                    = C989M_MODE_STATIC;
    Static.flags                    = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_AUTOMATIC_SAVE;
    Static.brightness_min           = C989M_BRIGHTNESS_MIN;
    Static.brightness_max           = C989M_BRIGHTNESS_MAX;
    Static.brightness               = C989M_BRIGHTNESS_MAX;
    Static.colors_min               = 1;
    Static.colors_max               = 1;
    Static.color_mode               = MODE_COLORS_MODE_SPECIFIC;
    Static.colors.resize(1, ToRGBColor(0xFF, 0xFF, 0xFF));
    modes.push_back(Static);

    /*-----------------------------------------------------*\
    | Hardware effects, in keyboard mode ID order           |
    \*-----------------------------------------------------*/
    AddEffectMode("Colorful",       C989M_MODE_COLORFUL,    true, true);
    AddEffectMode("Falling",        C989M_MODE_FALLING,     true, true);
    AddEffectMode("Glittering",     C989M_MODE_GLITTERING,  true, true);
    AddEffectMode("Breathing",      C989M_MODE_BREATHING,   true, true);
    AddEffectMode("Spectrum Cycle", C989M_MODE_SPECTRUM,    true, false);
    AddEffectMode("Volcano",        C989M_MODE_VOLCANO,     true, true);
    AddEffectMode("Scrolling",      C989M_MODE_SCROLLING,   true, true);
    AddEffectMode("Rolling",        C989M_MODE_ROLLING,     true, true);
    AddEffectMode("Pinwheel",       C989M_MODE_PINWHEEL,    true, true);
    AddEffectMode("Explode",        C989M_MODE_EXPLODE,     true, true);
    AddEffectMode("Launch",         C989M_MODE_LAUNCH,      true, true);
    AddEffectMode("Ripples",        C989M_MODE_RIPPLES,     true, true);
    AddEffectMode("Flowing",        C989M_MODE_FLOWING,     true, true);
    AddEffectMode("Sine Wave",      C989M_MODE_SINE_WAVE,   true, true);
    AddEffectMode("Tilt",           C989M_MODE_TILT,        true, true);
    AddEffectMode("Shuttle",        C989M_MODE_SHUTTLE,     true, true);
    AddEffectMode("Reactive",       C989M_MODE_SINGLE_ON,   true, true);
    AddEffectMode("Reactive Off",   C989M_MODE_SINGLE_OFF,  true, true);

    SetupZones();
}

RGBController_CloudNineC989M::~RGBController_CloudNineC989M()
{
    Shutdown();

    delete controller;
}

void RGBController_CloudNineC989M::AddEffectMode(const char* mode_name, unsigned char value, bool has_speed, bool has_color)
{
    mode new_mode;

    new_mode.name                   = mode_name;
    new_mode.value                  = value;
    new_mode.flags                  = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_AUTOMATIC_SAVE;
    new_mode.brightness_min         = C989M_BRIGHTNESS_MIN;
    new_mode.brightness_max         = C989M_BRIGHTNESS_MAX;
    new_mode.brightness             = C989M_BRIGHTNESS_MAX;

    if(has_speed)
    {
        new_mode.flags             |= MODE_FLAG_HAS_SPEED;
        new_mode.speed_min          = C989M_SPEED_MIN;
        new_mode.speed_max          = C989M_SPEED_MAX;
        new_mode.speed              = C989M_SPEED_DEFAULT;
    }

    if(has_color)
    {
        new_mode.flags             |= MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_RANDOM_COLOR;
        new_mode.colors_min         = 1;
        new_mode.colors_max         = 1;
        new_mode.color_mode         = MODE_COLORS_RANDOM;
        new_mode.colors.resize(1, ToRGBColor(0xFF, 0x00, 0x00));
    }
    else
    {
        new_mode.color_mode         = MODE_COLORS_NONE;
    }

    modes.push_back(new_mode);
}

void RGBController_CloudNineC989M::SetupZones()
{
    zone new_zone;

    new_zone.name                   = "Keyboard";
    new_zone.type                   = ZONE_TYPE_MATRIX;
    new_zone.leds_min               = C989M_LED_COUNT;
    new_zone.leds_max               = C989M_LED_COUNT;
    new_zone.leds_count             = C989M_LED_COUNT;
    new_zone.matrix_map.Set(C989M_MATRIX_HEIGHT, C989M_MATRIX_WIDTH, (unsigned int *)&c989m_matrix);

    zones.push_back(new_zone);

    for(unsigned int led_idx = 0; led_idx < C989M_LED_COUNT; led_idx++)
    {
        led new_led;

        new_led.name                = c989m_leds[led_idx].name;
        new_led.value               = c989m_leds[led_idx].index;

        leds.push_back(new_led);
    }

    SetupColors();
}

void RGBController_CloudNineC989M::WriteLighting()
{
    /*-----------------------------------------------------*\
    | Build the full mode table from every mode's current   |
    | settings, so the keyboard's own mode switching keeps  |
    | the values chosen in OpenRGB                          |
    \*-----------------------------------------------------*/
    std::vector<c989m_mode_settings> mode_table;

    for(const mode& m : modes)
    {
        c989m_mode_settings settings;

        settings.id         = (unsigned char)m.value;
        settings.red        = 0xA0;         /* vendor default for modes */
        settings.green      = 0x20;         /* without a colour setting */
        settings.blue       = 0xF0;
        settings.spectrum   = (m.color_mode == MODE_COLORS_RANDOM);
        settings.brightness = (unsigned char)m.brightness;
        settings.speed      = (m.flags & MODE_FLAG_HAS_SPEED) ? (unsigned char)m.speed : (unsigned char)C989M_SPEED_DEFAULT;

        if(m.colors.size() > 0)
        {
            settings.red    = RGBGetRValue(m.colors[0]);
            settings.green  = RGBGetGValue(m.colors[0]);
            settings.blue   = RGBGetBValue(m.colors[0]);
        }

        mode_table.push_back(settings);
    }

    unsigned char key_rgb[C989M_NUM_KEY_SLOTS][3];

    memset(key_rgb, 0, sizeof(key_rgb));

    for(unsigned int led_idx = 0; led_idx < leds.size() && led_idx < colors.size(); led_idx++)
    {
        unsigned int slot = leds[led_idx].value;

        if(slot < C989M_NUM_KEY_SLOTS)
        {
            key_rgb[slot][0] = RGBGetRValue(colors[led_idx]);
            key_rgb[slot][1] = RGBGetGValue(colors[led_idx]);
            key_rgb[slot][2] = RGBGetBValue(colors[led_idx]);
        }
    }

    controller->SetLighting(mode_table, (unsigned char)modes[active_mode].value, key_rgb);
}

void RGBController_CloudNineC989M::DeviceUpdateLEDs()
{
    WriteLighting();
}

void RGBController_CloudNineC989M::DeviceUpdateZoneLEDs(int /*zone*/)
{
    DeviceUpdateLEDs();
}

void RGBController_CloudNineC989M::DeviceUpdateSingleLED(int /*led*/)
{
    DeviceUpdateLEDs();
}

void RGBController_CloudNineC989M::DeviceUpdateMode()
{
    WriteLighting();
}
