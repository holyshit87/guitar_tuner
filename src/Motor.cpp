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


void Motor::move(int steps, int direction, float current_freq, const std::map<std::string, float> Frequenzen) {
    
    static const int STABILITY_THRESHOLD = 3;  
    static float lastFreqs[STABILITY_THRESHOLD] = {0};
    static int freqIndex = 0;

    if (current_freq == 0) {
        freqIndex = 0;  // Reset bei keinem Signal
        return;
    }

    // Speichere aktuelle Frequenz in Historie
    lastFreqs[freqIndex] = current_freq;
    freqIndex = (freqIndex + 1) % STABILITY_THRESHOLD;

    // Prüfe Stabilität (max 3Hz Abweichung in der Historie)
    bool isStable = true;
    for (int i = 1; i < STABILITY_THRESHOLD; i++) {
        if (fabs(lastFreqs[i] - lastFreqs[0]) > 3.0) {
            isStable = false;
            break;
        }
    }

    if (!isStable) return;  // Frequenz schwankt zu stark → warte

    // 2️⃣ Finde die beste Saite (kleinste Abweichung)
    std::string bestKey;
    float bestDiff = 1000.0;
    float targetFreq = 0.0;

    for (auto const& [key, val] : Frequenzen) {
        float diff = fabs(current_freq - val);
        if (diff < bestDiff) {
            bestDiff = diff;
            bestKey = key;
            targetFreq = val;
        }
    }

    // 3️⃣ Dynamische Toleranzen pro Saite (E4-optimiert)
    float tolerance = 1.5;
    if (bestKey == "E2" || bestKey == "A2") tolerance = 2.5;
    else if (bestKey == "D3" || bestKey == "G3") tolerance = 2.0;
    else if (bestKey == "B3") tolerance = 1.5;
    else if (bestKey == "E4") tolerance = 2.0;

    // 4️⃣ Berechne eigentliche Abweichung (mit Vorzeichen)
    float diff = current_freq - targetFreq;

    // 5️⃣ Hysterese: Mindestabstand seit letzter Bewegung (800ms für E4)
    unsigned long currentTime = millis();
    if (fabs(diff) > tolerance && (currentTime - lastMoveTime > 800)) {
        // Proportionale Bewegung (feinere Schritte für hohe Saiten)
        int moveSteps = steps * (fabs(diff) / 1.5);
        if (bestKey == "E4" || bestKey == "B3") {
            moveSteps = constrain(moveSteps, 1, steps * 2);
        } else {
            moveSteps = constrain(moveSteps, steps/2, steps*3);
        }

        digitalWrite(EN_PIN, LOW);
        if (diff < 0) {  // Zu tief → Spannung erhöhen
            OLED.drawArrowUp(bestKey);
            stepper.move(moveSteps);
        } else {  // Zu hoch → Spannung verringern
            OLED.drawArrowDown(bestKey);
            stepper.move(-moveSteps);
        }

        while (stepper.distanceToGo() != 0) {
            stepper.run();
        }

        digitalWrite(EN_PIN, HIGH);
        lastMoveTime = currentTime;
        moveCounter++;
    }
    else if (fabs(diff) <= tolerance) {
        OLED.drawCheckmark(90, 25, 20, bestKey);
        moveCounter = 0;
    }
}