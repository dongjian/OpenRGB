/*---------------------------------------------------------*\
| CMARGBGen2A1Controller.cpp                                |
|                                                           |
|   Driver for Cooler Master ARGB Gen 2 A1 controller       |
|                                                           |
|   Morgan Guimard (morg)                       26 Jun 2022 |
|   Fabian R (kderazorback)                     11 Aug 2023 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#include <cstring>
#include "CMARGBGen2A1Controller.h"
#include "StringUtils.h"

CMARGBGen2A1controller::CMARGBGen2A1controller(hid_device* dev_handle, const hid_device_info& info)
{
    dev                 = dev_handle;
    location            = info.path;

    /*---------------------------------------------*\
    | Setup direct mode on start                    |
    \*---------------------------------------------*/
    SetupDirectMode();
}

CMARGBGen2A1controller::~CMARGBGen2A1controller()
{
    hid_close(dev);
}

std::string CMARGBGen2A1controller::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string CMARGBGen2A1controller::GetSerialString()
{
    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

void CMARGBGen2A1controller::SaveToFlash()
{
    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    usb_buf.fill(0x00);

    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_FLASH;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));
}

void CMARGBGen2A1controller::SetupDirectMode()
{
    ResetDevice();

    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    /*---------------------------------------------*\
    | Switch to direct mode                          |
    \*---------------------------------------------*/
    usb_buf[1]  = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2]  = CM_ARGB_GEN2_A1_HW_MODE_SETUP;
    usb_buf[3]  = CM_ARGB_GEN2_A1_WRITE;
    usb_buf[4]  = CM_ARGB_GEN2_A1_CHANNEL_ALL;             // CHANNEL
    usb_buf[5]  = CM_ARGB_GEN2_A1_SUBCHANNEL_ALL;          // SUBCHANNEL
    usb_buf[6]  = CM_ARGB_GEN2_A1_CUSTOM_MODE;
    usb_buf[7]  = CM_ARGB_GEN2_A1_SPEED_HALF;
    usb_buf[8]  = CM_ARGB_GEN2_A1_BRIGHTNESS_MAX;
    usb_buf[9]  = 0xFF;                                    // R
    usb_buf[10] = 0xFF;                                    // G
    usb_buf[11] = 0xFF;                                    // B

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_SHORT));

    std::vector<RGBColor> colorOffChain;
    colorOffChain.push_back(0);
    for(unsigned int channel = 0; channel < CM_ARGB_GEN2_A1_CHANNEL_COUNT; channel++)
    {
        SendChannelColors(channel, CM_ARGB_GEN2_A1_SUBCHANNEL_ALL, colorOffChain);
    }

    for(unsigned int channel = 0; channel < CM_ARGB_GEN2_A1_CHANNEL_COUNT; channel++)
    {
        SetCustomSequence(channel);
    }

    software_mode_activated = true;
}

void CMARGBGen2A1controller::SetupZoneSize(unsigned int zone_id, unsigned int size)
{
    /*---------------------------------------------*\
    | Set the mode sequence to full static          |
    | (01 for static)                               |
    |                                               |
    | This device stores 2 distinct values          |
    | - effect speed                                |
    | - approximated zone size                      |
    |                                               |
    | It's probably based on standard ARGB sizes    |
    | Still, the 06 value has some mystery.         |
    |                                               |
    | ES= effect speed                              |
    | LC= LEDs count                                |
    |                                               |
    | ES LC                                         |
    | -----                                         |
    | 0a 06                                         |
    | 09 06                                         |
    | 08 07                                         |
    | 07 08                                         |
    | 06 0a                                         |
    | 05 0c                                         |
    | 04 0f                                         |
    | 03 14                                         |
    | 02 1e                                         |
    | 01 3c                                         |
    \*---------------------------------------------*/

    const std::array<unsigned char, 10> gaps =
    {
        0x05, 0x06, 0x07, 0x08, 0x0A, 0x0C, 0x0F, 0x14, 0x1E, 0x3C
    };

    unsigned char speed = 0x0A;

    for(unsigned int g = 0; g < 10; g++)
    {
        if(size <= gaps[g])
        {
            break;
        }

        speed--;
    }

    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    usb_buf.fill(0x00);

    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_SIZES;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;
    usb_buf[4] = 1 << zone_id;

    usb_buf[5] = speed;
    usb_buf[6] = size;

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));

    /*---------------------------------------------*\
    | Refresh direct mode to cycle the strips       |
    | with the new length                           |
    \*---------------------------------------------*/
    if(software_mode_activated)
    {
        SetupDirectMode();
    }
}

void CMARGBGen2A1controller::SendChannelColors(unsigned int zone_id, unsigned int subchannel_id, std::vector<RGBColor> colors)
{
    /*---------------------------------------------*\
    | Create the color data array                   |
    \*---------------------------------------------*/
    std::vector<unsigned char> color_data   = CreateColorData(colors);
    std::vector<unsigned char>::iterator it = color_data.begin();

    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    // Validate shift amounts for zone and subchannel IDs
    if(zone_id >= sizeof(unsigned int) * 8 || subchannel_id >= sizeof(unsigned int) * 8)
    {
        LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Invalid zone or subchannel ID");
        return;
    }

    // Validate color data size
    if(color_data.size() > (CM_ARGB_GEN2_A1_PACKETS_PER_CHANNEL * CM_ARGB_GEN2_A1_PACKET_LENGTH))
    {
        LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Color data exceeds maximum packet capacity");
        return;
    }

    /*----------------------------------------------------*\
    | Break-up color data in packet/s                      |
    \*----------------------------------------------------*/
    for(unsigned int pckt_idx = 0; pckt_idx < CM_ARGB_GEN2_A1_PACKETS_PER_CHANNEL && it != color_data.end(); pckt_idx++)
    {
        usb_buf.fill(0x00);
        unsigned int offset = 1;

        // Header size check (1 + 5 bytes for header)
        if((offset + 5) >= CM_ARGB_GEN2_A1_PACKET_LENGTH)
        {
            LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Packet header overflow prevented");
            return;
        }

        try
        {
            // Packet header
            usb_buf.at(offset++) = pckt_idx;
            usb_buf.at(offset++) = CM_ARGB_GEN2_A1_SET_RGB_VALUES;
            usb_buf.at(offset++) = CM_ARGB_GEN2_A1_WRITE;
            usb_buf.at(offset++) = 1u << zone_id;
            usb_buf.at(offset++) = 1u << subchannel_id;

            // Fill packet with color data
            while(it != color_data.end() && offset < CM_ARGB_GEN2_A1_PACKET_LENGTH)
            {
                usb_buf.at(offset++) = *it;
                ++it;
            }

            // Mark as end packet if needed
            if(pckt_idx >= CM_ARGB_GEN2_A1_PACKETS_PER_CHANNEL - 1 || it == color_data.end())
            {
                usb_buf.at(1) = pckt_idx + 0x80;
            }
        }
        catch(const std::out_of_range& e)
        {
            LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Buffer access out of bounds");
            return;
        }

        // Send packet
        if(hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH) < 0)
        {
            LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Error sending color data to device: %ls", hid_error(dev));
            return;
        }

        /*----------------------------*\
        | Await an ack as it signals   |
        | that the command was         |
        | successfully processed.      |
        | Also helps in keeping the    |
        | timings as tight as possible |
        \*----------------------------*/
        std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> ack_buf{};
        int res = hid_read_timeout(dev, ack_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH, CM_ARGB_GEN2_A1_ACK_TIMEOUT);

        if(res < 0)
        {
            LOG_ERROR("[Cooler Master ARGB Gen 2 A1] Error reading acknowledgment: %ls", hid_error(dev));
            return;
        }
        LOG_DEBUG("[Cooler Master ARGB Gen 2 A1] %s acknowledgment for packet %d [channel %d -> subchannel %d]",
                  (res > 0) ? "Received" : "No", pckt_idx + 1, zone_id + 1, subchannel_id + 1);
    }

    /*---------------------------------------------*\
    | Next channel needs some delay as well         |
    \*---------------------------------------------*/
    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_SHORT));
}

void CMARGBGen2A1controller::SetMode(unsigned int mode_value, unsigned char speed, unsigned char brightness, RGBColor color, bool random)
{
    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    /*---------------------------------------------*\
    | Switch to hardware mode if needed             |
    \*---------------------------------------------*/
    if(software_mode_activated)
    {
        usb_buf.fill(0x00);

        usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
        usb_buf[2] = CM_ARGB_GEN2_A1_LIGHTNING_CONTROL;
        usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;

        hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

        software_mode_activated = false;

        std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));
    }

    /*---------------------------------------------*\
    | Set the mode values and write to the device   |
    \*---------------------------------------------*/
    usb_buf.fill(0x00);

    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_HW_MODE_SETUP;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;

    usb_buf[4] = CM_ARGB_GEN2_A1_CHANNEL_ALL;
    usb_buf[5] = CM_ARGB_GEN2_A1_SUBCHANNEL_ALL;

    usb_buf[6] = mode_value;

    bool is_custom_mode = (mode_value == CM_ARGB_GEN2_A1_CUSTOM_MODE);

    if(is_custom_mode)
    {
        usb_buf[7]  = CM_ARGB_GEN2_A1_SPEED_MAX;
        usb_buf[8]  = CM_ARGB_GEN2_A1_BRIGHTNESS_MAX;
        usb_buf[9]  = 0xFF;                                // R
        usb_buf[10] = 0xFF;                                // G`
        usb_buf[11] = 0xFF;                                // B
    }
    else
    {
        usb_buf[7]  = speed;
        usb_buf[8]  = brightness;
        usb_buf[9]  = RGBGetRValue(color);
        usb_buf[10] = RGBGetGValue(color);
        usb_buf[11] = RGBGetBValue(color);
        usb_buf[12] = random;
    }

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));

    if(is_custom_mode)
    {
        for(unsigned int channel = 0; channel < CM_ARGB_GEN2_A1_CHANNEL_COUNT; channel++)
        {
            SetCustomSequence(channel);
        }
    }
}

std::vector<unsigned char> CMARGBGen2A1controller::CreateColorData(std::vector<RGBColor> colors)
{
    std::vector<unsigned char> color_data;

    for(unsigned int c = 0; c < colors.size(); c++)
    {
        color_data.push_back(RGBGetRValue(colors[c]));
        color_data.push_back(RGBGetGValue(colors[c]));
        color_data.push_back(RGBGetBValue(colors[c]));
    }

    return(color_data);
}

void CMARGBGen2A1controller::SetCustomSequence(unsigned int zone_id)
{
    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    /*---------------------------------------------*\
    | Set custom speed for sequence mode            |
    \*---------------------------------------------*/
    usb_buf.fill(0x00);

    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_CUSTOM_SPEED;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;
    usb_buf[4] = 1 << zone_id; // CHANNEL
    usb_buf[5] = 0x32;

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_SHORT));

    SetPipelineStaticSequence(zone_id);
}

void CMARGBGen2A1controller::SetPipelineStaticSequence(unsigned int zone_id)
{
    /*------------------------------------------------*\
    | Set the mode sequence to full static             |
    | All steps on the effect pipeline to 0x01 STATIC  |
    \*------------------------------------------------*/
    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    usb_buf.fill(CM_ARGB_GEN2_A1_STATIC_MODE);

    usb_buf[0] = 0x00;
    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_CUSTOM_SEQUENCES;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;
    usb_buf[4] = 1 << zone_id;

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));
}

void CMARGBGen2A1controller::ResetDevice()
{
    std::array<unsigned char, CM_ARGB_GEN2_A1_PACKET_LENGTH> usb_buf{};

    usb_buf[1] = CM_ARGB_GEN2_A1_COMMAND;
    usb_buf[2] = CM_ARGB_GEN2_A1_RESET;
    usb_buf[3] = CM_ARGB_GEN2_A1_WRITE;

    hid_write(dev, usb_buf.data(), CM_ARGB_GEN2_A1_PACKET_LENGTH);

    std::this_thread::sleep_for(std::chrono::milliseconds(CM_ARGB_GEN2_A1_SLEEP_LONG));
}
