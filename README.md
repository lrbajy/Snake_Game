# Arduino Snake Game 🐍

**Made by:** _[your name]_
**Subject / Class:** _[subject, section]_
**Date:** _[date]_

A handheld Snake game I built using an Arduino, a small OLED screen, 5 buttons, and a buzzer. It has 3 game modes, 3 difficulty levels, sound effects, and saves your high scores even after you turn it off.

---

## Why I made this

I wanted a project that mixes coding and electronics. Snake is a classic game, so it felt like a good way to practice working with a display, button inputs, and a state machine. I also wanted to add my own twists (Time Attack and Maze Run) so it isn't just regular Snake.

---

## Parts I used

| Part | Quantity | Notes |
|------|----------|-------|
| Arduino board (Uno / Nano) | 1 | any board with the same pins should work |
| SSD1306 OLED display (128x64, I2C) | 1 | |
| Push buttons | 5 | Up, Down, Left, Right, Start |
| Passive buzzer | 1 | for sound effects |
| Breadboard and jumper wires | - | |

---

## Wiring

All buttons connect between the pin and **GND**. I used `INPUT_PULLUP` in the code, so I didn't need any extra resistors.

| Component | Arduino pin |
|-----------|-------------|
| Button UP | D3 |
| Button DOWN | D4 |
| Button LEFT | D5 |
| Button RIGHT | D6 |
| Button START | D7 |
| Buzzer | D8 |
| OLED SDA | A4 (SDA) |
| OLED SCL | A5 (SCL) |
| OLED VCC / GND | 5V (or 3.3V, check your screen) / GND |

> Pin A3 is left unconnected on purpose. The code reads it to get a random number so the food and rocks appear in different places each game.

---

## Software and libraries

- Arduino IDE
- **U8g2** library (for the OLED), installed from the Library Manager
- `Wire.h` and `EEPROM.h` (these come with Arduino)

### Files

```
snake_game/
├── snake_game.ino          <- main code
├── jetbrainsmono_font.h    <- custom font for the title screen
└── README.md
```

Both the `.ino` and the `.h` file need to be in the **same folder** (and the folder name must match the `.ino` name), or the IDE won't find the font.

---

## How to run it

1. Wire everything up like the table above.
2. Install the **U8g2** library.
3. Open `snake_game.ino` in the Arduino IDE.
4. Pick your board and port, then press **Upload**.
5. Press START on the title screen and play!

---

## Controls

| Button | In menus | In game |
|--------|----------|---------|
| UP / DOWN | move selection | turn the snake |
| LEFT | go back | turn the snake (when paused: quit to menu) |
| RIGHT | select | turn the snake |
| START | select | pause / resume |

On the Game Over screen: **START** = retry, **LEFT** = back to the menu.

---

## Game modes

### 1. Classic
Eat as much food as you can. The snake gets faster every time it eats (until it reaches the max speed for that level).

### 2. Time Attack
You have a countdown timer. Every food gives you **+3 seconds**, up to a max of 99 seconds. The game ends when time runs out.

### 3. Maze Run
There is a fixed maze with walls. Eat the goal number of food as fast as you can. Your **best time** is saved instead of a score. The speed stays the same in this mode.

---

## Levels

| Level | Speed | Rocks | Walls | Time Attack time | Maze goal |
|-------|-------|-------|-------|------------------|-----------|
| EASY | slow | 0 | wrap around | 90s | 8 food |
| MEDIUM | medium | 4 | solid | 60s | 12 food |
| HARD | fast | 8 | solid | 45s | 15 food |

- **Rocks** are the hollow squares. If you hit one, the game is over.
- **Wrap around** means you come out the other side when you hit the edge.

---

## Features

- 3 game modes and 3 levels (9 combinations)
- Pause menu (the pause time doesn't count in Time Attack or Maze Run)
- Sound effects for eating, menu moves, winning, and crashing
- High scores saved in **EEPROM**, separate for every mode and level
- Button debouncing so one press = one action
- Can't reverse into yourself by pressing two buttons quickly

---

## How the code works (short version)

- **State machine:** the game is always in one state: title, mode menu, level menu, playing, paused, or game over. `loop()` uses a `switch` to handle whichever one is active.
- **Buttons:** `updateButtons()` debounces every button and sets `pressed[]` to true for one loop only, so holding a button doesn't repeat.
- **Snake:** the body is stored in two arrays (`snakeX[]`, `snakeY[]`). Every move shifts the body forward and adds the new head position.
- **Mazes:** the walls are stored as rectangles in flash memory (`PROGMEM`) to save RAM, since the Arduino has very little.
- **Display:** I used U8g2 in **page buffer mode** (`firstPage()` / `nextPage()`) which uses much less RAM than a full buffer.
- **High scores:** saved with `EEPROM.put()` and loaded with `EEPROM.get()` at startup.

---

## Problems I ran into

- **Compile error: `'State' was not declared in this scope`.** The Arduino IDE auto-creates function prototypes at the top of the file, *before* my `enum State`. I fixed it by adding my own prototype (`void setState(State s);`) right after the enum.
- **Running out of RAM.** The full display buffer was too big, so I switched to page buffer mode and moved the level descriptions and maze data into flash.
- **Snake reversing into itself.** If you pressed two directions very fast, the snake could turn back on itself. I fixed it by checking against the direction actually used on the last move, not just the last button press.

---

## Things I want to add later

- More mazes and game modes
- A smaller custom font for the menus
- A reset-high-scores option
- A nice case for it (maybe 3D printed)

---

## Credits

- [U8g2](https://github.com/olikraus/u8g2) library by olikraus
- **JetBrains Mono** font, licensed under the SIL Open Font License 1.1
- Snake game idea: the classic Nokia game

---

_Made for school. Thanks for checking out my project!_
