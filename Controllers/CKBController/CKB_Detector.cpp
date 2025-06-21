/*---------------------------------------------------------*\
| A4TechDetector.cpp                                        |
|                                                           |
|   Detector for CKB Keyboards                             `|
|                                                           |
|      Sennaton                               June 20, 2025 |
|                                                           |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-only                   |
\*---------------------------------------------------------*/

/*-----------------------------------------------------*\
| OpenRGB includes                                      |
\*-----------------------------------------------------*/
#include <hidapi.h>
#include "Detector.h"
#include <iostream>
#include <filesystem>

/*-----------------------------------------------------*\
| CKB specific includes                                 |
\*-----------------------------------------------------*/
#include "RGBController_CKB.h"
#include "RGBController_CKB.h"
#include "RGBController_CKB.cpp"





void AddCKB()
{

    namespace fs = std::filesystem;
    int filecounter = 1;
    std::stringstream ss;
    ss << "/dev/input/ckb";
    ss << filecounter;
    while (filecounter <= 9){
        ss.str("");
        ss.clear();
        ss << "/dev/input/ckb";
        ss << filecounter;
        filecounter += 1;
        if(fs::exists( ss.str())) {
            RGBController_CKB* rgb_controller           = new RGBController_CKB(filecounter-1);
            std::stringstream KBName;
            KBName << "CKB ";
            KBName << filecounter-1;
            rgb_controller->name                        = KBName.str();

            ResourceManager::get()->RegisterRGBController(rgb_controller);
        }
    }
}


REGISTER_DETECTOR("CKB",  AddCKB);
