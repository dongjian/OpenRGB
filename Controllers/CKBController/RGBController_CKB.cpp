/*---------------------------------------------------------*\
| RGBController_CKB.cpp                                     |
|                                                           |
|   RGBController for CKB keyboard                          |
|                                                           |
|   Sennaton                                June 20, 2025   |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#include "RGBController_CKB.h"
#include "qobject.h"
#include <iostream>
#include <sstream>
#include <string>
#include <iomanip>

//0xFFFFFFFF indicates an unused entry in matrix
#define NA  0xFFFFFFFF
#define CKB_MATRIX_MAP_HEIGHT 6
#define CKB_MATRIX_MAP_WIDTH 21
#define CKB_MATRIX_CELL_COUNT ( CKB_MATRIX_MAP_HEIGHT * CKB_MATRIX_MAP_WIDTH )



/* The total byte count for all colors is 'number of matrix cells' times '3 color components' */
#define CUSTOM_COLOR_ARRAY_BYTE_COUNT ( CKB_MATRIX_CELL_COUNT * 3 )

static unsigned int matrix_map[CKB_MATRIX_MAP_HEIGHT][CKB_MATRIX_MAP_WIDTH] =
    { {  0,  NA,  12,  18,  24,  30,  36,  42,  48,  54,  60,  66,  72,  78,  84,  90,  96,   NA,  NA,  NA,  NA },
      {  1,   7,  13,  19,  25,  31,  37,  43,  49,  55,  61,  67,  73,  79,  85,  91,  97,  103, 109, 115, 121 },
      {  2,   8,  14,  20,  26,  32,  38,  44,  50,  56,  62,  68,  74,  80,  86,  92,  98,  104, 110, 116,  NA },
      {  3,   9,  15,  21,  27,  33,  39,  45,  51,  57,  63,  69,  75,  81,  NA,  NA,  NA,  105, 111, 117, 122 },
      {  4,  10,  16,  22,  28,  34,  40,  46,  52,  58,  64,  70,  NA,  82,  NA,  94,  NA,  106, 112, 118,  NA },
      {  5,  11,  17,  NA,  NA,  NA,  47,  NA,  NA,  NA,  65,  71,  77,  83,  89,  95, 101,  113,  NA, 119, 124 } };

static std::string keynames[127]{
    "esc",      "grave",     "tab",         "caps",     "lshift",   "lctrl",
    "",         "1",        "q",            "a",        "z",        "lwin",
    "f1",       "2",        "w",            "s",        "x",        "lalt",
    "f2",       "3",        "e",            "d",        "c",        "",
    "f3",       "4",        "r",            "f",        "v",        "",
    "f4",       "5",        "t",            "g",        "b",        "",
    "f5",       "6",        "y",            "h",        "n",        "",
    "f6",       "7",        "u",            "j",        "m",        "space",
    "f7",       "8",        "i",            "k",        "comma",    "",
    "f8",       "9",        "o",            "l",        "dot",      "",
    "f9",       "0",        "p",            "colon",    "slash",    "ralt",
    "f10",      "minus",    "lbrace",       "quote",    "",         "fn",
    "f11",      "equal",    "rbrace",       "",         "",         "rmenu",
    "f12",      "bspace",   "bslash",       "enter",    "rshift",   "rctrl",
    "prtscn",   "ins",      "del",          "",         "",         "left",
    "scroll",   "home",     "end",          "",         "up",       "down",
    "pause",    "pgup",     "pgdn",         "",         "",         "right",
    "",         "numlock",  "num7",         "num4",     "num1",     "",
    "",         "numslash", "num8",         "num5",     "num2",     "num0",
    "",         "numstar",  "num9",         "num6",     "num3",     "numdot",
    "",         "numminus", "numplus",      ""          "",         "numenter","",""
};

/**------------------------------------------------------------------*\
    @name CKB Keyboard
    @category Keyboard
    @type USB
    @save :robot:
    @direct :rotating_light:
    @effects :white_check_mark:
    @detectors DetectCKBKeyboards
    @comment
\*-------------------------------------------------------------------*/

RGBController_CKB::RGBController_CKB(int filecounter/*CKBKeyboardController* controller_ptr*/)
{
    //controller  = controller_ptr;

    name        = "CKB Keyboard Device";
    vendor      = "CKB";
    type        = DEVICE_TYPE_KEYBOARD;
    description = "CKB Keyboard Device";
    location    = "None";
    serial      = "";


    counter = filecounter;

    mode SingleKey;
    SingleKey.name           = "Direct";
    SingleKey.value          = 1;
    SingleKey.flags          = MODE_FLAG_HAS_RANDOM_COLOR | MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_PER_LED_COLOR;
    //SingleKey.speed_min      = 1;
    //SingleKey.speed_max      = 1;
    //SingleKey.brightness_min = 0;
    //SingleKey.brightness_max = 255;
    SingleKey.colors_min     = 1;
    SingleKey.colors_max     = 255;
    //SingleKey.speed          = 255;
    SingleKey.brightness     = 1;
    SingleKey.color_mode     = MODE_COLORS_PER_LED;
    SingleKey.colors.resize(1);
    modes.push_back(SingleKey);


    SetupZones();
}

RGBController_CKB::~RGBController_CKB()
{
    /*---------------------------------------------------------*\
    | Delete the matrix map                                     |
    \*---------------------------------------------------------*/
    for(unsigned int zone_index = 0; zone_index < zones.size(); zone_index++)
    {
        if(zones[zone_index].matrix_map != NULL)
        {
            delete zones[zone_index].matrix_map;
        }
    }

    //delete controller;
}

void RGBController_CKB::SetupZones()
{
    zone new_zone;

    new_zone.name               = "Keyboard";
    new_zone.type               = ZONE_TYPE_MATRIX;
    new_zone.leds_min           = CKB_MATRIX_CELL_COUNT;
    new_zone.leds_max           = CKB_MATRIX_CELL_COUNT;
    new_zone.leds_count         = CKB_MATRIX_CELL_COUNT;
    new_zone.matrix_map         = new matrix_map_type;
    new_zone.matrix_map->height = CKB_MATRIX_MAP_HEIGHT;
    new_zone.matrix_map->width  = CKB_MATRIX_MAP_WIDTH;
    new_zone.matrix_map->map    = (unsigned int *)&matrix_map;

    zones.push_back(new_zone);

    for(int led_idx = 0; led_idx < CKB_MATRIX_CELL_COUNT; led_idx++)
    {
        //if (keynames[led_idx] != ""){
        led new_led;

        new_led.name = "Keyboard LED ";
        new_led.name.append(keynames[led_idx]);
        //new_led.name.append(std::to_string(led_idx));

        leds.push_back(new_led);
        //}
    }

    SetupColors();
}

void RGBController_CKB::ResizeZone(int /*zone*/, int /*new_size*/)
{
    /*---------------------------------------------------------*\
    | This device does not support resizing zones               |
    \*---------------------------------------------------------*/
}

void RGBController_CKB::UpdateLED(int ids)
{
    unsigned char color_data[CUSTOM_COLOR_ARRAY_BYTE_COUNT];

    std::stringstream command;

    for(int led_idx = 0; led_idx < CKB_MATRIX_CELL_COUNT; led_idx++)
    {
        color_data[(3 * led_idx) + 0] = RGBGetRValue(colors[led_idx]);
        color_data[(3 * led_idx) + 1] = RGBGetGValue(colors[led_idx]);
        color_data[(3 * led_idx) + 2] = RGBGetBValue(colors[led_idx]);

        std::stringstream ss;
        alignas(8) int red = (int) (RGBGetRValue(colors[led_idx]));
        alignas(8) int green = (int) (RGBGetGValue(colors[led_idx]));
        alignas(8) int blue = (int) (RGBGetBValue(colors[led_idx]));

        //std::vector<char> byte_data = {red, green, blue}
        ss << std::hex;

        ss << std::hex << std::setfill('0')<< std::setw(2) << red;
        ss << std::hex << std::setfill('0')<< std::setw(2) << green;
        ss << std::hex << std::setfill('0')<< std::setw(2) << blue;

        std::string rgb =  ss.str();

        std::string keyname = keynames[led_idx];
        if (keyname != "" && (ids == led_idx || ids == -1) ){
        std::stringstream out;
        out << ("echo " "\"rgb " + keyname  + ":" + rgb + "ff\\n\"");

        command << out.str();
        }

    }
    command << "> /dev/input/ckb";
    command << std::to_string(counter);
    command << "/cmd";
    system(command.str().c_str() );
}


int ledid = -1;
void RGBController_CKB::DeviceUpdateLEDs(){
    UpdateLED(ledid);
    ledid = -1;
}

void RGBController_CKB::UpdateZoneLEDs(int /*zone*/)
{
    UpdateLED(-1);
}

void RGBController_CKB::UpdateSingleLED(int id)
{
    ledid = id;
   UpdateLED(id);
}

void RGBController_CKB::SetCustomMode()
{
    DeviceUpdateLEDs();

}

void RGBController_CKB::DeviceUpdateMode()
{
    DeviceUpdateLEDs();

}

void SetCustomMode();


