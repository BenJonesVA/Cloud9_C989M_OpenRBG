/*---------------------------------------------------------*\
| CloudNineC989MController.cpp                              |
|                                                           |
|   Driver for Cloud Nine C989M split keyboard              |
|                                                           |
|   Protocol (reverse engineered from the vendor app):      |
|     04 18                 begin                           |
|     04 13 .. [8]=0x12     lighting data follows           |
|     18 x 64-byte chunks   lighting block (0x480 bytes)    |
|     04 02                 end, reply holds 16-bit sum     |
|     04 F0                 finish                          |
|   Each command is read back with a feature report: the    |
|   reply echoes the command with a status in byte 3        |
|   (01 = OK, FF = error).                                  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include <thread>
#include "CloudNineC989MController.h"
#include "LogManager.h"
#include "StringUtils.h"

/*---------------------------------------------------------*\
| Lighting block layout                                     |
\*---------------------------------------------------------*/
#define C989M_MODE_TABLE_OFFSET     0x000   /* 20 x 16-byte mode entries        */
#define C989M_MODE_ENTRY_SIZE       16
#define C989M_KEY_TABLE_OFFSET      0x200   /* 144 x [0x80, R, G, B]            */
#define C989M_SELECTED_OFFSET       0x440   /* copy of the selected mode entry  */
#define C989M_CUSTOM_ROW            19      /* mode table row of custom mode    */

CloudNineC989MController::CloudNineC989MController(hid_device* dev_handle, const char* path, std::string dev_name)
{
    dev                 = dev_handle;
    location            = path;
    name                = dev_name;
    last_block_valid    = false;
    last_write          = std::chrono::steady_clock::now() - std::chrono::milliseconds(C989M_MIN_WRITE_INTERVAL_MS);

    memset(last_block, 0, sizeof(last_block));
}

CloudNineC989MController::~CloudNineC989MController()
{
    hid_close(dev);
}

std::string CloudNineC989MController::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string CloudNineC989MController::GetNameString()
{
    return(name);
}

std::string CloudNineC989MController::GetSerialString()
{
    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

void CloudNineC989MController::FillModeEntry(unsigned char* entry, const c989m_mode_settings& settings)
{
    memset(entry, 0, C989M_MODE_ENTRY_SIZE);

    entry[0]        = settings.id;

    if(settings.id == C989M_MODE_CUSTOM)
    {
        entry[9]    = settings.brightness;
    }
    else
    {
        entry[1]    = settings.red;
        entry[2]    = settings.green;
        entry[3]    = settings.blue;
        entry[8]    = settings.spectrum ? 0x01 : 0x00;
        entry[9]    = settings.brightness;
        entry[10]   = settings.speed;
        entry[11]   = 0x00;                 /* direction: not used by the C989M */
    }

    entry[14]       = 0xAA;
    entry[15]       = 0x55;
}

bool CloudNineC989MController::SetLighting
    (
    const std::vector<c989m_mode_settings>& mode_table,
    unsigned char                           selected_mode,
    const unsigned char                     key_rgb[C989M_NUM_KEY_SLOTS][3]
    )
{
    unsigned char block[C989M_LIGHTING_SIZE];
    bool          selected_found = false;

    memset(block, 0, sizeof(block));

    /*-----------------------------------------------------*\
    | Mode table: row n holds mode n + 1, custom is last.   |
    | Rows not supplied get a neutral default entry.        |
    \*-----------------------------------------------------*/
    for(unsigned int row = 0; row < C989M_NUM_MODE_ENTRIES; row++)
    {
        c989m_mode_settings fallback;

        fallback.id         = (row == C989M_CUSTOM_ROW) ? (unsigned char)C989M_MODE_CUSTOM : (unsigned char)(row + 1);
        fallback.red        = 0xFF;
        fallback.green      = 0xFF;
        fallback.blue       = 0xFF;
        fallback.spectrum   = false;
        fallback.brightness = C989M_BRIGHTNESS_MAX;
        fallback.speed      = C989M_SPEED_DEFAULT;

        FillModeEntry(&block[C989M_MODE_TABLE_OFFSET + row * C989M_MODE_ENTRY_SIZE], fallback);
    }

    for(const c989m_mode_settings& settings : mode_table)
    {
        unsigned int row;

        if(settings.id == C989M_MODE_CUSTOM)
        {
            row = C989M_CUSTOM_ROW;
        }
        else if(settings.id >= C989M_MODE_STATIC && settings.id <= C989M_MODE_SINGLE_OFF)
        {
            row = settings.id - 1;
        }
        else
        {
            continue;
        }

        unsigned char* entry = &block[C989M_MODE_TABLE_OFFSET + row * C989M_MODE_ENTRY_SIZE];

        FillModeEntry(entry, settings);

        if(settings.id == selected_mode)
        {
            memcpy(&block[C989M_SELECTED_OFFSET], entry, C989M_MODE_ENTRY_SIZE);
            selected_found = true;
        }
    }

    if(!selected_found)
    {
        LOG_ERROR("[%s] Selected mode 0x%02X missing from mode table, not writing", name.c_str(), selected_mode);
        return(false);
    }

    /*-----------------------------------------------------*\
    | Per-key colour table                                  |
    \*-----------------------------------------------------*/
    for(unsigned int slot = 0; slot < C989M_NUM_KEY_SLOTS; slot++)
    {
        unsigned char* key = &block[C989M_KEY_TABLE_OFFSET + slot * 4];

        key[0] = 0x80;
        key[1] = key_rgb[slot][0];
        key[2] = key_rgb[slot][1];
        key[3] = key_rgb[slot][2];
    }

    /*-----------------------------------------------------*\
    | The keyboard stores every write, so skip writes that  |
    | change nothing and keep writes spaced out.            |
    \*-----------------------------------------------------*/
    if(last_block_valid && memcmp(block, last_block, sizeof(block)) == 0)
    {
        return(true);
    }

    std::chrono::steady_clock::time_point next_allowed = last_write + std::chrono::milliseconds(C989M_MIN_WRITE_INTERVAL_MS);

    if(std::chrono::steady_clock::now() < next_allowed)
    {
        std::this_thread::sleep_until(next_allowed);
    }

    last_write = std::chrono::steady_clock::now();

    /*-----------------------------------------------------*\
    | One retry: the keyboard occasionally rejects a block  |
    \*-----------------------------------------------------*/
    for(int attempt = 0; attempt < 2; attempt++)
    {
        if(WriteBlock(block))
        {
            if(attempt > 0)
            {
                LOG_WARNING("[%s] Lighting write accepted on retry", name.c_str());
            }

            LOG_DEBUG("[%s] Lighting written, mode 0x%02X", name.c_str(), selected_mode);

            memcpy(last_block, block, sizeof(block));
            last_block_valid = true;
            return(true);
        }

        LOG_WARNING("[%s] Lighting write attempt %d rejected", name.c_str(), attempt + 1);
    }

    last_block_valid = false;
    return(false);
}

bool CloudNineC989MController::SendPacket(const unsigned char* data)
{
    unsigned char buf[C989M_REPORT_SIZE + 1];

    buf[0] = 0x00;                          /* no report ID                     */
    memcpy(&buf[1], data, C989M_REPORT_SIZE);

    std::this_thread::sleep_for(std::chrono::milliseconds(2));

    int ret = hid_send_feature_report(dev, buf, sizeof(buf));

    std::this_thread::sleep_for(std::chrono::milliseconds(C989M_PACKET_DELAY_MS));

    return(ret == (int)sizeof(buf));
}

bool CloudNineC989MController::SendCommand(unsigned char command, unsigned char count, unsigned char* reply)
{
    unsigned char packet[C989M_REPORT_SIZE];

    memset(packet, 0, sizeof(packet));

    packet[0] = 0x04;
    packet[1] = command;
    packet[8] = count;

    for(int attempt = 0; attempt < 2; attempt++)
    {
        if(!SendPacket(packet))
        {
            return(false);
        }

        memset(reply, 0, C989M_REPORT_SIZE + 1);

        if(hid_get_feature_report(dev, reply, C989M_REPORT_SIZE + 1) < 5)
        {
            return(false);
        }

        /*-------------------------------------------------*\
        | reply[0] is the report ID, then the echoed        |
        | command (04 cmd) and the status in data byte 3    |
        \*-------------------------------------------------*/
        if(reply[1] == 0x04 && reply[2] == command && reply[4] != C989M_STATUS_ERROR)
        {
            return(true);
        }
    }

    return(false);
}

bool CloudNineC989MController::WriteBlock(const unsigned char* block)
{
    unsigned char reply[C989M_REPORT_SIZE + 1];
    unsigned int  sum = 0;

    for(unsigned int i = 0; i < C989M_LIGHTING_SIZE; i++)
    {
        sum += block[i];
    }

    if(!SendCommand(C989M_CMD_BEGIN, 0, reply))
    {
        return(false);
    }

    if(!SendCommand(C989M_CMD_LIGHTING, C989M_LIGHTING_SIZE / C989M_REPORT_SIZE, reply))
    {
        return(false);
    }

    for(unsigned int offset = 0; offset < C989M_LIGHTING_SIZE; offset += C989M_REPORT_SIZE)
    {
        if(!SendPacket(&block[offset]))
        {
            return(false);
        }
    }

    /*-----------------------------------------------------*\
    | The end reply carries the 16-bit sum of the block as  |
    | the keyboard received it                              |
    \*-----------------------------------------------------*/
    if(!SendCommand(C989M_CMD_END, 0, reply))
    {
        return(false);
    }

    unsigned int received_sum = reply[5] | (reply[6] << 8);

    if(received_sum != (sum & 0xFFFF))
    {
        LOG_WARNING("[%s] Checksum mismatch: sent %04X, keyboard has %04X", name.c_str(), sum & 0xFFFF, received_sum);
        return(false);
    }

    return(SendCommand(C989M_CMD_FINISH, 0, reply));
}
