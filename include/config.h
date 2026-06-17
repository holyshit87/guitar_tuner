#ifndef CONFIG_H
#define CONFIG_H

#define STEP_PIN 2
#define DIR_PIN  1
#define EN_PIN   4
#define I2S_SD  5
#define I2S_WS  6   
#define I2S_SCK 7 
#define OLED_SDA 9
#define OLED_SCL 10  
#define I2S_PORT I2S_NUM_0
#define N_SAMPLES 4096

#define SCREEN_WIDTH 128 // OLED Breite in Pixeln
#define SCREEN_HEIGHT 64 // OLED Höhe in Pixeln
#define OLED_RESET    -1 // Reset-Pin (nicht verwendet)
// Input test array
extern __attribute__((aligned(16)))
float buffer[N_SAMPLES];

// Window coefficients
extern __attribute__((aligned(16)))
float wind[N_SAMPLES];

// working complex array
extern __attribute__((aligned(16)))
float y_cf[N_SAMPLES * 2];

extern __attribute__((aligned(16)))
float sum_y[N_SAMPLES / 2];



#endif