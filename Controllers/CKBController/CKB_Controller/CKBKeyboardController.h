/*---------------------------------------------------------*\
| CKBKeyboardController.h                                   |
|                                                           |
|   Driver for CKB based keyboards                          |
|                                                           |
|   Sennaton                                 June 20, 2025  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <hidapi.h>
#include "RGBController.h"


enum
{
    CKB_MODE_DIRECT     = 0x01,    // Direct LED control - Independently set LEDs in zone
};

class CKBKeyboardController
{
public:
    CKBKeyboardController();
    ~CKBKeyboardController();

    std::string     GetSerial();
    std::string     GetLocation();

    void            SetLEDDirect(std::vector<RGBColor> colors);
    void            SendControlPacket(uint8_t data);
private:
};
