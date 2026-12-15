#include <SPI.h>
#include <Adafruit_ST7789.h>
#include "renderer.h"
#include "config.h"

Renderer::Renderer(const ScreenConfig& config) 
    : config(config), tft(&SPI, config.PinCS, config.pinDc, config.PinReset) {}

void Renderer::begin() {
    SPI.begin(config.pinSck, -1, config.pinMosi, config.PinCS);  // pas de MISO
    tft.init(config.Width, config.Height, SPI_MODE3);
    tft.setRotation(config.rotation);
    tft.invertDisplay(false);
}

void Renderer::drawCenteredText(const char* text, int y, int size) {
    int width = strlen(text) * 6 * size;
    tft.setTextSize(size);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor((SCREEN_WIDTH - width) / 2, y);
    tft.print(text);
}

void Renderer::drawStartPrompt(int y) {
    drawCenteredText("Appuyez sur", y, 2);
    drawCenteredText("le joystick", y + 24, 2);
}

void Renderer::drawScoreBar(const Game& g) {
    char text[32];
    snprintf(text, sizeof(text), "Score %d  Vies %d", g.score, g.lives);

    // La ligne occupe la dernière rangée du bandeau : la balle ne l'efface jamais
    tft.fillRect(0, 0, SCREEN_WIDTH, SCORE_BAR_HEIGHT - 1, ST77XX_BLACK);
    tft.drawFastHLine(0, SCORE_BAR_HEIGHT - 1, SCREEN_WIDTH, ST77XX_WHITE);
    drawCenteredText(text, 4, 2);

    drawnScore = g.score;
    drawnLives = g.lives;
}

void Renderer::drawTitleScreen() {
    tft.fillScreen(ST77XX_BLACK);
    drawCenteredText("PONG", 90, 5);
    drawStartPrompt(200);
}

void Renderer::drawGameOverScreen(const Game& g) {
    char text[32];
    snprintf(text, sizeof(text), "Score %d", g.score);

    tft.fillScreen(ST77XX_BLACK);
    drawCenteredText("PERDU", 70, 4);
    drawCenteredText(text, 130, 3);
    drawStartPrompt(200);
}

void Renderer::drawPlayingScreen(const Game& g) {
    drawnPaddleX = (int)g.paddle.x;
    drawnBallX   = (int)g.ball.x;
    drawnBallY   = (int)g.ball.y;

    tft.fillScreen(ST77XX_BLACK);
    drawScoreBar(g);  // met à jour drawnScore et drawnLives
    tft.fillRect(drawnPaddleX, (int)g.paddle.y, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
    tft.fillRect(drawnBallX, drawnBallY, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
}

static bool rectsOverlap(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    return x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2;
}

void Renderer::updatePlayingScreen(const Game& g) {
    int paddleY = (int)g.paddle.y;

    // La raquette, si elle a bougé
    int px = (int)g.paddle.x;
    if (px != drawnPaddleX) {
        tft.fillRect(drawnPaddleX, paddleY, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_BLACK);
        tft.fillRect(px, paddleY, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
        drawnPaddleX = px;
    }

    // La balle, si elle a bougé
    int bx = (int)g.ball.x;
    int by = (int)g.ball.y;
    if (bx != drawnBallX || by != drawnBallY) {
        tft.fillRect(drawnBallX, drawnBallY, BALL_SIZE, BALL_SIZE, ST77XX_BLACK);
        // Effacer la balle a pu creuser un trou dans la raquette
        if (rectsOverlap(drawnBallX, drawnBallY, BALL_SIZE, BALL_SIZE,
                         drawnPaddleX, paddleY, PADDLE_WIDTH, PADDLE_HEIGHT)) {
            tft.fillRect(drawnPaddleX, paddleY, PADDLE_WIDTH, PADDLE_HEIGHT, ST77XX_WHITE);
        }
        tft.fillRect(bx, by, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
        drawnBallX = bx;
        drawnBallY = by;
    }

    // Le bandeau, seulement si le score ou les vies ont changé
    if (g.score != drawnScore || g.lives != drawnLives) {
        drawScoreBar(g);
    }
}

void Renderer::draw(const Game& g) {
    // Changement de phase : on redessine l'écran complet, une fois
    if (!screenIsValid || g.state != drawnState) {
        switch (g.state) {
            case GameState::Title:    drawTitleScreen();      break;
            case GameState::Playing:  drawPlayingScreen(g);   break;
            case GameState::GameOver: drawGameOverScreen(g);  break;
        }
        drawnState    = g.state;
        screenIsValid = true;
        return;
    }

    // Même phase : seule la partie en cours bouge
    if (g.state == GameState::Playing) {
        updatePlayingScreen(g);
    }
}
