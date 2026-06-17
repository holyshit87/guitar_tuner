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


float Audioprocessor::frequency(float *y_cf, float *sum_y)

{
    int half_samples = N_SAMPLES / 2;
    // temporäres Array für das HPS-Ergebnis
    std::vector<float> hps(half_samples, 0.0f);

    // Frequenzauflösung pro Bin (bei 16000Hz und z.B. 1024 Samples = 15.625 Hz)
    float bin_resolution = 16000.0 / N_SAMPLES;

    // Eingrenzung auf Gitarrenbereich (ca. 70Hz bis 400Hz), um Rauschen zu killen
    int min_bin = 65.0 / bin_resolution;
    int max_bin = 4000.0 / bin_resolution;
   

    // Sicherheitscheck für Arraygrenzen
    if(min_bin < 1) min_bin = 1;
    if(max_bin > half_samples / 3) max_bin = half_samples / 3; // Wegen Faktor 3 Stauchung

    // HPS berechnen: Multipliziere das Originalspektrum mit seinen gestauchten Versionen

    for (int i = min_bin; i < max_bin; i++) {
        float orig  = sum_y[i];
        float down2 = sum_y[i * 2];     // Erste Oberschwingung (Oktave)
        float down3 = sum_y[i * 3];     // Zweite Oberschwingung
        float down4 = sum_y[i * 4];

        hps[i] = orig * down2 * down3 * down4;  // Der "magische" Multiplikator
    }


    // Finde das Maximum im HPS-Spektrum statt im Originalspektrum

    auto max_ptr = std::max_element(hps.begin() + min_bin, hps.begin() + max_bin);
    int i = std::distance(hps.begin(), max_ptr);
    float max_value = *max_ptr;


    // Plausibilitätsprüfung (wichtig, damit bei Stille nichts berechnet wird)

    // Wir wandeln den Peak des Originalsignals kurz in dB um für deinen Schwellwert

    float original_db = 10 * log10f(sum_y[i] + 1e-6);


    if (original_db > -30.0 && max_value > 0) {

        // Parabolische Interpolation auf das HPS-Spektrum für Sub-Hz-Präzision
        float y1 = hps[i - 1];
        float y2 = hps[i];
        float y3 = hps[i + 1];
        float d = 0;

        if ((y1 - 2 * y2 + y3) != 0) {
            d = (y1 - y3) / (2 * (y1 - 2 * y2 + y3));
        }

        float precise_frequency = (i + d) * bin_resolution;
        Serial.printf("Gitarren-Frequenz (HPS-FFT): %.2f Hz (Original-Pegel: %.1fdB)\n", precise_frequency, original_db);
        return precise_frequency;
    }

    else {
        ESP_LOGE(TAG, "Kein klares Gitarrensignal!");
        return 0;
    }
}

float Audioprocessor::mean(float *y_cf, float *sum_y){
    float freq = 0;
    for(int i = 0; i < 500; i++)
    {
        freq += frequency(y_cf, sum_y);
    }

    return freq/500;
}