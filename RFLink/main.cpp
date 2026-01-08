// *********************************************************************************************************************************
// * Arduino Project RFLink32 https://github.com/couin3/RFLink (Branch esp)
// * Portions Free Software 2018..2020 StormTeam - Marc RIVES
// * Portions Free Software 2015..2016 StuntTeam - (RFLink R29~R33)
// * Portions © Copyright 2010..2015 Paul Tonkes (original Nodo 3.7 code)
// * Portions GPLv3 2021 Christophe Painchaud
// *
// *                                       RFLink32
// *
// ********************************************************************************************************************************
// * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License
// * as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
// * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty
// * of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more details.
// * You received a copy of the GNU General Public License along with this program in file 'COPYING.TXT'.
// * For more information on GPL licensing: http://www.gnu.org/licenses
// ********************************************************************************************************************************

// ****************************************************************************
#include <Arduino.h>
#include "RFLink.h"

// Early debug for ESP32-C3 boot issues
void earlyDebug() {
    Serial.begin(115200);
    #if ARDUINO_USB_CDC_ON_BOOT
    unsigned long start = millis();
    while (!Serial && (millis() - start < 3000)) delay(10);
    #endif
    Serial.println(F("\n\n=== EARLY BOOT DEBUG ==="));
    Serial.println(F("main.cpp: Before RFLink::setup()"));
    Serial.flush();
}

void setup()
{
    earlyDebug();
    Serial.println(F("Calling RFLink::setup()..."));
    Serial.flush();
    RFLink::setup();
    Serial.println(F("RFLink::setup() completed!"));
}

void loop()
{
    RFLink::mainLoop();
}

/*********************************************************************************************/