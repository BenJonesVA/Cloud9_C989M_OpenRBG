/*---------------------------------------------------------*\
| RGBController_CloudNineC989M.h                            |
|                                                           |
|   RGBController for Cloud Nine C989M split keyboard       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "CloudNineC989MController.h"

class RGBController_CloudNineC989M : public RGBController
{
public:
    RGBController_CloudNineC989M(CloudNineC989MController* controller_ptr);
    ~RGBController_CloudNineC989M();

    void        SetupZones();

    void        DeviceUpdateLEDs();
    void        DeviceUpdateZoneLEDs(int zone);
    void        DeviceUpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    CloudNineC989MController*   controller;

    void        AddEffectMode(const char* mode_name, unsigned char value, bool has_speed, bool has_color);
    void        WriteLighting();
};
