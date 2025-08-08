/*---------------------------------------------------------*\
| RGBController_CKB.h                                       |
|                                                           |
|   RGBController for CKB keyboard                          |
|                                                           |
|   Sennaton                                  June 20, 2025 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
//#include "CKBKeyboardController.h"

class RGBController_CKB : public RGBController
{
public:
    RGBController_CKB(int filecounter/*CKBKeyboardController* controller_ptr*/);
    ~RGBController_CKB();

    void        SetupZones();

    void        ResizeZone(int zone, int new_size);

    void extracted(int &led_idx);
    void DeviceUpdateLEDs();
    void UpdateLED(int id);
    void        UpdateZoneLEDs(int zone);
    void        UpdateSingleLED(int led);

    void        SetCustomMode();
    void        DeviceUpdateMode();
    int         counter;

//private:
    //CKBKeyboardController*  controller;

};
