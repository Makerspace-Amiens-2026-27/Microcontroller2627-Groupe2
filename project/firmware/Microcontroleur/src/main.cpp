#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "config.h"

Adafruit_ST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RESET);

// ---------------------------------------------------------------------------
// Commandes : bouton et joystick
// ---------------------------------------------------------------------------

constexpr int PRESSED_LEVEL = LOW;           // niveau lu quand on appuie
constexpr unsigned long DEBOUNCE_MS = 30;

struct Button {
    int pin;
    int stableLevel;              // dernier niveau confirmé
    int lastRead;                 // dernière lecture brute
    unsigned long lastChangeMs;   // date du dernier mouvement du signal
};

static Button selectButton = {PIN_JOYSTICK_SELECT, !PRESSED_LEVEL, !PRESSED_LEVEL, 0};

// Renvoie true une seule fois par appui, au moment où il est confirmé
static bool justPressed(Button& b) {
    int level = digitalRead(b.pin);
    if (level != b.lastRead) {         // le signal bouge : rebond ou vrai changement
        b.lastRead = level;
        b.lastChangeMs = millis();
    }
    if (millis() - b.lastChangeMs > DEBOUNCE_MS && level != b.stableLevel) {
        b.stableLevel = level;         // stable depuis 30 ms : changement confirmé
        return level == PRESSED_LEVEL; // vrai sur l'appui, faux sur le relâchement
    }
    return false;
}

constexpr int JOYSTICK_DEADZONE = 300;
static int joystickCenterX = 2048;

static void calibrateJoystick() {
    long sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += analogRead(PIN_JOYSTICK_X);
        delay(2);
    }
    joystickCenterX = sum / 16;
}

// Convertit une lecture brute (0..4095) en valeur entre -1.0 et +1.0
static float normalizeJoystick(int raw, int center) {
    int offset = raw - center;
    if (abs(offset) < JOYSTICK_DEADZONE) {
        return 0.0f;
    }
    int range = (offset > 0) ? (4095 - center) : center;
    return constrain((float)offset / range, 1.0f, -1.0f);
}

// ---------------------------------------------------------------------------
// Données du jeu
// ---------------------------------------------------------------------------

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

static Game game;

// ---------------------------------------------------------------------------
// Logique du jeu (aucun dessin ici)
// ---------------------------------------------------------------------------

static void movePaddle(Game& g, float joystickX) {
    g.paddle.x += joystickX * PADDLE_MAX_SPEED;
    g.paddle.x  = constrain(g.paddle.x, 0.0f, (float)(SCREEN_WIDTH - PADDLE_WIDTH));
}

// Vrai si le rectangle de la balle chevauche celui de la raquette
static bool ballTouchesPaddle(const Ball& b, const Paddle& p) {
    return b.x < p.x + PADDLE_WIDTH  && b.x + BALL_SIZE > p.x &&
           b.y < p.y + PADDLE_HEIGHT && b.y + BALL_SIZE > p.y;
}

// Fait avancer la balle d'une image. Renvoie false si elle est perdue.
static bool moveBall(Game& g) {
    Ball& b = g.ball;
    b.x += b.vx;
    b.y += b.vy;

    // Murs de gauche et de droite : rebond et replacement contre le mur
    if (b.x < 0) {
        b.x  = 0;
        b.vx = -b.vx;
    } else if (b.x + BALL_SIZE > SCREEN_WIDTH) {
        b.x  = SCREEN_WIDTH - BALL_SIZE;
        b.vx = -b.vx;
    }

    // Mur du haut (sous le bandeau du score)
    if (b.y < SCORE_BAR_HEIGHT) {
        b.y  = SCORE_BAR_HEIGHT;
        b.vy = -b.vy;
    }

    // Raquette, seulement si la balle descend vers elle
    if (b.vy > 0 && ballTouchesPaddle(b, g.paddle)) {
        b.y  = g.paddle.y - BALL_SIZE;
        b.vy = -b.vy;
        g.score++;
    }

    return b.y < SCREEN_HEIGHT;  // false : sortie par le bas
}

// Replace la balle en haut ; elle partira après SERVE_DELAY_MS
static void serveBall(Game& g, uint32_t nowMs) {
    g.ball.x  = (SCREEN_WIDTH - BALL_SIZE) / 2.0f;
    g.ball.y  = SCORE_BAR_HEIGHT + 20;
    g.ball.vx = random(2) ? 0.6f * BALL_SPEED : -0.6f * BALL_SPEED;  // en biais
    g.ball.vy = BALL_SPEED;                                          // vers le joueur
    g.serveTimeMs = nowMs + SERVE_DELAY_MS;
}

// Machine à états : Title -> Playing -> GameOver -> Title
static void gameUpdate(Game& g, float joystickX, bool startPressed, uint32_t nowMs) {
    switch (g.state) {
        case GameState::Title:
            if (startPressed) {
                g.score    = 0;
                g.lives    = START_LIVES;
                g.paddle.x = (SCREEN_WIDTH - PADDLE_WIDTH) / 2.0f;
                serveBall(g, nowMs);
                g.state = GameState::Playing;
            }
            break;

        case GameState::Playing:
            movePaddle(g, joystickX);
            if (nowMs >= g.serveTimeMs && !moveBall(g)) {
                g.lives--;                            // balle manquée
                if (g.lives == 0) {
                    g.state = GameState::GameOver;
                } else {
                    serveBall(g, nowMs);
                }
            }
            break;

        case GameState::GameOver:
            if (startPressed) {
                g.state = GameState::Title;
            }
            break;
    }
}

// ---------------------------------------------------------------------------
// Affichage (aucune décision de jeu ici)
// ---------------------------------------------------------------------------

// Ce qui est actuellement à l'écran, pour ne redessiner que ce qui change
static bool      screenIsValid = false;  // false : tout redessiner
static GameState drawnState;
static int drawnPaddleX, drawnBallX, drawnBallY, drawnScore, drawnLives;

// Écrit un texte centré horizontalement (police par défaut : 6 px par caractère)
static void drawCenteredText(const char* text, int y, int size) {
    int width = strlen(text) * 6 * size;
    tft.setTextSize(size);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor((SCREEN_WIDTH - width) / 2, y);
    tft.print(text);
}

static void drawStartPrompt(int y) {
    drawCenteredText("Appuyez sur", y, 2);
    drawCenteredText("le joystick", y + 24, 2);
}

static void drawScoreBar(const Game& g) {
    char text[32];
    snprintf(text, sizeof(text), "Score %d  Vies %d", g.score, g.lives);

    // La ligne occupe la dernière rangée du bandeau : la balle ne l'efface jamais
    tft.fillRect(0, 0, SCREEN_WIDTH, SCORE_BAR_HEIGHT - 1, ST77XX_BLACK);
    tft.drawFastHLine(0, SCORE_BAR_HEIGHT - 1, SCREEN_WIDTH, ST77XX_WHITE);
    drawCenteredText(text, 4, 2);

    drawnScore = g.score;
    drawnLives = g.lives;
}

static void drawTitleScreen() {
    tft.fillScreen(ST77XX_BLACK);
    drawCenteredText("PONG", 90, 5);
    drawStartPrompt(200);
}

static void drawGameOverScreen(const Game& g) {
    char text[32];
    snprintf(text, sizeof(text), "Score %d", g.score);

    tft.fillScreen(ST77XX_BLACK);
    drawCenteredText("PERDU", 70, 4);
    drawCenteredText(text, 130, 3);
    drawStartPrompt(200);
}

static void drawPlayingScreen(const Game& g) {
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

static void updatePlayingScreen(const Game& g) {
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

static void rendererDraw(const Game& g) {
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

// ---------------------------------------------------------------------------
// Programme principal
// ---------------------------------------------------------------------------

void setup() {
    Serial.begin(115200);

    pinMode(PIN_JOYSTICK_SELECT, INPUT_PULLUP);
    calibrateJoystick();  // ne pas toucher au joystick pendant le démarrage

    SPI.begin(PIN_TFT_SCK, -1, PIN_TFT_MOSI, PIN_TFT_CS);  // pas de MISO
    tft.init(SCREEN_WIDTH, SCREEN_HEIGHT, SPI_MODE3);
    tft.setRotation(2);  // portrait
    tft.invertDisplay(false);

    game.state    = GameState::Title;
    game.paddle.y = SCREEN_HEIGHT - PADDLE_MARGIN - PADDLE_HEIGHT;
}

void loop() {
    static uint32_t lastFrameMs = 0;
    uint32_t nowMs = millis();
    if (nowMs - lastFrameMs < FRAME_TIME_MS) {
        return;
    }
    lastFrameMs = nowMs;

    // 1. Lire
    float joystickX   = normalizeJoystick(analogRead(PIN_JOYSTICK_X), joystickCenterX);
    bool startPressed = justPressed(selectButton);

    // 2. Calculer
    gameUpdate(game, joystickX, startPressed, nowMs);

    // 3. Afficher
    rendererDraw(game);
}
