/*---------------------------------------------------------*\
| LogitechG110Controller.cpp                                |
|                                                           |
|   Driver for Logitech G110 Gaming Keyboard                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#include <cstring>
#include "LogitechG110Controller.h"
#include "StringUtils.h"
#include "LogManager.h"

LogitechG110Controller::LogitechG110Controller(hid_device* dev_handle, const char* path)
{
    dev = dev_handle;
    location = path;
    usb_dev = nullptr;
    usb_context = nullptr;

    if (!InitializeUSB())
    {
        LOG_ERROR("Failed to initialize G110 USB connection");
    }
}

LogitechG110Controller::LogitechG110Controller(libusb_device* usb_device, const char* path)
{
    (void)usb_device;  // Suppress unused parameter warning

    dev = nullptr;
    location = path ? path : "USB Direct";
    usb_dev = nullptr;
    usb_context = nullptr;

    if (!InitializeUSB())
    {
        LOG_ERROR("Failed to initialize G110 USB connection");
    }
}

LogitechG110Controller::~LogitechG110Controller()
{
    CleanupUSB();
    if (dev)
    {
        hid_close(dev);
    }
}

std::string LogitechG110Controller::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string LogitechG110Controller::GetSerialString()
{
    if (!dev)
    {
        return("G110-" + location);
    }

    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if (ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

void LogitechG110Controller::Commit()
{
    SendCommit();
}

void LogitechG110Controller::SetDirect
(
    unsigned char       zone,
    unsigned char       frame_count,
    unsigned char* frame_data
)
{
    (void)zone;  // Suppress unused parameter warning

    // G110 sets all keys to the same color
    // Use the first color from the frame data
    if (frame_count > 0 && frame_data)
    {
        unsigned char red = frame_data[1];
        unsigned char green = frame_data[2];
        unsigned char blue = frame_data[3];
        SetColor(red, green, blue, 255);
    }
}

void LogitechG110Controller::SetMode
(
    unsigned char       mode,
    unsigned short      speed,
    unsigned char       red,
    unsigned char       green,
    unsigned char       blue
)
{
    (void)mode;   // Suppress unused parameter warning
    (void)speed;  // Suppress unused parameter warning

    // G110 uses direct color setting rather than mode-based lighting
    // For now, we'll just set the color directly with full brightness
    SetColor(red, green, blue, 255);
}

/*-----------------------------------------------------*\
| USB initialization and cleanup functions.             |
\*-----------------------------------------------------*/

bool LogitechG110Controller::InitializeUSB()
{
    LOG_INFO("Initializing G110 USB connection...");

    int result = libusb_init(&usb_context);
    if (result != 0)
    {
        LOG_ERROR("Failed to initialize libusb: %s", libusb_error_name(result));
        return false;
    }

    LOG_INFO("Opening G110 USB device (046D:C22B)...");
    usb_dev = libusb_open_device_with_vid_pid(usb_context, 0x046D, 0xC22B);
    if (!usb_dev)
    {
        LOG_ERROR("Failed to open G110 USB device");
        libusb_exit(usb_context);
        usb_context = nullptr;
        return false;
    }

    LOG_INFO("G110 USB device opened successfully");

    // Detach kernel driver from both interfaces if active
    for (int interface = 0; interface <= 1; interface++)
    {
        if (libusb_kernel_driver_active(usb_dev, interface) == 1)
        {
            LOG_INFO("Detaching kernel driver from interface %d", interface);
            result = libusb_detach_kernel_driver(usb_dev, interface);
            if (result != 0)
            {
                LOG_WARNING("Failed to detach kernel driver from interface %d: %s", interface, libusb_error_name(result));
            }
            else
            {
                LOG_INFO("Successfully detached kernel driver from interface %d", interface);
            }
        }
    }

    // Try to claim interface 1 (G-keys interface) first since it's less likely to be busy
    result = libusb_claim_interface(usb_dev, 1);
    if (result != 0)
    {
        LOG_WARNING("Failed to claim interface 1: %s", libusb_error_name(result));

        // Try interface 0 (HID keyboard interface) as fallback
        result = libusb_claim_interface(usb_dev, 0);
        if (result != 0)
        {
            LOG_ERROR("Failed to claim interface 0: %s", libusb_error_name(result));
            libusb_close(usb_dev);
            libusb_exit(usb_context);
            usb_dev = nullptr;
            usb_context = nullptr;
            return false;
        }
        else
        {
            LOG_INFO("Successfully claimed interface 0");
        }
    }
    else
    {
        LOG_INFO("Successfully claimed interface 1");
    }

    return true;
}

void LogitechG110Controller::CleanupUSB()
{
    if (usb_dev)
    {
        // Release both interfaces
        libusb_release_interface(usb_dev, 0);
        libusb_release_interface(usb_dev, 1);
        libusb_close(usb_dev);
        usb_dev = nullptr;
    }

    if (usb_context)
    {
        libusb_exit(usb_context);
        usb_context = nullptr;
    }
}

void LogitechG110Controller::SetColor
(
    unsigned char       red,
    unsigned char       green,
    unsigned char       blue,
    unsigned char       brightness
)
{
    (void)green;  // Suppress unused parameter warning - G110 has no green LEDs

    if (!usb_dev)
    {
        LOG_ERROR("USB device not initialized");
        return;
    }

    // Based on the Python script: data = [0x07, color, 0x00, 0x00, brightness]
    // The G110 only has red and blue LEDs, no green channel
    // Convert RGB to a single color value that represents the red-blue spectrum

    // Hardware color mapping (based on testing):
    // - 0 = full red (hardware is inverted)
    // - 128 = equal red/blue mix (midpoint)
    // - 255 = full blue (hardware is inverted)
    // Scale and blend red/blue values to full 0-255 range

    unsigned char color_value;

    // Calculate the red-blue balance (0.0 = full blue, 1.0 = full red)
    float red_intensity = red / 255.0f;
    float blue_intensity = blue / 255.0f;
    float total_intensity = red_intensity + blue_intensity;

    if (total_intensity > 0) {
        // Calculate red ratio (0.0 = full blue, 1.0 = full red)
        float red_ratio = red_intensity / total_intensity;

        // Map to full hardware range: 0 (red) to 255 (blue) - hardware is inverted
        color_value = (unsigned char)((1.0f - red_ratio) * 255);
    }
    else {
        // No color specified, default to off
        color_value = 0;
    }

    // Scale brightness from 0-255 to 0-32 (G110 hardware range)
    unsigned char scaled_brightness = (brightness * 32) / 255;

    unsigned char data[5] = { 0x07, color_value, 0x00, 0x00, scaled_brightness };

    int result = libusb_control_transfer(
        usb_dev,
        0x22,    // bmRequestType: Host to Device, Class, Interface
        0x9,     // bRequest: SET_REPORT
        0x307,   // wValue: Report Type and ID
        0,       // wIndex: Interface
        data,    // data buffer
        5,       // wLength: data length
        1000     // timeout in milliseconds
    );

    if (result < 0)
    {
        LOG_ERROR("Failed to send color command: %s", libusb_error_name(result));
    }
}

/*---------------------------------------------------------*\
| Private packet sending functions.                         |
\*---------------------------------------------------------*/

void LogitechG110Controller::SendCommit()
{
    unsigned char usb_buf[20];

    /*-----------------------------------------------------*\
    | Zero out buffer                                       |
    \*-----------------------------------------------------*/
    memset(usb_buf, 0x00, sizeof(usb_buf));

    /*-----------------------------------------------------*\
    | Set up Commit packet                                  |
    | TODO: Determine correct packet structure for G110     |
    \*-----------------------------------------------------*/
    usb_buf[0x00] = 0x11;
    usb_buf[0x01] = 0xFF;
    usb_buf[0x02] = 0x0C;
    usb_buf[0x03] = 0x5D;

    /*-----------------------------------------------------*\
    | Send packet                                           |
    \*-----------------------------------------------------*/
    hid_write(dev, usb_buf, 20);
    hid_read(dev, usb_buf, 20);
}

void LogitechG110Controller::SendDirectFrame
(
    unsigned char       zone,
    unsigned char       frame_count,
    unsigned char* frame_data
)
{
    unsigned char usb_buf[64];

    /*-----------------------------------------------------*\
    | Zero out buffer                                       |
    \*-----------------------------------------------------*/
    memset(usb_buf, 0x00, sizeof(usb_buf));

    /*-----------------------------------------------------*\
    | Set up Lighting Control packet                        |
    | TODO: Determine correct packet structure for G110     |
    \*-----------------------------------------------------*/
    usb_buf[0x00] = 0x12;
    usb_buf[0x01] = 0xFF;
    usb_buf[0x02] = 0x0C;
    usb_buf[0x03] = 0x3D;
    usb_buf[0x05] = zone;
    usb_buf[0x07] = frame_count;

    /*-----------------------------------------------------*\
    | Copy in frame data                                    |
    \*-----------------------------------------------------*/
    memcpy(&usb_buf[0x08], frame_data, frame_count * 4);

    /*-----------------------------------------------------*\
    | Send packet                                           |
    \*-----------------------------------------------------*/
    hid_write(dev, usb_buf, 64);
    hid_read(dev, usb_buf, 20);
}

void LogitechG110Controller::SendMode
(
    unsigned char       zone,
    unsigned char       mode,
    unsigned short      speed,
    unsigned char       red,
    unsigned char       green,
    unsigned char       blue
)
{
    unsigned char usb_buf[20];

    /*-----------------------------------------------------*\
    | Zero out buffer                                       |
    \*-----------------------------------------------------*/
    memset(usb_buf, 0x00, sizeof(usb_buf));

    /*-----------------------------------------------------*\
    | Set up Lighting Control packet                        |
    | TODO: Determine correct packet structure for G110     |
    \*-----------------------------------------------------*/
    usb_buf[0x00] = 0x11;
    usb_buf[0x01] = 0xFF;
    usb_buf[0x02] = 0x0D;
    usb_buf[0x03] = 0x3D;
    usb_buf[0x04] = zone;

    usb_buf[0x05] = mode;

    usb_buf[0x06] = red;
    usb_buf[0x07] = green;
    usb_buf[0x08] = blue;

    speed = 100 * speed;
    if (mode == LOGITECH_G110_MODE_CYCLE)
    {
        usb_buf[0x0B] = speed >> 8;
        usb_buf[0x0C] = speed & 0xFF;
        usb_buf[0x0D] = 0x64;
    }
    else if (mode == LOGITECH_G110_MODE_BREATHING)
    {
        usb_buf[0x09] = speed >> 8;
        usb_buf[0x0A] = speed & 0xFF;
        usb_buf[0x0C] = 0x64;
    }

    /*-----------------------------------------------------*\
    | Send packet                                           |
    \*-----------------------------------------------------*/
    hid_write(dev, usb_buf, 20);
    hid_read(dev, usb_buf, 20);
}
