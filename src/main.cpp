#include <Arduino.h>
#include <driver/i2s.h>
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include "esp_dsp.h"
#include "config.h"
#include "Audioprocessor.h"
#include "OLed.h"
#include "Motor.h"

static const char *TAG = "main";

__attribute__((aligned(16)))
float buffer[N_SAMPLES];

// Window coefficients
__attribute__((aligned(16)))
float wind[N_SAMPLES];

// working complex array
__attribute__((aligned(16)))
float y_cf[N_SAMPLES * 2];

__attribute__((aligned(16)))
float sum_y[N_SAMPLES / 2];

Audioprocessor I2S;
Display OLED;
Motor Step(OLED);

float current_freq = 0.0;
std::map<std::string, float> Frequenzen;

void setup() {
    Serial.begin(115200);

    Frequenzen["E2"] = 82.4;
    Frequenzen["A2"] = 110.0;
    Frequenzen["D3"] = 146.8;
    Frequenzen["G3"] = 196.0;
    Frequenzen["B3"] = 246.9;
    Frequenzen["E4"] = 329.6;

    

    delay(500); 

    OLED.init();
    Step.init();
  
    
  
}
    


void loop(){

    I2S.fft(y_cf, sum_y);
    current_freq = I2S.mean(y_cf, sum_y);
    Step.move(500, 1, current_freq, Frequenzen); 


    delay(100); // Kurze Atempause für den Prozessor

}