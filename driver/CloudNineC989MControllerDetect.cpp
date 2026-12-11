/*---------------------------------------------------------*\
| CloudNineC989MControllerDetect.cpp                        |
|                                                           |
|   Detector for Cloud Nine C989M split keyboard            |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include <hidapi.h>
#include "DetectionManager.h"
#include "CloudNineC989MController.h"
#include "LogManager.h"
#include "RGBController_CloudNineC989M.h"

/*---------------------------------------------------------*\
| The C989M uses Sonix's generic VID/PID, which other       |
| Sonix keyboards may share, so detection also checks the   |
| USB strings and the report descriptor of interface 0.     |
\*---------------------------------------------------------*/
#define SONIX_VID                   0x0C45
#define CLOUD_NINE_C989M_PID        0x8006
#define CLOUD_NINE_C989M_INTERFACE  0
#define CLOUD_NINE_C989M_USAGE_PAGE      0x0001
#define CLOUD_NINE_C989M_USAGE          0x06
#define CLOUD_NINE_C989M_VENDOR     L"SONiX"
#define CLOUD_NINE_C989M_PRODUCT    L"USB-Keyboard"

/*---------------------------------------------------------*\
| Interface 0 report descriptor, compared in full: a boot   |
| keyboard collection that also holds a 64-byte feature     |
| report without report ID (the lighting channel)           |
\*---------------------------------------------------------*/
static const unsigned char c989m_report_descriptor[] =
{
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, 0x95, 0x01,
    0x75, 0x08, 0x81, 0x01, 0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01,
    0x29, 0x05, 0x91, 0x02, 0x95, 0x01, 0x75, 0x03, 0x91, 0x01, 0x95, 0x06,
    0x75, 0x08, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x05, 0x07, 0x19, 0x00, 0x2A,
    0x65, 0x00, 0x81, 0x00, 0x05, 0x0C, 0x09, 0x00, 0x15, 0x80, 0x25, 0x7F,
    0x95, 0x40, 0x75, 0x08, 0xB1, 0x02, 0xC0
};

DetectedControllers DetectCloudNineC989M(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;

    if(info->manufacturer_string == NULL || wcscmp(info->manufacturer_string, CLOUD_NINE_C989M_VENDOR)  != 0
    || info->product_string      == NULL || wcscmp(info->product_string,      CLOUD_NINE_C989M_PRODUCT) != 0)
    {
        return(detected_controllers);
    }

    hid_device* dev = hid_open_path(info->path);

    if(dev == NULL)
    {
        return(detected_controllers);
    }

    unsigned char descriptor[HID_API_MAX_REPORT_DESCRIPTOR_SIZE];
    int           size = hid_get_report_descriptor(dev, descriptor, sizeof(descriptor));

    bool          match = (size == (int)sizeof(c989m_report_descriptor))
                       && (memcmp(descriptor, c989m_report_descriptor, sizeof(c989m_report_descriptor)) == 0);

    if(!match)
    {
        LOG_DEBUG("[%s] %s has the C989M IDs but not its report descriptor, skipping", name.c_str(), info->path);
        hid_close(dev);
        return(detected_controllers);
    }

    CloudNineC989MController*     controller     = new CloudNineC989MController(dev, info->path, name);
    RGBController_CloudNineC989M* rgb_controller = new RGBController_CloudNineC989M(controller);

    detected_controllers.push_back(rgb_controller);

    return(detected_controllers);
}

REGISTER_HID_DETECTOR_IPU("Cloud Nine C989M", DetectCloudNineC989M, SONIX_VID, CLOUD_NINE_C989M_PID, CLOUD_NINE_C989M_INTERFACE, CLOUD_NINE_C989M_USAGE_PAGE, CLOUD_NINE_C989M_USAGE);
