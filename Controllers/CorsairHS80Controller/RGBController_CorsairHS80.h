/*---------------------------------------------------------*\
| RGBController_CorsairHS80.h                               |
|                                                           |
|   RGBController for Corsair HS80 Headset                  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "CorsairHS80Controller.h"

class RGBController_CorsairHS80 : public RGBController
{
public:
    RGBController_CorsairHS80(CorsairHS80Controller* controller_ptr);
    ~RGBController_CorsairHS80();

    void        SetupZones();
    void        ResizeZone(int zone, int new_size);

    void        DeviceUpdateLEDs();
    void        UpdateZoneLEDs(int zone);
    void        UpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    CorsairHS80Controller*  controller;
};
