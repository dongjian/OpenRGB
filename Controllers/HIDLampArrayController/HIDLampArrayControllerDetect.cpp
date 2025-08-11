/*---------------------------------------------------------*\
| HIDLampArrayControllerDetect.cpp                          |
|                                                           |
|   Detector for HID LampArray Devices                      |
|                                                           |
|   Adam Honse (calcprogrammer1@gmail.com)      26 Mar 2024 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#include "Detector.h"
#include "HIDLampArrayController.h"
#include "RGBController.h"
#include "RGBController_HIDLampArray.h"
#include <map>
#include <vector>
#include <hidapi/hidapi.h>

static std::map<std::string, lamparray_hid_devs> devs; //FIXME make sure this is cleared before rescan

void DetectHIDLampArrayControllers(hid_device_info* info, const std::string& name)
{
    hid_device* dev = hid_open_path(info->path); //FIXME hid_open_path must be followed by hid_close somewhere in the destructor

    if(dev)
    {
        if(info->usage_page == 0x59 && info->usage == 0x01)
        {
            devs[info->path].hid_dev_LampArray = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x02)
        {
            devs[info->path].hid_dev_LampArrayAttributesReport = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x20)
        {
            devs[info->path].hid_dev_LampAttributesRequestReport = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x22)
        {
            devs[info->path].hid_dev_LampAttributesResponseReport = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x50)
        {
            devs[info->path].hid_dev_LampMultiUpdateReport = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x60)
        {
            devs[info->path].hid_dev_LampRangeUpdateReport = dev;
        }

        if(info->usage_page == 0x59 && info->usage == 0x70)
        {
            devs[info->path].hid_dev_LampArrayControlReport = dev;
        }
    }

    if(devs[info->path].hid_dev_LampArray
    && devs[info->path].hid_dev_LampArrayAttributesReport
    && devs[info->path].hid_dev_LampAttributesRequestReport
    && devs[info->path].hid_dev_LampAttributesResponseReport
    && devs[info->path].hid_dev_LampMultiUpdateReport
    && devs[info->path].hid_dev_LampRangeUpdateReport
    && devs[info->path].hid_dev_LampArrayControlReport)
    {
        HIDLampArrayController*     controller     = new HIDLampArrayController(&devs[info->path]);
        RGBController_HIDLampArray* rgb_controller = new RGBController_HIDLampArray(controller);
        rgb_controller->name                       = name;

        ResourceManager::get()->RegisterRGBController(rgb_controller);
    }
}   /* DetectHIDLampArrayControllers() */

REGISTER_HID_DETECTOR("Arduino Zero HID LampArray Example", DetectHIDLampArrayControllers, 0x2341, 0x804D);
REGISTER_HID_DETECTOR("Adafruit MacroPad HID LampArray Example", DetectHIDLampArrayControllers, 0xCAFE, 0x4005);
REGISTER_HID_DETECTOR("TUXEDO Sirius 16 Gen1 and Gen2", DetectHIDLampArrayControllers, 0x21BA, 0x0400);
