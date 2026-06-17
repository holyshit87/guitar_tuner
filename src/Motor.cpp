#include <Arduino.h>
#include <driver/i2s.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "esp_dsp.h"
#include "config.h"
#include <AccelStepper.h>
#include "Motor.h"
#include "OLed.h"


AccelStepper stepper(AccelStepper::DRIVER, STEP_PIN, DIR_PIN);


Motor::Motor(Display& _display) : OLED(_display) {}



void Motor::init(){

    pinMode(EN_PIN, OUTPUT);
    stepper.setMaxSpeed(2000);     // Schritte pro Sekunde
    stepper.setAcceleration(500);  // Beschleunigung
    stepper.moveTo(400);           // Ziel: 400 Schritte (ca. 2 Umdrehungen bei 1.8°)
}


void Motor::move(int steps, int direction, float current_freq, const std::map<std::string, float> Frequenzen){

    if (current_freq != 0) {

        for (auto const& [key, val]: Frequenzen) {
            float diff = current_freq - val;

            if (abs(diff) < 15.0 && abs(diff) > 1.5){

                bool zuTief = (current_freq < val);
                bool zuHoch = (current_freq > val);

               

                if(zuTief){

                    digitalWrite(EN_PIN, LOW);
                    OLED.drawArrowUp(key);
                    stepper.move(steps);
                }

                else if (zuHoch) {

                    digitalWrite(EN_PIN, LOW);
                    OLED.drawArrowDown(key);
                    stepper.move(-steps);
                }


                while (stepper.distanceToGo() != 0) {
                stepper.run();
                }

                digitalWrite(EN_PIN, HIGH);
                break;

            }

       

            else if (abs(diff) <= 1.5)

            {
                OLED.drawCheckmark(90, 25, 20, key);
                delay(1000);
                break;
            }


            else if(abs(diff) > 15){

                OLED.show_text("No key detected");

            }


           

        }


    }

} 
