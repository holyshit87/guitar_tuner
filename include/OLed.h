#ifndef OLED_H
#define OLED_H
#include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <map>
#include "esp_dsp.h"
#include "config.h"

class Display
{
    public:
        Display();
        void init();
        void show_text(std::string text);
        void drawArrowUp(const std::string& key);   
        void drawArrowDown(const std::string& key);
        void drawCheckmark(int x, int y, int size, const std::string& key);
};

#endif