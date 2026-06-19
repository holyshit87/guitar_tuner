 #include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <array>
#include <vector>
#include "esp_dsp.h"
#include "config.h"
#include "Audioprocessor.h"


static const char* TAG = "AUDIO";


Audioprocessor::Audioprocessor()

{
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 1024,
        .use_apll = false

    };

    i2s_pin_config_t pin_config = {

        .bck_io_num = I2S_SCK,
        .ws_io_num = I2S_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_SD
    };

    esp_err_t ret1;
    ret1 = dsps_fft2r_init_fc32(NULL, CONFIG_DSP_MAX_FFT_SIZE);

    if (ret1  != ESP_OK) {

        ESP_LOGE(TAG, "Not possible to initialize FFT. Error = %i", ret1);
        return;

    }

    esp_err_t ret2;
    ret2 = i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);

    if (ret2 == ESP_OK) {

        i2s_set_pin(I2S_PORT, &pin_config);
        i2s_start(I2S_PORT);

    }
    else ESP_LOGE(TAG, "I2S Error = %i", ret2);

}


void Audioprocessor::i2s_data(float *buffer)
{
    int32_t sample = 0;
    size_t bytes_read;

    for(int i = 0; i < N_SAMPLES; i++) {

        esp_err_t result = i2s_read(I2S_PORT, &sample, sizeof(sample), &bytes_read, portMAX_DELAY);

        if (result == ESP_OK && bytes_read > 0) buffer[i] = (sample >>= 8);
        else ESP_LOGE(TAG, "I2S read failed!");
    }
}


void Audioprocessor::fft(float *y_cf, float *sum_y)
{
    i2s_data(buffer);

    // Hanning Window anwenden
    dsps_wind_hann_f32(wind, N_SAMPLES);

    for (int i = 0 ; i < N_SAMPLES ; i++) {
        y_cf[i * 2] = buffer[i] * wind[i];
        y_cf[i * 2 + 1] = 0;
    }


    // FFT ausführen
    dsps_fft2r_fc32(y_cf, N_SAMPLES);
    dsps_bit_rev_fc32(y_cf, N_SAMPLES);
    dsps_cplx2reC_fc32(y_cf, N_SAMPLES);


    // Amplitudenspektrum berechnen (LINEAR, noch kein dB!)

    for (int i = 0 ; i < N_SAMPLES / 2 ; i++) {
        float real = y_cf[i * 2 + 0];
        float imag = y_cf[i * 2 + 1];

        // Reine Magnitude (Leistung) speichern
        sum_y[i] = (real * real + imag * imag) / N_SAMPLES;
    }
}


float Audioprocessor::frequency(float *y_cf, float *sum_y) {
    int half_samples = N_SAMPLES / 2;
    std::vector<float> hps(half_samples, 0.0f);
    float bin_resolution = 16000.0 / N_SAMPLES;

    // 🔥 HPS-Bereich: Muss groß genug für Oberschwingungen sein!
    // i*4 < half_samples → i < half_samples/4
    int hps_max_bin = half_samples / 4;  // Bei N_SAMPLES=1024 → 128

    // HPS berechnen (nur 3 Faktoren für Stabilität)
    for (int i = 1; i < hps_max_bin; i++) {
        hps[i] = sum_y[i] * sum_y[i * 2] * sum_y[i * 3];
    }

    // 🎵 Suchbereich: NUR Gitarren-Grundfrequenzen (82Hz–330Hz)
    int search_min_bin = max(1, (int)(70.0 / bin_resolution));    // Unter E2
    int search_max_bin = min(hps_max_bin, (int)(350.0 / bin_resolution));  // Über E4

    // Maximum im Gitarrenbereich finden
    auto max_ptr = std::max_element(hps.begin() + search_min_bin, hps.begin() + search_max_bin);
    int i = std::distance(hps.begin(), max_ptr);
    float max_value = *max_ptr;

    // 🔇 Plausibilitätsprüfung (dB-Schwellwert)
    float original_db = 10 * log10f(sum_y[i] + 1e-10);

    // 🎚️ Dynamischer Schwellwert: -30dB für leise Umgebungen, -20dB für laute
    if (original_db > -20.0 && max_value > 1e-6) {

        // Parabolische Interpolation (mit Sicherheit)
        if (i > 0 && i < half_samples - 1) {
            float y1 = hps[i - 1];
            float y2 = hps[i];
            float y3 = hps[i + 1];

            if (fabs(y1 - 2 * y2 + y3) > 1e-10) {
                float d = (y1 - y3) / (2 * (y1 - 2 * y2 + y3));
                if (d >= -0.5f && d <= 0.5f) {  // Nur sinnvolle Korrektur
                    float precise_frequency = (i + d) * bin_resolution;
                    Serial.printf("Frequenz: %.2f Hz (Bin: %d, dB: %.1f)\n", precise_frequency, i, original_db);
                    return precise_frequency;
                }
            }
        }

        // Fallback: Rohwert ohne Interpolation
        float precise_frequency = i * bin_resolution;
        Serial.printf("Frequenz (raw): %.2f Hz (Bin: %d)\n", precise_frequency, i);
        return precise_frequency;
    }

    return 0;  // Kein Signal
}

float Audioprocessor::mean(float *y_cf, float *sum_y){
    float freq = 0;
    int valid_count = 0;

    for(int i = 0; i < 10; i++) {  // Maximal 10 Messungen
        float f = frequency(y_cf, sum_y);
        if (f > 0) {  // Nur gültige Frequenzen zählen
            freq += f;
            valid_count++;
        }
        delay(10);  // Kurze Pause zwischen Messungen
    }

    return valid_count > 0 ? freq / valid_count : 0;
}