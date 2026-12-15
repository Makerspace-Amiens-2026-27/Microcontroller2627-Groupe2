#pragma once

#include <Arduino.h>

struct Button {
    int pin;
    int stableLevel;              // dernier niveau confirmé
    int lastRead;                 // dernière lecture brute
    unsigned long lastChangeMs;   // date du dernier mouvement du signal
};

// Définis dans input.cpp
extern Button selectButton;
extern int joystickCenterX;

// Renvoie true une seule fois par appui, au moment où il est confirmé
bool justPressed(Button& b);

// Mesure la position de repos du joystick (ne pas y toucher pendant l'appel)
void calibrateJoystick();

// Convertit une lecture brute (0..4095) en valeur entre -1.0 et +1.0
float normalizeJoystick(int raw, int center);
