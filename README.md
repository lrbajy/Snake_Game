# Snake Game

A simple Arduino game project that plays Snake on a small OLED screen, makes sounds with a buzzer, and is controlled with 5 push buttons. It has 3 game modes, 3 levels, and saves your high scores.

## What You Need

To use this project, you will need:

* 1 Arduino board
 
* 1 OLED display (SSD1306, 128x64, I2C)
  Used to show the game
* 5 push buttons
  Used for Up, Down, Left, Right, and Start controls
* 1 passive buzzer
  Used for the game sounds
* 1 breadboard
  Useful for quick wiring without soldering
* Jumper wires
  Male-to-male jumper wires are usually enough
* USB cable for your Arduino
  Used to upload the sketch and power the board

No resistors are needed. The buttons use the Arduino's built-in pull-up resistors.

## Wiring

### OLED Display (128x64 I2C)

| OLED Pin | Arduino Uno Pin |
|---|---|
| SDA | A4 |
| SCL | A5 |
| VCC | 5V (or 3.3V, check your display) |
| GND | GND |

### Push Buttons

Connect one leg of each button to its assigned pin and the other leg to GND.

| Button | Arduino Uno Pin |
|---|---|
| UP | D3 |
| DOWN | D4 |
| LEFT | D5 |
| RIGHT | D6 |
| START | D7 |

### Passive Buzzer

| Buzzer Pin | Arduino Uno Pin |
|---|---|
| Positive (+) | D8 |
| Negative (-) | GND |

**Notes:**
* No external resistors are needed for the buttons because the code uses `INPUT_PULLUP`.
* Leave pin A3 empty because the game uses it to generate random numbers.
* If you use different pins, update `BTN_UP`, `BTN_DOWN`, `BTN_LEFT`, `BTN_RIGHT`, `BTN_START`, and `BUZZER` in the code.

## Breadboard Setup

1. Place the 5 buttons on the breadboard
2. Connect one leg of each button to its pin (D3 to D7)
3. Connect the other leg of every button to GND
4. Place the buzzer on the breadboard
5. Connect the positive side to D8 and the other side to GND
6. Connect the OLED display to A4, A5, power, and GND
7. Plug the Arduino into your computer with a USB cable

## How to Use

1. Install the Arduino IDE
2. Install the U8g2 library from the Library Manager
3. Put `snake_game.ino` and `jetbrainsmono_font.h` in the same folder named `snake_game`
4. Open `snake_game.ino` in the Arduino IDE
5. Connect your Arduino board
6. Select the correct board and port
7. Upload the sketch
8. Press START on the title screen
9. Pick a game mode and a level, then play

## Controls

* UP / DOWN: move in the menus, turn the snake
* LEFT: go back in the menus, turn the snake
* RIGHT: select in the menus, turn the snake
* START: select, pause, or resume

On the Game Over screen, press START to retry or LEFT to go back to the menu.

## Game Modes

* Classic: eat as much food as you can, the snake gets faster every time it eats
* Time Attack: beat the clock, every food gives you 3 more seconds
* Maze Run: eat the goal amount of food in a maze as fast as you can, your best time is saved

## Levels

* Easy: slow speed, no rocks, walls wrap around
* Medium: medium speed, 4 rocks, solid walls
* Hard: fast speed, 8 rocks, solid walls

High scores are saved separately for every mode and level, even after you turn off the Arduino.

## Notes

* Make sure your OLED display is SSD1306 and has a resolution of 128x64
* Make sure the buttons are connected to the correct pins
* If the OLED does not display anything, check:
   * the SDA and SCL connections
   * the power and GND connections
   * whether your display is SSD1306 or SH1106
* If the buzzer makes no sound, check:
   * the wiring
   * whether the buzzer is passive
   * the buzzer polarity
* If a button does not work, check its connection to GND and its assigned digital pin
* Make sure pin A3 is not used by another component because the game uses it for random numbers
