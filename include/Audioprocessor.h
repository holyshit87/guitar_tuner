#ifndef AUDIOPROCESSOR_H
#define AUDIOPROCESSOR_H

#include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "esp_dsp.h"
#include "config.h"

class Audioprocessor{

    private: 
        float noiseFloor = -50.0;
        float signalPeak = -60.0;

    public:
        Audioprocessor();
        Audioprocessor(const Audioprocessor& a);


        void i2s_data(float *buffer);
        void fft(float *y_cf, float *sum_y);
        float frequency(float *y_cf, float*sum_y);
        float mean(float *y_cf, float *sum_y);

};

#endif 