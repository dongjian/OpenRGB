/*-----------------------------------------*\
|  DrevoKeyboardController.cpp              |
|                                           |
|  Driver for Drevo RGB keyboardlighting    |
|  controller                               |
|                                           |
|  Dennis blokland (diogotr7)    1/1/2024   |
\*-----------------------------------------*/

#include <cstring>
#include "DrevoKeyboardController.h"


//0xFFFFFFFF indicates an unused entry in matrix
constexpr unsigned int NA = 0xFFFFFFFF;
constexpr size_t BUFFER_SIZE = 32;
constexpr size_t MAX_LED_COUNT = 4;

static const unsigned int rgb_led_index[6][17] =
{
    {0x29,    NA,		0x3a,     0x3b,       0x3c,       0x3d,      0x3e,     0x3f,     0x40,    0x41,    0x42,      0x43,      0x44,     0x45,  0x46,    0x47 ,   0x48},
    {0x35,    0x1e,     0x1f,     0x20,       0x21,       0x22,      0x23,     0x24,     0x25,    0x26,    0x27,      0x2d,      0x2e,     0x2a,  0x49,    0x4a,    0x4b},
    {0x2b,    0x14,     0x1a,     0x08,       0x15,       0x17,      0x1c,     0x18,     0x0c,    0x12,    0x13,      0x2f,      0x30,     0x31,  0x4c,    0x4d,    0x4e},
    {0x39,    0x04,     0x16,     0x07,       0x09,       0x0a,      0x0b,     0x0d,     0x0e,    0x0f,    0x33,      0x34,      NA,       0x28,    NA,      NA,      NA},
    {0xe1,    NA,		0x1d,     0x1b,       0x06,       0x19,      0x05,     0x11,     0x10,    0x36,    0x37,      0x38,      NA,       0xe5,    NA,      0x52,    NA},
    {0xe0,    0xe3 ,    0xe2 ,    NA,         NA,         NA,        0x2c,     NA,       NA,      NA,      0xe6,      0xed,      0x65,     0xe4,  0x50,    0x51,    0x4f}
};

DrevoKeyboardController::DrevoKeyboardController(hid_device* dev_handle, const char* path)
{
    dev = dev_handle;
    location    = path;
}

DrevoKeyboardController::~DrevoKeyboardController()
{

}

std::string DrevoKeyboardController::GetDeviceLocation()
{
    return("HID: " + location);
}

void DrevoKeyboardController::SendDirect(RGBColor* colors, unsigned int num_colors) {
    unsigned char buf[BUFFER_SIZE] = {0};
    buf[0] = 0x06;
    buf[1] = 0xbe;
    buf[2] = 0x19;
    buf[3] = 0x00;
    buf[4] = 0x01;
    buf[5] = 0x01;
    buf[6] = 0x0e;

    int count = 0;
    size_t color_idx = 0;

    while (color_idx < num_colors) {
        unsigned int row = color_idx % 6;
        unsigned int col = color_idx / 6;

        if (row < 6 && col < 17) {
            unsigned int led_index = rgb_led_index[row][col];
            if (led_index != NA) {
                unsigned int color_pos = count * 4;

                buf[7 + count] = led_index;
                buf[12 + color_pos] = RGBGetRValue(colors[color_idx]);
                buf[13 + color_pos] = RGBGetGValue(colors[color_idx]);
                buf[14 + color_pos] = RGBGetBValue(colors[color_idx]);

                ++count;

                if (count == MAX_LED_COUNT) {
                    hid_write(dev, buf, BUFFER_SIZE);
                    count = 0;
                }
            }
        }
        ++color_idx;
    }

    // Final flush
    if (count > 0) {
        hid_write(dev, buf, BUFFER_SIZE);
    }
}

