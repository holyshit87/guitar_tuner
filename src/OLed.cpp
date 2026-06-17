#include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <map>
#include "esp_dsp.h"
#include "config.h"
#include "OLed.h"

static const char* TAG = "DISPLAY";
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

Display::Display() {}

void Display::init(){
    Serial.begin(115200);
    
    // I2C starten
    Wire.begin(OLED_SDA, OLED_SCL);
    delay(100); // Kurze Pause für den I2C Bus

    // Nur EINMAL initialisieren und prüfen
    if(!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println(F("SSD1306 Initialisierung fehlgeschlagen!"));
        while(true); // Stop bei Fehler
    }
    
    oled.clearDisplay();
    oled.display();
}

void Display::show_text(std::string text){
    
    oled.clearDisplay();
    oled.setTextSize(2); // Textgröße 2 reicht völlig und passt ins Display!
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(5, 20); // Höher ansetzen bei Textgröße 2
    oled.println(text.c_str());
    oled.display();
}


void Display::drawArrowUp(const std::string& key){
    oled.clearDisplay();
    
    // Text direkt zeichnen statt show_text() aufzurufen (verhindert Buffer-Konflikte)
    oled.setTextSize(3);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 20);
    oled.println(key.c_str());
    
    // Pfeil nach oben zeichnen
    oled.drawTriangle(85, 45, 100, 15, 115, 45, SSD1306_WHITE);
    oled.display();
}

void Display::drawArrowDown(const std::string& key){
    oled.clearDisplay();
    
    oled.setTextSize(3);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 20);
    oled.println(key.c_str());
    
    // Pfeil nach unten zeichnen
    oled.drawTriangle(85, 15, 100, 45, 115, 15, SSD1306_WHITE);
    oled.display();
}

void Display::drawCheckmark(int x, int y, int size, const std::string& key) {
    // x, y ist die linke obere Ecke des Hakens
    oled.clearDisplay();
    show_text(key);
    // Erste kurze Linie (nach unten rechts)
    int xStart1 = x;
    int yStart1 = y + (size / 2);
    int xEnd1 = x + (size / 3);
    int yEnd1 = y + size;
    
    // Zweite lange Linie (von der Mitte nach oben rechts)
    int xStart2 = xEnd1;
    int yStart2 = yEnd1;
    int xEnd2 = x + size;
    int yEnd2 = y;

    // Linien auf dem Display zeichnen
    oled.drawLine(xStart1, yStart1, xEnd1, yEnd1, SSD1306_WHITE);
    oled.drawLine(xStart2, yStart2, xEnd2, yEnd2, SSD1306_WHITE);
    oled.display();
}
