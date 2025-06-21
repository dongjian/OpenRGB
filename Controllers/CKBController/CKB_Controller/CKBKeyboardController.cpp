/*---------------------------------------------------------*\
| CKBKeyboardController.cpp                                 |
|                                                           |
|   Driver for A4Tech Bloody B820R Keyboard                 |
|                                                           |
|   Mohammed Julfikar Ali Mahbub (o-julfikar)   01 Apr 2024 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

#include "CKBKeyboardController.h"
#include "StringUtils.h"
#include <sstream>
#include <iostream>
#include <iomanip>
#include <format>

/*-------------------------------------------------------------------------------------*\
| The controller for this device should pass a packet of 64 bytes where the subsequent  |
| two packets are for RED, GREEN, and BLUE respectively. The first 6 bytes are control  |
| or information bytes and colors bytes starts from index 6. Moreover, the first pack-  |
| et of each RGB contains color for 58 keys and the rest (104 - 58 == 46) are send on   |
| the second packet.                                                                    |
\*-------------------------------------------------------------------------------------*/






void CKBKeyboardController::SetLEDDirect(std::vector<RGBColor> colors)
{

    std::string hexchars[16] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "a", "b", "c", "d", "e", "f" };

    unsigned char* byte_ptr_uc = reinterpret_cast<unsigned char*>(&colors);
    std::string hexString = ":";

    for(int i=0; i<sizeof(colors); ++i){
        hexString += hexchars[static_cast<int>(byte_ptr_uc[i])];
    }


    std::string out = ("echo " + hexString + " | hexdump -v -e '1/1 \"%02X\"' > /tmp/ckbpipe000");


    system( out.c_str() );

}
