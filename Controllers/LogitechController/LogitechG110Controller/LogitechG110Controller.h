/*---------------------------------------------------------*\
| LogitechG110Controller.h                                  |
|                                                           |
|   Driver for Logitech G110 Gaming Keyboard                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <hidapi.h>
#include <libusb-1.0/libusb.h>
#include "RGBController.h"

enum
{
    LOGITECH_G110_ZONE_MODE_KEYBOARD = 0x00,
    LOGITECH_G110_ZONE_MODE_MACRO_KEYS = 0x01,
};

enum
{
    LOGITECH_G110_ZONE_DIRECT_KEYBOARD = 0x01,
    LOGITECH_G110_ZONE_DIRECT_MACRO_KEYS = 0x02,
};

enum
{
    LOGITECH_G110_MODE_OFF = 0x00,
    LOGITECH_G110_MODE_STATIC = 0x01,
    LOGITECH_G110_MODE_BREATHING = 0x02,
    LOGITECH_G110_MODE_CYCLE = 0x03,
};

/*---------------------------------------------------------------------------------------------*\
| Speed is 1000 for fast and 20000 for slow.                                                    |
| Values are multiplied by 100 later to give lots of GUI steps.                                 |
\*---------------------------------------------------------------------------------------------*/
enum
{
    LOGITECH_G110_SPEED_SLOWEST = 0xC8,     /* Slowest speed                       */
    LOGITECH_G110_SPEED_NORMAL = 0x32,     /* Normal speed                        */
    LOGITECH_G110_SPEED_FASTEST = 0x0A,     /* Fastest speed                       */
};

class LogitechG110Controller
{
public:
    LogitechG110Controller(hid_device* dev_handle, const char* path);
    LogitechG110Controller(libusb_device* usb_device, const char* path);
    ~LogitechG110Controller();

    std::string GetDeviceLocation();
    std::string GetSerialString();

    void        Commit();

    void        SetDirect
    (
        unsigned char       zone,
        unsigned char       frame_count,
        unsigned char* frame_data
    );

    void        SetMode
    (
        unsigned char       mode,
        unsigned short      speed,
        unsigned char       red,
        unsigned char       green,
        unsigned char       blue
    );

    void        SetColor
    (
        unsigned char       red,
        unsigned char       green,
        unsigned char       blue,
        unsigned char       brightness
    );

private:
    hid_device* dev;
    std::string         location;
    libusb_device_handle* usb_dev;
    libusb_context* usb_context;

    bool        InitializeUSB();
    void        CleanupUSB();

    void        SendDirectFrame
    (
        unsigned char       zone,
        unsigned char       frame_count,
        unsigned char* frame_data
    );

    void        SendMode
    (
        unsigned char       zone,
        unsigned char       mode,
        unsigned short      speed,
        unsigned char       red,
        unsigned char       green,
        unsigned char       blue
    );

    void        SendCommit();
};
