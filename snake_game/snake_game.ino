// Snake Game - Arduino Uno

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <EEPROM.h>
#include "jetbrainsmono_font.h"

// OLED display setup
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Button and buzzer pins
#define BTN_UP     3
#define BTN_DOWN   4
#define BTN_LEFT   5
#define BTN_RIGHT  6
#define BTN_START  7
#define BUZZER     8

enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_START, B_COUNT };
const byte btnPins[B_COUNT] = { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_START };

#define CELL       4
#define MAX_SNAKE  120
#define MAX_OBST   12

// Game area limits
#define MIN_X 1
#define MAX_X 30
#define MIN_Y 3
#define MAX_Y 14

// Available game modes
enum GameMode { MODE_CLASSIC, MODE_TIME, MODE_MAZE, MODE_COUNT };

const char* const modeNames[MODE_COUNT] = { "CLASSIC", "TIME ATTACK", "MAZE RUN" };
const bool modeLocked[MODE_COUNT] = { false, false, false };

// Difficulty settings
struct Level {
  const char* name;
  unsigned int startSpeed;
  unsigned int minSpeed;
  byte obstacles;
  bool wrap;
  byte timeLimit;
  byte mazeGoal;
};

#define LEVEL_COUNT 3

const Level levels[LEVEL_COUNT] = {
  { "EASY", 200, 120, 0, true, 90, 8 },
  { "MEDIUM", 150, 90, 4, false, 60, 12 },
  { "HARD", 110, 60, 8, false, 45, 15 }
};

const char* const levelNames[LEVEL_COUNT] = { "EASY", "MEDIUM", "HARD" };

// Time settings
#define TIME_BONUS_MS 3000UL
#define TIME_MAX_MS 99000UL

// Descriptions shown in the level menu
const char d0[] PROGMEM = "Slow, walls wrap";
const char d1[] PROGMEM = "Solid walls, rocks";
const char d2[] PROGMEM = "Fast, many rocks";
const char d3[] PROGMEM = "90s, walls wrap";
const char d4[] PROGMEM = "60s, solid + rocks";
const char d5[] PROGMEM = "45s, fast + rocks";
const char d6[] PROGMEM = "Eat 8, open maze";
const char d7[] PROGMEM = "Eat 12, twisty maze";
const char d8[] PROGMEM = "Eat 15, tight maze";

const char* const descTable[MODE_COUNT * LEVEL_COUNT] PROGMEM = {
  d0, d1, d2, d3, d4, d5, d6, d7, d8
};

// Get the description of the selected level
void getLevelDesc(byte mode, byte level, char* out) {
  strcpy_P(out, (PGM_P)pgm_read_word(&descTable[mode * LEVEL_COUNT + level]));
}

// Maze obstacle positions
const byte maze0[] PROGMEM = {
  8, 3, 1, 4,
  8, 11, 1, 4,
  22, 3, 1, 4,
  22, 11, 1, 4
};

const byte maze1[] PROGMEM = {
  5, 5, 8, 1,
  18, 11, 8, 1,
  16, 4, 1, 3,
  14, 10, 1, 3
};

const byte maze2[] PROGMEM = {
  4, 5, 10, 1,
  18, 5, 10, 1,
  4, 11, 10, 1,
  18, 11, 10, 1,
  14, 3, 1, 3,
  16, 13, 1, 2
};

const byte* const mazes[LEVEL_COUNT] = { maze0, maze1, maze2 };
const byte mazeRects[LEVEL_COUNT] = { 4, 4, 6 };

// Game screen states
enum State {
  ST_TITLE,
  ST_MODE_MENU,
  ST_LEVEL_MENU,
  ST_PLAY,
  ST_PAUSE,
  ST_GAMEOVER
};

void setState(State s);

enum EndKind { END_CRASH, END_TIMEUP, END_WIN };

State state = ST_TITLE;
bool needRedraw = true;

// Menu selections
byte menuIndex = 0;
byte selMode = MODE_CLASSIC;
byte selLevel = 0;

// Snake position
byte snakeX[MAX_SNAKE];
byte snakeY[MAX_SNAKE];
int snakeLength = 4;

// Snake movement direction
int dirX = 1, dirY = 0;
int pendX = 1, pendY = 0;

// Obstacle positions
byte obstX[MAX_OBST];
byte obstY[MAX_OBST];
byte obstCount = 0;

// Food position and score
int foodX, foodY;
int score = 0;

byte foodEaten = 0;
byte foodGoal = 0;

// Game timer
unsigned long timeLeftMs = 0;
unsigned long elapsedMs = 0;
unsigned long lastTimeTick = 0;

byte endKind = END_CRASH;
bool newHighScore = false;

// High scores for each mode and level
uint16_t highScore[MODE_COUNT][LEVEL_COUNT];

char hudMid[10];
char hudHi[10];

unsigned long lastMove = 0;
unsigned long gameSpeed = 180;

// Button debounce settings
#define DEBOUNCE_MS 25

bool lastRead[B_COUNT];
bool stableState[B_COUNT];
bool pressed[B_COUNT];
unsigned long lastChange[B_COUNT];

// Set all buttons as input
void initButtons() {
  for (byte i = 0; i < B_COUNT; i++) {
    pinMode(btnPins[i], INPUT_PULLUP);
    lastRead[i] = stableState[i] = HIGH;
    pressed[i] = false;
    lastChange[i] = 0;
  }
}

// Check if a button was pressed
void updateButtons() {
  unsigned long now = millis();

  for (byte i = 0; i < B_COUNT; i++) {
    bool r = digitalRead(btnPins[i]);
    pressed[i] = false;

    if (r != lastRead[i]) {
      lastRead[i] = r;
      lastChange[i] = now;
    }

    if ((now - lastChange[i]) > DEBOUNCE_MS && r != stableState[i]) {
      stableState[i] = r;
      if (r == LOW) pressed[i] = true;
    }
  }
}

// Check the start button
bool selectPressed() {
  return pressed[B_START] || pressed[B_RIGHT];
}

// Check the back button
bool backPressed() {
  return pressed[B_LEFT];
}

// Play a buzzer sound
void beep(int frequency, int duration) {
  tone(BUZZER, frequency, duration);
}

// Get the EEPROM address for a high score
int eepromAddr(byte mode, byte level) {
  return (mode * LEVEL_COUNT + level) * 2;
}

// Load saved high scores
void loadHighScores() {
  for (byte m = 0; m < MODE_COUNT; m++) {
    for (byte l = 0; l < LEVEL_COUNT; l++) {
      uint16_t v;
      EEPROM.get(eepromAddr(m, l), v);

      if (v == 0xFFFF) v = 0;

      highScore[m][l] = v;
    }
  }
}

// Save a new high score
void saveHighScore(byte mode, byte level) {
  EEPROM.put(eepromAddr(mode, level), highScore[mode][level]);
}

// Change the current screen
void setState(State s) {
  state = s;
  needRedraw = true;
}

// Draw text in the center of the OLED
void drawCentered(const char* text, int y) {
  int w = u8g2.getStrWidth(text);
  u8g2.drawStr((128 - w) / 2, y, text);
}

// Check if a position is occupied by the snake
bool cellHasSnake(int x, int y) {
  for (int i = 0; i < snakeLength; i++) {
    if (snakeX[i] == x && snakeY[i] == y) return true;
  }

  return false;
}

// Check if a position is inside a maze wall
bool mazeHit(int x, int y) {
  const byte* m = mazes[selLevel];

  for (byte r = 0; r < mazeRects[selLevel]; r++) {
    int rx = pgm_read_byte(m++);
    int ry = pgm_read_byte(m++);
    int rw = pgm_read_byte(m++);
    int rh = pgm_read_byte(m++);

    if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) {
      return true;
    }
  }

  return false;
}

// Check if a position has an obstacle
bool cellHasObstacle(int x, int y) {
  for (byte i = 0; i < obstCount; i++) {
    if (obstX[i] == x && obstY[i] == y) return true;
  }

  if (selMode == MODE_MAZE && mazeHit(x, y)) return true;

  return false;
}

// Create random obstacles
void spawnObstacles(byte count) {
  obstCount = 0;

  for (byte n = 0; n < count && n < MAX_OBST; n++) {
    int x, y;
    bool ok;

    do {
      x = random(MIN_X, MAX_X + 1);
      y = random(MIN_Y, MAX_Y + 1);

      ok = !cellHasSnake(x, y) && !cellHasObstacle(x, y);

      if (y == 8 && x >= 8 && x <= 26) {
        ok = false;
      }

    } while (!ok);

    obstX[obstCount] = x;
    obstY[obstCount] = y;
    obstCount++;
  }
}

// Place food in a random empty position
void spawnFood() {
  bool valid;

  do {
    valid = true;

    foodX = random(MIN_X, MAX_X + 1);
    foodY = random(MIN_Y, MAX_Y + 1);

    if (cellHasSnake(foodX, foodY) || cellHasObstacle(foodX, foodY)) {
      valid = false;
    }

  } while (!valid);
}

// Start a new game
void startGame() {
  const Level& lv = levels[selLevel];

  snakeLength = 4;
  score = 0;
  foodEaten = 0;
  newHighScore = false;
  endKind = END_CRASH;

  dirX = pendX = 1;
  dirY = pendY = 0;

  gameSpeed = lv.startSpeed;
  timeLeftMs = (unsigned long)lv.timeLimit * 1000UL;
  elapsedMs = 0;
  foodGoal = lv.mazeGoal;

  // Set the starting snake position
  for (int i = 0; i < snakeLength; i++) {
    snakeX[i] = 16 - i;
    snakeY[i] = 8;
  }

  obstCount = 0;

  if (selMode != MODE_MAZE) {
    spawnObstacles(lv.obstacles);
  }

  spawnFood();

  lastMove = lastTimeTick = millis();

  beep(1000, 100);

  setState(ST_PLAY);
}

// End the current game
void endGame(byte kind) {
  endKind = kind;

  if (kind == END_WIN) {
    beep(1500, 300);
  } else if (kind == END_TIMEUP) {
    beep(400, 400);
  } else {
    beep(200, 500);
  }

  // Check and save the best score
  if (selMode == MODE_MAZE) {
    if (kind == END_WIN) {
      uint16_t sec = elapsedMs / 1000UL;

      if (sec < 1) sec = 1;

      uint16_t best = highScore[selMode][selLevel];

      if (best == 0 || sec < best) {
        highScore[selMode][selLevel] = sec;
        saveHighScore(selMode, selLevel);
        newHighScore = true;
      }
    }
  } else if (score > highScore[selMode][selLevel]) {
    highScore[selMode][selLevel] = score;
    saveHighScore(selMode, selLevel);
    newHighScore = true;
  }

  setState(ST_GAMEOVER);
}

// Read the direction buttons
void readDirection() {
  if (pressed[B_UP] && dirY != 1) {
    pendX = 0;
    pendY = -1;
  }

  if (pressed[B_DOWN] && dirY != -1) {
    pendX = 0;
    pendY = 1;
  }

  if (pressed[B_LEFT] && dirX != 1) {
    pendX = -1;
    pendY = 0;
  }

  if (pressed[B_RIGHT] && dirX != -1) {
    pendX = 1;
    pendY = 0;
  }
}

// Move the snake to the next position
void moveSnake() {
  const Level& lv = levels[selLevel];

  dirX = pendX;
  dirY = pendY;

  int newX = snakeX[0] + dirX;
  int newY = snakeY[0] + dirY;

  bool wrap = lv.wrap && (selMode != MODE_MAZE);

  // Check the screen boundaries
  if (wrap) {
    if (newX < MIN_X) newX = MAX_X;
    if (newX > MAX_X) newX = MIN_X;
    if (newY < MIN_Y) newY = MAX_Y;
    if (newY > MAX_Y) newY = MIN_Y;
  } else if (newX < MIN_X || newX > MAX_X || newY < MIN_Y || newY > MAX_Y) {
    endGame(END_CRASH);
    return;
  }

  // Check if the snake hits an obstacle
  if (cellHasObstacle(newX, newY)) {
    endGame(END_CRASH);
    return;
  }

  bool eating = (newX == foodX && newY == foodY);
  int checkLength = eating ? snakeLength : snakeLength - 1;

  // Check if the snake hits itself
  for (int i = 0; i < checkLength; i++) {
    if (snakeX[i] == newX && snakeY[i] == newY) {
      endGame(END_CRASH);
      return;
    }
  }

  // Increase the score when food is eaten
  if (eating) {
    if (snakeLength < MAX_SNAKE) {
      snakeLength++;
    }

    score += 10;
    foodEaten++;

    beep(1200, 80);

    // Add extra time in Time Attack mode
    if (selMode == MODE_TIME) {
      timeLeftMs += TIME_BONUS_MS;

      if (timeLeftMs > TIME_MAX_MS) {
        timeLeftMs = TIME_MAX_MS;
      }
    }

    // Make the snake faster
    if (selMode != MODE_MAZE && gameSpeed > lv.minSpeed) {
      gameSpeed -= 4;
    }
  }

  // Update the snake body positions
  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = newX;
  snakeY[0] = newY;

  // Create new food after eating
  if (eating) {
    if (selMode == MODE_MAZE && foodEaten >= foodGoal) {
      endGame(END_WIN);
      return;
    }

    spawnFood();
  }
}

// Draw the title screen
void drawTitle(bool blinkOn) {
  u8g2.firstPage();

  do {
    u8g2.drawFrame(0, 0, 128, 64);

    u8g2.setFont(u8g2_font_jetbrainsmono_bold_20_tr);
    drawCentered("SNAKE", 26);

    for (byte i = 0; i < 9; i++) {
      u8g2.drawBox(30 + i * 5, 32, 4, 4);
    }

    u8g2.drawDisc(30 + 9 * 5 + 6, 34, 2);

    u8g2.setFont(u8g2_font_6x10_tf);

    if (blinkOn) {
      drawCentered("PRESS START", 55);
    }

  } while (u8g2.nextPage());
}

// Draw the game menu
void drawMenu(const char* title,
              const char* const items[],
              byte count,
              byte sel,
              const bool* locked,
              const char* hint) {

  u8g2.firstPage();

  do {
    u8g2.drawFrame(0, 0, 128, 64);

    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.setDrawColor(1);

    drawCentered(title, 11);
    u8g2.drawHLine(4, 14, 120);

    // Display the menu options
    for (byte i = 0; i < count; i++) {
      int y = 27 + i * 12;

      if (i == sel) {
        u8g2.drawBox(8, y - 9, 112, 11);
        u8g2.setDrawColor(0);
      }

      u8g2.drawStr(14, y, items[i]);

      if (locked && locked[i]) {
        u8g2.drawStr(90, y, "SOON");
      }

      u8g2.setDrawColor(1);
    }

    if (hint) {
      u8g2.setFont(u8g2_font_5x7_tf);
      drawCentered(hint, 61);
    }

  } while (u8g2.nextPage());
}

// Prepare the score and time information
void prepareHud() {
  uint16_t hi = highScore[selMode][selLevel];

  if (selMode == MODE_MAZE) {
    snprintf(hudMid, sizeof(hudMid), "F:%d/%d", foodEaten, foodGoal);

    if (hi) {
      snprintf(hudHi, sizeof(hudHi), "BT:%u", hi);
    } else {
      strcpy(hudHi, "BT:--");
    }

  } else {
    if (selMode == MODE_TIME) {
      snprintf(hudMid, sizeof(hudMid), "T:%lu", (timeLeftMs + 999UL) / 1000UL);
    } else {
      strcpy(hudMid, levels[selLevel].name);
    }

    snprintf(hudHi, sizeof(hudHi), "HI:%u", hi);
  }
}

// Draw the snake, food, and obstacles
void renderGame() {
  u8g2.setFont(u8g2_font_5x7_tf);

  u8g2.setCursor(3, 8);
  u8g2.print("SC:");
  u8g2.print(score);

  u8g2.drawStr(48, 8, hudMid);
  u8g2.drawStr(90, 8, hudHi);

  u8g2.drawFrame(3, 11, 122, 50);

  // Draw maze walls
  if (selMode == MODE_MAZE) {
    const byte* m = mazes[selLevel];

    for (byte r = 0; r < mazeRects[selLevel]; r++) {
      int rx = pgm_read_byte(m++);
      int ry = pgm_read_byte(m++);
      int rw = pgm_read_byte(m++);
      int rh = pgm_read_byte(m++);

      u8g2.drawBox(rx * CELL, ry * CELL, rw * CELL, rh * CELL);
    }
  }

  // Draw obstacles
  for (byte i = 0; i < obstCount; i++) {
    u8g2.drawFrame(obstX[i] * CELL, obstY[i] * CELL, CELL, CELL);
  }

  // Draw food
  u8g2.drawDisc(foodX * CELL + 2, foodY * CELL + 2, 2);

  // Draw snake body
  for (int i = 0; i < snakeLength; i++) {
    u8g2.drawBox(snakeX[i] * CELL, snakeY[i] * CELL, CELL, CELL);
  }
}

// Refresh the game screen
void drawGame() {
  prepareHud();

  u8g2.firstPage();

  do {
    renderGame();
  } while (u8g2.nextPage());
}

// Draw the pause screen
void drawPause() {
  prepareHud();

  u8g2.firstPage();

  do {
    renderGame();

    u8g2.setDrawColor(0);
    u8g2.drawBox(24, 22, 80, 26);

    u8g2.setDrawColor(1);
    u8g2.drawFrame(24, 22, 80, 26);

    u8g2.setFont(u8g2_font_6x10_tf);
    drawCentered("PAUSED", 35);

    u8g2.setFont(u8g2_font_5x7_tf);
    drawCentered("START:GO  LEFT:QUIT", 45);

  } while (u8g2.nextPage());
}

// Draw the game over screen
void drawGameOver() {
  char line1[24];
  char line2[24];
  const char* title;

  if (endKind == END_WIN) {
    title = "MAZE CLEAR!";
  } else if (endKind == END_TIMEUP) {
    title = "TIME UP!";
  } else {
    title = "GAME OVER";
  }

  uint16_t best = highScore[selMode][selLevel];

  if (selMode == MODE_MAZE) {
    if (endKind == END_WIN) {
      snprintf(line1, sizeof(line1), "Time: %lus", elapsedMs / 1000UL);
    } else {
      snprintf(line1, sizeof(line1), "Food: %d/%d", foodEaten, foodGoal);
    }

    if (newHighScore) {
      strcpy(line2, "NEW BEST TIME!");
    } else if (best) {
      snprintf(line2, sizeof(line2), "Best: %us", best);
    } else {
      strcpy(line2, "Best: --");
    }

  } else {
    snprintf(line1, sizeof(line1), "Score: %d", score);

    if (newHighScore) {
      strcpy(line2, "NEW HIGH SCORE!");
    } else {
      snprintf(line2, sizeof(line2), "Best: %u", best);
    }
  }

  u8g2.firstPage();

  do {
    u8g2.drawFrame(0, 0, 128, 64);

    u8g2.setFont(u8g2_font_ncenB10_tr);
    drawCentered(title, 17);

    u8g2.setFont(u8g2_font_6x10_tf);
    drawCentered(line1, 31);
    drawCentered(line2, 43);

    u8g2.setFont(u8g2_font_5x7_tf);
    drawCentered("START:RETRY  LEFT:MENU", 58);

  } while (u8g2.nextPage());
}

// Runs once when the Arduino starts
void setup() {
  initButtons();

  pinMode(BUZZER, OUTPUT);

  Wire.begin();
  u8g2.begin();

  // Use a random value to make food positions different
  randomSeed(analogRead(A3));

  loadHighScores();

  setState(ST_TITLE);
}

// Main game loop
void loop() {
  updateButtons();

  switch (state) {

    // Title screen
    case ST_TITLE: {
      static bool lastBlink = false;
      bool blinkOn = (millis() / 500) % 2;

      if (needRedraw || blinkOn != lastBlink) {
        lastBlink = blinkOn;
        needRedraw = false;
        drawTitle(blinkOn);
      }

      if (selectPressed()) {
        beep(1000, 60);
        menuIndex = selMode;
        setState(ST_MODE_MENU);
      }

      break;
    }

    // Game mode selection
    case ST_MODE_MENU: {
      if (pressed[B_UP]) {
        menuIndex = (menuIndex + MODE_COUNT - 1) % MODE_COUNT;
        needRedraw = true;
        beep(800, 20);
      }

      if (pressed[B_DOWN]) {
        menuIndex = (menuIndex + 1) % MODE_COUNT;
        needRedraw = true;
        beep(800, 20);
      }

      if (selectPressed()) {
        if (modeLocked[menuIndex]) {
          beep(200, 150);
        } else {
          selMode = menuIndex;
          beep(1000, 60);
          menuIndex = selLevel;
          setState(ST_LEVEL_MENU);
          break;
        }
      }

      if (backPressed()) {
        beep(600, 40);
        setState(ST_TITLE);
        break;
      }

      if (needRedraw) {
        needRedraw = false;

        drawMenu("GAME TYPE", modeNames, MODE_COUNT, menuIndex,
                 modeLocked, "UP/DOWN  START:OK");
      }

      break;
    }

    // Difficulty selection
    case ST_LEVEL_MENU: {
      if (pressed[B_UP]) {
        menuIndex = (menuIndex + LEVEL_COUNT - 1) % LEVEL_COUNT;
        needRedraw = true;
        beep(800, 20);
      }

      if (pressed[B_DOWN]) {
        menuIndex = (menuIndex + 1) % LEVEL_COUNT;
        needRedraw = true;
        beep(800, 20);
      }

      if (selectPressed()) {
        selLevel = menuIndex;
        startGame();
        break;
      }

      if (backPressed()) {
        beep(600, 40);
        menuIndex = selMode;
        setState(ST_MODE_MENU);
        break;
      }

      if (needRedraw) {
        needRedraw = false;

        char desc[26];
        getLevelDesc(selMode, menuIndex, desc);

        drawMenu(modeNames[selMode], levelNames, LEVEL_COUNT, menuIndex,
                 NULL, desc);
      }

      break;
    }

    // Main gameplay
    case ST_PLAY: {
      if (pressed[B_START]) {
        beep(700, 50);
        setState(ST_PAUSE);
        break;
      }

      readDirection();

      unsigned long now = millis();

      // Update the game timer
      unsigned long dt = now - lastTimeTick;
      lastTimeTick = now;

      if (selMode == MODE_TIME) {
        if (dt >= timeLeftMs) {
          timeLeftMs = 0;
          endGame(END_TIMEUP);
          break;
        }

        timeLeftMs -= dt;

      } else if (selMode == MODE_MAZE) {
        elapsedMs += dt;
      }

      // Move the snake based on its speed
      if (now - lastMove >= gameSpeed) {
        lastMove = now;
        moveSnake();

        if (state == ST_PLAY) {
          drawGame();
        }
      }

      break;
    }

    // Pause screen
    case ST_PAUSE: {
      if (needRedraw) {
        needRedraw = false;
        drawPause();
      }

      if (pressed[B_START]) {
        beep(900, 50);

        lastMove = lastTimeTick = millis();

        pendX = dirX;
        pendY = dirY;

        setState(ST_PLAY);
        drawGame();

      } else if (backPressed()) {
        beep(600, 40);
        menuIndex = selLevel;
        setState(ST_LEVEL_MENU);
      }

      break;
    }

    // Game over screen
    case ST_GAMEOVER: {
      if (needRedraw) {
        needRedraw = false;
        drawGameOver();
      }

      if (pressed[B_START]) {
        startGame();

      } else if (backPressed()) {
        beep(600, 40);
        menuIndex = selLevel;
        setState(ST_LEVEL_MENU);
      }

      break;
    }
  }
}