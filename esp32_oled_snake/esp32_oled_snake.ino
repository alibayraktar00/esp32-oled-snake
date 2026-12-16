/*
 * ESP32 OLED Snake
 * Snake game for ESP32 + 2.42" OLED (SSD1309, 128x64) + analog joystick.
 * https://github.com/alibayraktar00/esp32-oled-snake
 *
 * Required library: U8g2 by olikraus (Arduino IDE > Library Manager > "U8g2")
 * Board: ESP32 Dev Module (Arduino-ESP32 core 3.x)
 *
 * --- JOYSTICK ---
 *   GND -> GND, +5V -> 3.3V  (do NOT use 5V: ESP32 ADC pins are 3.3V only)
 *   VRx -> GPIO34, VRy -> GPIO35, SW -> GPIO25
 *   Optional "turbo" push button: GPIO26 <-> GND
 *
 * --- OLED, SPI (7-pin modules: GND VCC SCK SDA RES DC CS) ---
 *   GND -> GND, VCC -> 3.3V
 *   SCK -> GPIO18, SDA (MOSI) -> GPIO23
 *   RES -> GPIO17, DC -> GPIO16, CS -> GPIO5
 *
 * --- OLED, I2C (set USE_I2C to 1) ---
 *   GND -> GND, VCC -> 3.3V, SCL -> GPIO22, SDA -> GPIO21, RES -> GPIO17
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <Preferences.h>

// ================= SETTINGS =================
#define LANG_TR        1      // 1 = Turkish screen texts, 0 = English
#define USE_I2C        0      // 0 = SPI display, 1 = I2C display
#define WRAP_WALLS     0      // 0 = hitting a wall ends the game, 1 = come out the other side
#define INVERT_X       0      // set to 1 if left/right is reversed
#define INVERT_Y       0      // set to 1 if up/down is reversed

// Joystick pins
const int JOY_X  = 34;
const int JOY_Y  = 35;
const int BTN_A  = 25;   // joystick button: start / pause / restart
const int BTN_B  = 26;   // optional button: hold for double speed

// OLED pins
const int OLED_CS  = 5;
const int OLED_DC  = 16;
const int OLED_RES = 17;

#if USE_I2C
U8G2_SSD1309_128X64_NONAME0_F_HW_I2C display(U8G2_R0, OLED_RES, /*SCL*/ 22, /*SDA*/ 21);
#else
U8G2_SSD1309_128X64_NONAME0_F_4W_HW_SPI display(U8G2_R0, OLED_CS, OLED_DC, OLED_RES);
#endif

// ================= SCREEN TEXTS =================
#if LANG_TR
#define T_TITLE     "YILAN"
#define T_SCORE     "SKOR"
#define T_BEST      "REKOR"
#define T_START     "BASLAMAK ICIN BAS"
#define T_RETRY     "TEKRAR ICIN BAS"
#define T_GAMEOVER  "OYUN BITTI"
#define T_WIN       "KAZANDIN!"
#define T_NEWBEST   "YENI REKOR!"
#define T_PAUSED    "DURAKLADI"
#else
#define T_TITLE     "SNAKE"
#define T_SCORE     "SCORE"
#define T_BEST      "BEST"
#define T_START     "PRESS TO START"
#define T_RETRY     "PRESS TO RETRY"
#define T_GAMEOVER  "GAME OVER"
#define T_WIN       "YOU WIN!"
#define T_NEWBEST   "NEW BEST!"
#define T_PAUSED    "PAUSED"
#endif

// ================= PLAYFIELD =================
// 8 px score bar on top, 128x56 playfield below.
// Each cell is 4x4 px -> 32 x 14 cells.
const int CELL    = 4;
const int TOP     = 8;
const int COLS    = 128 / CELL;          // 32
const int ROWS    = (64 - TOP) / CELL;   // 14
const int MAX_LEN = COLS * ROWS;

uint8_t snakeX[MAX_LEN];
uint8_t snakeY[MAX_LEN];
int snakeLen;

int dirX, dirY;          // current direction
int nextX, nextY;        // direction from joystick, applied on the next step

int foodX, foodY;
int score;
int best;

unsigned long lastStep;
int stepMs;              // ms per step; gets shorter as the score grows

enum State { MENU, PLAYING, PAUSED, GAME_OVER };
State state = MENU;

Preferences prefs;

// ================= INPUT =================
bool prevA = false;

// True only on the moment the button is pressed (holding counts as one press)
bool aPressed() {
  bool now = digitalRead(BTN_A) == LOW;
  bool result = now && !prevA;
  prevA = now;
  return result;
}

int readAvg(int pin) {
  long t = 0;
  for (int i = 0; i < 4; i++) t += analogRead(pin);
  return t / 4;
}

void readJoystick() {
  int x = readAvg(JOY_X);
  int y = readAvg(JOY_Y);
#if INVERT_X
  x = 4095 - x;
#endif
#if INVERT_Y
  y = 4095 - y;
#endif
  int dx = x - 2048;
  int dy = y - 2048;
  const int DEADZONE = 1000;

  if (abs(dx) < DEADZONE && abs(dy) < DEADZONE) return;

  int nx = 0, ny = 0;
  if (abs(dx) > abs(dy)) nx = dx > 0 ? 1 : -1;
  else                   ny = dy > 0 ? 1 : -1;

  // The snake cannot turn back onto itself
  if (nx == -dirX && ny == -dirY) return;
  nextX = nx;
  nextY = ny;
}

// ================= GAME LOGIC =================
bool onSnake(int x, int y) {
  for (int i = 0; i < snakeLen; i++)
    if (snakeX[i] == x && snakeY[i] == y) return true;
  return false;
}

void placeFood() {
  if (snakeLen >= MAX_LEN) return;
  do {
    foodX = random(COLS);
    foodY = random(ROWS);
  } while (onSnake(foodX, foodY));
}

void startGame() {
  snakeLen = 3;
  for (int i = 0; i < snakeLen; i++) {
    snakeX[i] = COLS / 2 - i;
    snakeY[i] = ROWS / 2;
  }
  dirX = nextX = 1;
  dirY = nextY = 0;
  score = 0;
  stepMs = 160;
  placeFood();
  lastStep = millis();
  state = PLAYING;
}

void endGame() {
  state = GAME_OVER;
  if (score > best) {
    best = score;
    prefs.putInt("best", best);
  }
}

void moveSnake() {
  dirX = nextX;
  dirY = nextY;

  int newX = snakeX[0] + dirX;
  int newY = snakeY[0] + dirY;

#if WRAP_WALLS
  newX = (newX + COLS) % COLS;
  newY = (newY + ROWS) % ROWS;
#else
  if (newX < 0 || newX >= COLS || newY < 0 || newY >= ROWS) { endGame(); return; }
#endif

  bool ate = (newX == foodX && newY == foodY);

  // The tail moves away this step (unless we ate), so its last cell is free
  int checkLen = ate ? snakeLen : snakeLen - 1;
  for (int i = 0; i < checkLen; i++) {
    if (snakeX[i] == newX && snakeY[i] == newY) { endGame(); return; }
  }

  if (ate && snakeLen < MAX_LEN) snakeLen++;

  // Shift the body by one and put the head in its new place
  for (int i = snakeLen - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }
  snakeX[0] = newX;
  snakeY[0] = newY;

  if (ate) {
    score++;
    if (stepMs > 60) stepMs -= 4;                   // speed up a little on each food
    if (snakeLen >= MAX_LEN) { endGame(); return; } // screen full: you win
    placeFood();
  }
}

// ================= DRAWING =================
void drawCentered(int y, const char* text) {
  int w = display.getStrWidth(text);
  display.drawStr((128 - w) / 2, y, text);
}

void drawTopBar() {
  char buf[24];
  display.setFont(u8g2_font_5x7_tr);
  snprintf(buf, sizeof(buf), T_SCORE " %d", score);
  display.drawStr(1, 6, buf);
  snprintf(buf, sizeof(buf), T_BEST " %d", best);
  display.drawStr(128 - display.getStrWidth(buf) - 1, 6, buf);
  display.drawHLine(0, TOP - 1, 128);
}

void drawGame() {
  drawTopBar();

#if !WRAP_WALLS
  display.drawFrame(0, TOP - 1, 128, 64 - TOP + 1);
#endif

  // Food: small rounded dot
  int fx = foodX * CELL, fy = TOP + foodY * CELL;
  display.drawPixel(fx + 1, fy);
  display.drawPixel(fx + 2, fy);
  display.drawBox(fx, fy + 1, 4, 2);
  display.drawPixel(fx + 1, fy + 3);
  display.drawPixel(fx + 2, fy + 3);

  // Snake: solid head, 1 px gap between body segments
  for (int i = 0; i < snakeLen; i++) {
    int px = snakeX[i] * CELL;
    int py = TOP + snakeY[i] * CELL;
    if (i == 0) display.drawBox(px, py, CELL, CELL);
    else        display.drawBox(px, py, CELL - 1, CELL - 1);
  }
}

void drawMenu() {
  display.setFont(u8g2_font_logisoso16_tr);
  drawCentered(24, T_TITLE);

  // Decoration: a little snake
  for (int i = 0; i < 8; i++) display.drawBox(36 + i * 6, 32, 5, 5);
  display.drawBox(88, 33, 3, 3);

  display.setFont(u8g2_font_5x7_tr);
  char buf[24];
  snprintf(buf, sizeof(buf), T_BEST ": %d", best);
  drawCentered(50, buf);
  if ((millis() / 500) % 2) drawCentered(61, T_START);
}

void drawGameOver() {
  display.setFont(u8g2_font_6x12_tr);
  drawCentered(16, snakeLen >= MAX_LEN ? T_WIN : T_GAMEOVER);

  char buf[24];
  display.setFont(u8g2_font_logisoso16_tr);
  snprintf(buf, sizeof(buf), "%d", score);
  drawCentered(38, buf);

  display.setFont(u8g2_font_5x7_tr);
  if (score > 0 && score == best) drawCentered(49, T_NEWBEST);
  if ((millis() / 500) % 2) drawCentered(61, T_RETRY);
}

void drawPaused() {
  drawGame();
  display.setDrawColor(0);
  display.drawBox(34, 26, 60, 16);
  display.setDrawColor(1);
  display.drawFrame(34, 26, 60, 16);
  display.setFont(u8g2_font_6x12_tr);
  drawCentered(38, T_PAUSED);
}

// ================= MAIN =================
void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  analogReadResolution(12);         // 0-4095
  analogSetAttenuation(ADC_11db);   // read the full 0-3.3V range

  randomSeed(esp_random());

  prefs.begin("snake", false);      // best score survives power loss
  best = prefs.getInt("best", 0);

#if USE_I2C
  display.setBusClock(400000);
#endif
  display.begin();
  display.setContrast(200);
}

void loop() {
  bool a = aPressed();

  switch (state) {
    case MENU:
      if (a) startGame();
      break;

    case PLAYING: {
      if (a) { state = PAUSED; break; }
      readJoystick();
      // Holding the optional button doubles the speed
      int ms = (digitalRead(BTN_B) == LOW) ? stepMs / 2 : stepMs;
      if (millis() - lastStep >= (unsigned long)ms) {
        lastStep = millis();
        moveSnake();
      }
      break;
    }

    case PAUSED:
      if (a) { state = PLAYING; lastStep = millis(); }
      break;

    case GAME_OVER:
      if (a) startGame();
      break;
  }

  display.clearBuffer();
  switch (state) {
    case MENU:      drawMenu();     break;
    case PLAYING:   drawGame();     break;
    case PAUSED:    drawPaused();   break;
    case GAME_OVER: drawGameOver(); break;
  }
  display.sendBuffer();
}
