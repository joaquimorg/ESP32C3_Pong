#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr uint8_t SDA_PIN = 3;
constexpr uint8_t SCL_PIN = 4;
constexpr uint8_t OLED_ADDR = 0x3C;

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int OLED_RESET = -1;

constexpr int PADDLE_WIDTH = 3;
constexpr int PADDLE_HEIGHT = 12;
constexpr int BALL_SIZE = 3;
constexpr int LEFT_PADDLE_X = 4;
constexpr int RIGHT_PADDLE_X = SCREEN_WIDTH - LEFT_PADDLE_X - PADDLE_WIDTH;
constexpr unsigned long GAME_DURATION_MS = 60000;
constexpr unsigned long FRAME_MS = 25;
constexpr float PADDLE_SPEED = 1.15f;
constexpr float PADDLE_RETURN_SPEED = 0.45f;
constexpr uint8_t OPPONENT_COUNT = 10;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const char *opponents[OPPONENT_COUNT] = {
  "Brasil",
  "Argentina",
  "Espanha",
  "Franca",
  "Alemanha",
  "Inglaterra",
  "Japao",
  "Mexico",
  "Marrocos",
  "Uruguai"
};

float ballX = SCREEN_WIDTH / 2.0f;
float ballY = SCREEN_HEIGHT / 2.0f;
float ballVX = 1.8f;
float ballVY = 1.2f;
float leftPaddleY = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0f;
float rightPaddleY = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0f;
uint8_t leftScore = 0;
uint8_t rightScore = 0;
unsigned long lastFrame = 0;
unsigned long gameStartMs = 0;
unsigned long pausedMs = 0;
bool overtime = false;
uint8_t leftPaddlePushFrames = 0;
uint8_t rightPaddlePushFrames = 0;
const char *rightPlayerName = opponents[0];

float moveToward(float current, float target, float maxStep) {
  if (current < target) {
    return min(current + maxStep, target);
  }

  if (current > target) {
    return max(current - maxStep, target);
  }

  return current;
}

void clearOled(unsigned long durationMs) {
  display.clearDisplay();
  display.display();
  delay(durationMs);
}

void drawCenteredText(const char *text, int y) {
  int16_t x1;
  int16_t y1;
  uint16_t w;
  uint16_t h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.print(text);
}

int paddlePushOffset(uint8_t frames, int direction) {
  if (frames == 0) {
    return 0;
  }

  int offset = frames > 3 ? 2 : 1;
  return direction * offset;
}

void drawScores() {
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(19, 1);
  display.print(leftScore);
  display.setCursor(105, 1);
  display.print(rightScore);
}

void drawClock() {
  char clockText[10];

  if (overtime) {
    snprintf(clockText, sizeof(clockText), "SUPL.");
  } else {
    unsigned long elapsed = millis() - gameStartMs - pausedMs;
    unsigned long remaining = elapsed >= GAME_DURATION_MS ? 0 : (GAME_DURATION_MS - elapsed + 999) / 1000;
    snprintf(clockText, sizeof(clockText), "%02lu", remaining);
  }

  int16_t x1;
  int16_t y1;
  uint16_t w;
  uint16_t h;
  display.getTextBounds(clockText, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, SCREEN_HEIGHT - 8);
  display.print(clockText);
}

void resetBall(int direction) {
  ballX = SCREEN_WIDTH / 2.0f - BALL_SIZE / 2.0f;
  ballY = random(8, SCREEN_HEIGHT - 8);
  ballVX = direction * random(15, 23) / 10.0f;
  ballVY = random(8, 16) / 10.0f;

  if (random(0, 2) == 0) {
    ballVY = -ballVY;
  }
}

void resetGame() {
  leftScore = 0;
  rightScore = 0;
  overtime = false;
  gameStartMs = millis();
  pausedMs = 0;
  rightPlayerName = opponents[random(0, OPPONENT_COUNT)];
  leftPaddleY = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0f;
  rightPaddleY = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0f;
  resetBall(random(0, 2) == 0 ? -1 : 1);
}

void moveVirtualPlayers() {
  float leftTarget = ballY - PADDLE_HEIGHT / 2.0f;
  float rightTarget = ballY - PADDLE_HEIGHT / 2.0f;
  float centerTarget = (SCREEN_HEIGHT - PADDLE_HEIGHT) / 2.0f;

  if (ballVX < 0 && ballX < SCREEN_WIDTH / 2.0f) {
    leftPaddleY = moveToward(leftPaddleY, leftTarget, PADDLE_SPEED);
  } else {
    leftPaddleY = moveToward(leftPaddleY, centerTarget, PADDLE_RETURN_SPEED);
  }

  if (ballVX > 0 && ballX > SCREEN_WIDTH / 2.0f) {
    rightPaddleY = moveToward(rightPaddleY, rightTarget, PADDLE_SPEED);
  } else {
    rightPaddleY = moveToward(rightPaddleY, centerTarget, PADDLE_RETURN_SPEED);
  }

  leftPaddleY = constrain(leftPaddleY, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);
  rightPaddleY = constrain(rightPaddleY, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);
}

bool ballHitsPaddle(int paddleX, float paddleY) {
  return ballX < paddleX + PADDLE_WIDTH &&
         ballX + BALL_SIZE > paddleX &&
         ballY < paddleY + PADDLE_HEIGHT &&
         ballY + BALL_SIZE > paddleY;
}

void updateBall() {
  ballX += ballVX;
  ballY += ballVY;

  if (ballY <= 0 || ballY + BALL_SIZE >= SCREEN_HEIGHT) {
    ballVY = -ballVY;
    ballY = constrain(ballY, 0, SCREEN_HEIGHT - BALL_SIZE);
  }

  if (ballVX < 0 && ballHitsPaddle(LEFT_PADDLE_X, leftPaddleY)) {
    ballX = LEFT_PADDLE_X + PADDLE_WIDTH;
    ballVX = abs(ballVX) + 0.04f;
    ballVY += ((ballY + BALL_SIZE / 2.0f) - (leftPaddleY + PADDLE_HEIGHT / 2.0f)) * 0.08f;
    leftPaddlePushFrames = 6;
  }

  if (ballVX > 0 && ballHitsPaddle(RIGHT_PADDLE_X, rightPaddleY)) {
    ballX = RIGHT_PADDLE_X - BALL_SIZE;
    ballVX = -abs(ballVX) - 0.04f;
    ballVY += ((ballY + BALL_SIZE / 2.0f) - (rightPaddleY + PADDLE_HEIGHT / 2.0f)) * 0.08f;
    rightPaddlePushFrames = 6;
  }

  ballVY = constrain(ballVY, -2.4f, 2.4f);

}

void showPoint(uint8_t player) {
  unsigned long animationStartMs = millis();
  clearOled(180);
  uint8_t animation = random(0, 3);

  for (uint8_t frame = 0; frame < 36; frame++) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    drawCenteredText("Portugal", 0);
    display.setCursor(56, 12);
    display.print(leftScore);
    display.print("-");
    display.print(rightScore);
    drawCenteredText(rightPlayerName, 24);

    char pointText[24];
    snprintf(pointText, sizeof(pointText), "PONTO %s", player == 1 ? "PORTUGAL" : rightPlayerName);
    drawCenteredText(pointText, 36);

    if (animation == 0) {
      int sweepX = player == 1 ? 8 + frame * 4 : SCREEN_WIDTH - 8 - frame * 4;
      sweepX = constrain(sweepX, 8, SCREEN_WIDTH - 8);
      display.drawCircle(sweepX, 54, 3 + frame % 4, SSD1306_WHITE);
    } else if (animation == 1) {
      int ballXAnim = player == 1 ? 34 + frame * 3 : 92 - frame * 3;
      int missPaddleX = player == 1 ? RIGHT_PADDLE_X : LEFT_PADDLE_X;
      int missY = 50 + sin(frame * 0.22f) * 4;
      display.fillRect(missPaddleX, 46, PADDLE_WIDTH, PADDLE_HEIGHT, SSD1306_WHITE);
      display.fillRect(constrain(ballXAnim, -4, SCREEN_WIDTH + 4), missY, BALL_SIZE, BALL_SIZE, SSD1306_WHITE);
      display.drawPixel(constrain(ballXAnim - (player == 1 ? 5 : -5), 0, SCREEN_WIDTH - 1), missY + 1, SSD1306_WHITE);
    } else {
      int paddleX = player == 1 ? LEFT_PADDLE_X : RIGHT_PADDLE_X;
      int ballXAnim = player == 1 ? 96 - frame * 2 : 32 + frame * 2;
      display.fillRect(paddleX, 48, PADDLE_WIDTH, PADDLE_HEIGHT, SSD1306_WHITE);
      display.fillRect(constrain(ballXAnim, 8, SCREEN_WIDTH - 8), 54 + sin(frame * 0.35f) * 5, BALL_SIZE, BALL_SIZE, SSD1306_WHITE);
    }

    display.display();
    delay(105);
  }

  clearOled(260);
  pausedMs += millis() - animationStartMs;
}

void scorePoint(uint8_t player) {
  if (player == 1) {
    leftScore++;
  } else {
    rightScore++;
  }

  showPoint(player);

  if (!overtime || leftScore == rightScore) {
    resetBall(player == 1 ? -1 : 1);
  }
}

void drawGame() {
  display.clearDisplay();
  drawScores();
  drawClock();

  for (int y = 0; y < SCREEN_HEIGHT - 12; y += 6) {
    display.drawFastVLine(SCREEN_WIDTH / 2, y, 3, SSD1306_WHITE);
  }

  int leftX = LEFT_PADDLE_X + paddlePushOffset(leftPaddlePushFrames, 1);
  int rightX = RIGHT_PADDLE_X + paddlePushOffset(rightPaddlePushFrames, -1);
  display.fillRect(leftX, round(leftPaddleY), PADDLE_WIDTH, PADDLE_HEIGHT, SSD1306_WHITE);
  display.fillRect(rightX, round(rightPaddleY), PADDLE_WIDTH, PADDLE_HEIGHT, SSD1306_WHITE);
  display.fillRect(round(ballX), round(ballY), BALL_SIZE, BALL_SIZE, SSD1306_WHITE);

  if (leftPaddlePushFrames > 0) {
    leftPaddlePushFrames--;
  }

  if (rightPaddlePushFrames > 0) {
    rightPaddlePushFrames--;
  }

  display.display();
}

void showWinner(uint8_t player) {
  clearOled(250);
  uint8_t animation = random(0, 3);

  for (uint8_t frame = 0; frame < 56; frame++) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    drawCenteredText(player == 1 ? "Portugal" : rightPlayerName, 10);
    drawCenteredText("VENCEU!", 24);

    int rocketY = 60 - frame;
    if (rocketY > 32) {
      display.drawTriangle(20, rocketY - 6, 16, rocketY, 24, rocketY, SSD1306_WHITE);
      display.drawFastVLine(20, rocketY, 8, SSD1306_WHITE);
      display.drawPixel(18, rocketY + 9, SSD1306_WHITE);
      display.drawPixel(22, rocketY + 9, SSD1306_WHITE);
      display.drawTriangle(108, rocketY - 4, 104, rocketY + 2, 112, rocketY + 2, SSD1306_WHITE);
      display.drawFastVLine(108, rocketY + 2, 7, SSD1306_WHITE);
      display.drawPixel(106, rocketY + 10, SSD1306_WHITE);
      display.drawPixel(110, rocketY + 10, SSD1306_WHITE);
    } else {
      int burst = 2 + frame % 8;
      display.drawLine(20 - burst, 32, 20 + burst, 32, SSD1306_WHITE);
      display.drawLine(20, 32 - burst, 20, 32 + burst, SSD1306_WHITE);
      display.drawLine(108 - burst, 34, 108 + burst, 34, SSD1306_WHITE);
      display.drawLine(108, 34 - burst, 108, 34 + burst, SSD1306_WHITE);
    }

    if (animation == 0) {
      int radius = 3 + frame % 10;
      display.drawCircle(20, 48, radius, SSD1306_WHITE);
      display.drawCircle(108, 48, radius, SSD1306_WHITE);
      display.drawLine(50, 54, 64, 40 + frame % 8, SSD1306_WHITE);
      display.drawLine(78, 54, 64, 40 + frame % 8, SSD1306_WHITE);
      display.fillRect(60, 42, 8, 12, SSD1306_WHITE);
    } else if (animation == 1) {
      int cupY = 44 + sin(frame * 0.2f) * 3;
      display.drawRect(56, cupY, 16, 10, SSD1306_WHITE);
      display.drawLine(56, cupY + 2, 48, cupY + 6, SSD1306_WHITE);
      display.drawLine(72, cupY + 2, 80, cupY + 6, SSD1306_WHITE);
      display.drawFastVLine(64, cupY + 10, 6, SSD1306_WHITE);
      display.drawFastHLine(58, cupY + 16, 13, SSD1306_WHITE);
    } else {
      int offset = frame % 16;
      display.drawTriangle(64, 38, 58, 56, 70, 56, SSD1306_WHITE);
      display.drawLine(20 + offset, 60, 36 + offset, 44, SSD1306_WHITE);
      display.drawLine(108 - offset, 60, 92 - offset, 44, SSD1306_WHITE);
      display.drawCircle(32, 45, 2 + frame % 5, SSD1306_WHITE);
      display.drawCircle(96, 45, 2 + (frame + 3) % 5, SSD1306_WHITE);
    }

    display.display();
    delay(120);
  }

  clearOled(420);
  resetGame();
}

void showOvertime() {
  clearOled(250);

  for (uint8_t frame = 0; frame < 28; frame++) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    drawCenteredText("EMPATE", 16);
    drawCenteredText("TEMPO SUPL.", 30);
    display.drawCircle(64, 52, 4 + frame % 6, SSD1306_WHITE);
    display.display();
    delay(110);
  }

  clearOled(250);
}

void setup() {
  randomSeed(esp_random());
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();
  resetGame();
}

void loop() {
  if (millis() - lastFrame < FRAME_MS) {
    return;
  }

  lastFrame = millis();
  moveVirtualPlayers();
  updateBall();

  if (ballX < 0) {
    scorePoint(2);
  } else if (ballX > SCREEN_WIDTH) {
    scorePoint(1);
  }

  drawGame();

  if (overtime) {
    if (leftScore != rightScore) {
      showWinner(leftScore > rightScore ? 1 : 2);
    }
  } else if (millis() - gameStartMs - pausedMs >= GAME_DURATION_MS) {
    if (leftScore == rightScore) {
      overtime = true;
      showOvertime();
      resetBall(random(0, 2) == 0 ? -1 : 1);
    } else {
      showWinner(leftScore > rightScore ? 1 : 2);
    }
  }
}
