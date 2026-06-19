#ifndef MOTOR_H
#define MOTOR_H

#include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <iostream>
#include <map>
#include <string>
#include "esp_dsp.h"
#include "config.h"
#include <AccelStepper.h>
#include "OLed.h"

class Motor
{
    public:
        Motor(Display& _display);
        void init();
        void move(int steps, int direction, float current_freq, const std::map<std::string, float> Frequenzen);

    private:
        Display& OLED;
        private:
        float lastFreq = 0.0;
        unsigned long lastMoveTime = 0;
        int moveCounter = 0;

};
#endif