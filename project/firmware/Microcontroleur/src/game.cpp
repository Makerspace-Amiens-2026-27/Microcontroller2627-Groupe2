#include "game.h"
#include "config.h"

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
void gameUpdate(Game& g, float joystickX, bool startPressed, uint32_t nowMs) {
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
