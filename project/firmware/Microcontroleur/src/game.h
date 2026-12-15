#pragma once

#include <Arduino.h>

enum class GameState { Title, Playing, GameOver };

// Les positions désignent le coin supérieur gauche, comme pour fillRect()
struct Paddle {
    float x;
    float y;
};

struct Ball {
    float x;
    float y;
    float vx;    // vitesse en pixels par image
    float vy;
};

struct Game {
    GameState state;
    Paddle    paddle;
    Ball      ball;
    int       score;        // nombre de balles renvoyées
    int       lives;
    uint32_t  serveTimeMs;  // instant où la balle sera lancée
};

// Machine à états : Title -> Playing -> GameOver -> Title
void gameUpdate(Game& g, float joystickX, bool startPressed, uint32_t nowMs);
