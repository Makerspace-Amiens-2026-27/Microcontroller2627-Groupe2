// include/config.h : brochage de la console
#pragma once

#include <Arduino.h>

constexpr int PIN_BUTTON          = D5;
constexpr int PIN_JOYSTICK_X      = D0;
constexpr int PIN_JOYSTICK_Y      = D1;
constexpr int PIN_JOYSTICK_SELECT = D2;
constexpr int PIN_BUZZER          = D3;   // seulement sur breadboard

constexpr int PIN_TFT_RESET = D7;
constexpr int PIN_TFT_DC    = D8;
constexpr int PIN_TFT_SCK   = D9;
constexpr int PIN_TFT_MOSI  = D10;
constexpr int PIN_TFT_CS    = -1;   // CS relié à GND : pas de broche

// Réglages du jeu
constexpr int      SCREEN_WIDTH     = 240;
constexpr int      SCREEN_HEIGHT    = 320;
constexpr int      SCORE_BAR_HEIGHT = 24;    // bandeau du score, en haut
constexpr uint32_t FRAME_TIME_MS    = 16;    // une image toutes les 16 ms

constexpr int   PADDLE_WIDTH     = 40;
constexpr int   PADDLE_HEIGHT    = 6;
constexpr int   PADDLE_MARGIN    = 10;       // distance au bas de l'écran
constexpr float PADDLE_MAX_SPEED = 5.0f;     // pixels par image

constexpr int      BALL_SIZE      = 6;
constexpr float    BALL_SPEED     = 3.0f;    // pixels par image
constexpr uint32_t SERVE_DELAY_MS = 1000;    // pause avant chaque service
constexpr int      START_LIVES    = 3;


constexpr int PRESSED_LEVEL = LOW;           // niveau lu quand on appuie
constexpr unsigned long DEBOUNCE_MS = 30;


constexpr int JOYSTICK_DEADZONE = 300;

constexpr char WIFI_SSID[]     = "Console-Binome2";
constexpr char WIFI_PASSWORD[] = "TKTTEAMS";


