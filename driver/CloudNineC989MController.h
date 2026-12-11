/*---------------------------------------------------------*\
| CloudNineC989MController.h                                |
|                                                           |
|   Driver for Cloud Nine C989M split keyboard              |
|   (Sonix MCU, USB 0C45:8006 "SONiX USB-Keyboard")         |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <chrono>
#include <string>
#include <vector>
#include <hidapi.h>

/*---------------------------------------------------------*\
| Protocol constants                                        |
|   All traffic is a 64-byte feature report (no report ID)  |
|   on USB interface 0.                                     |
\*---------------------------------------------------------*/
#define C989M_REPORT_SIZE           64
#define C989M_LIGHTING_SIZE         0x480   /* 18 chunks of 64 bytes            */
#define C989M_NUM_MODE_ENTRIES      20      /* mode table entries in the block  */
#define C989M_NUM_KEY_SLOTS         144     /* per-key colour slots             */
#define C989M_PACKET_DELAY_MS       30      /* 10 ms (vendor value) drops data  */
#define C989M_MIN_WRITE_INTERVAL_MS 2000    /* every write is stored on the     */
                                            /* keyboard, so limit the rate      */

enum
{
    C989M_CMD_BEGIN                 = 0x18,
    C989M_CMD_LIGHTING              = 0x13,
    C989M_CMD_END                   = 0x02,
    C989M_CMD_FINISH                = 0xF0,
};

enum
{
    C989M_STATUS_OK                 = 0x01,
    C989M_STATUS_ERROR              = 0xFF,
};

enum
{
    C989M_MODE_STATIC               = 0x01,
    C989M_MODE_COLORFUL             = 0x02,
    C989M_MODE_FALLING              = 0x03,
    C989M_MODE_GLITTERING           = 0x04,
    C989M_MODE_BREATHING            = 0x05,
    C989M_MODE_SPECTRUM             = 0x06,
    C989M_MODE_VOLCANO              = 0x07,
    C989M_MODE_SCROLLING            = 0x08,
    C989M_MODE_ROLLING              = 0x09,
    C989M_MODE_PINWHEEL             = 0x0A,
    C989M_MODE_EXPLODE              = 0x0B,
    C989M_MODE_LAUNCH               = 0x0C,
    C989M_MODE_RIPPLES              = 0x0D,
    C989M_MODE_FLOWING              = 0x0E,
    C989M_MODE_SINE_WAVE            = 0x0F,
    C989M_MODE_TILT                 = 0x10,
    C989M_MODE_SHUTTLE              = 0x11,
    C989M_MODE_SINGLE_ON            = 0x12,
    C989M_MODE_SINGLE_OFF           = 0x13,
    C989M_MODE_CUSTOM               = 0x80, /* per-key colours ("User define")  */
};

enum
{
    C989M_BRIGHTNESS_MIN            = 0x00, /* 0 = LEDs off                     */
    C989M_BRIGHTNESS_MAX            = 0x05,
    C989M_SPEED_MIN                 = 0x01,
    C989M_SPEED_MAX                 = 0x09,
    C989M_SPEED_DEFAULT             = 0x05,
};

struct c989m_mode_settings
{
    unsigned char   id;                     /* C989M_MODE_xxx                   */
    unsigned char   red;
    unsigned char   green;
    unsigned char   blue;
    bool            spectrum;               /* full-spectrum instead of colour  */
    unsigned char   brightness;             /* 0..5                             */
    unsigned char   speed;                  /* 1..9                             */
};

class CloudNineC989MController
{
public:
    CloudNineC989MController(hid_device* dev_handle, const char* path, std::string dev_name);
    ~CloudNineC989MController();

    std::string GetDeviceLocation();
    std::string GetNameString();
    std::string GetSerialString();

    /*-----------------------------------------------------*\
    | Write the whole lighting block: one entry per mode,   |
    | the selected mode, and the per-key colours (indexed   |
    | by keyboard LED number, as R, G, B bytes).          |
    \*-----------------------------------------------------*/
    bool        SetLighting
                    (
                    const std::vector<c989m_mode_settings>& mode_table,
                    unsigned char                           selected_mode,
                    const unsigned char                     key_rgb[C989M_NUM_KEY_SLOTS][3]
                    );

private:
    hid_device*             dev;
    std::string             location;
    std::string             name;

    unsigned char           last_block[C989M_LIGHTING_SIZE];
    bool                    last_block_valid;
    std::chrono::steady_clock::time_point
                            last_write;

    static void FillModeEntry(unsigned char* entry, const c989m_mode_settings& settings);

    bool        SendPacket(const unsigned char* data);
    bool        SendCommand(unsigned char command, unsigned char count, unsigned char* reply);
    bool        WriteBlock(const unsigned char* block);
};
