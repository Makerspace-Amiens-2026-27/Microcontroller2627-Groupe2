#include "config.h"
#include "game.h"
#include "input.h"
#include "renderer.h"
#include "web.h"

static Game game;

static Renderer renderer({
    .PinCS     = PIN_TFT_CS,
    .pinDc     = PIN_TFT_DC,
    .PinReset  = PIN_TFT_RESET,
    .pinSck    = PIN_TFT_SCK,
    .pinMosi   = PIN_TFT_MOSI,
    .Width     = SCREEN_WIDTH,
    .Height    = SCREEN_HEIGHT,
    .rotation  = 2
});

static Web web({
    .ssid     = WIFI_SSID,
    .password = WIFI_PASSWORD
});

void setup() {
    Serial.begin(115200);

    renderer.begin();
    web.begin();

    pinMode(PIN_JOYSTICK_SELECT, INPUT_PULLUP);
    calibrateJoystick();  // ne pas toucher au joystick pendant le démarrage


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
    renderer.draw(game);

    web.update();
}
