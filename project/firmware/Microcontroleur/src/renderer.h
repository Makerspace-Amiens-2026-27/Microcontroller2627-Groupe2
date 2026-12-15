#pragma once

#include <Adafruit_ST7789.h>
#include "game.h"


struct ScreenConfig {
    int PinCS, pinDc, PinReset, pinSck, pinMosi;
    int Width, Height;
    int rotation;
};

class Renderer {
    public:
    explicit Renderer(const ScreenConfig& config);
    void begin();
    void draw(const Game& g);

    private:
    void drawCenteredText(const char* text, int y, int size);
    void drawStartPrompt(int y);
    void drawScoreBar(const Game& g);
    void drawTitleScreen();
    void drawGameOverScreen(const Game& g);
    void drawPlayingScreen(const Game& g);
    void updatePlayingScreen(const Game& g);

    ScreenConfig config;
    Adafruit_ST7789 tft;
    bool screenIsValid = false;
    GameState drawnState = GameState::Title;
    int drawnPaddleX = 0, drawnBallX = 0, drawnBallY = 0;
    int drawnScore = 0, drawnLives = 0;
};

