# ESP32-C3 OLED Pong

Autonomous Pong simulation for an ESP32-C3 with a 128x64 SSD1306 OLED display. The game runs continuously with two virtual players: Portugal on the left side and a randomly selected 2026 World Cup opponent on the right side.

## Preview

| Gameplay | Point Screen | Victory Screen |
| --- | --- | --- |
| ![Gameplay preview](docs/images/gameplay.png) | ![Point screen preview](docs/images/point-screen.png) | ![Victory screen preview](docs/images/victory-screen.png) |

## Features

- SSD1306 128x64 I2C OLED output.
- ESP32-C3 Arduino firmware built with PlatformIO.
- Virtual two-player Pong simulation.
- Player 1 is always Portugal.
- Player 2 is randomly selected at the start of each match from a list of 10 qualified 2026 World Cup countries.
- 60 second match timer shown at the bottom center of the display.
- Score animations with the current score and team names.
- If the match ends tied, the game enters overtime and finishes on the next point.
- Victory animation with rockets.
- Paddle push animation when the ball is returned.
- OLED-friendly screen clearing during full-screen animations.

## Hardware

- ESP32-C3 development board.
- SSD1306 OLED display, 128x64, I2C.

### Wiring

| OLED Pin | ESP32-C3 Pin |
| --- | --- |
| SDA | GPIO 3 |
| SCL | GPIO 4 |
| VCC | 3.3V |
| GND | GND |

The firmware uses I2C address `0x3C`.

## Dependencies

The project uses PlatformIO with the Arduino framework.

PlatformIO libraries:

- `adafruit/Adafruit GFX Library`
- `adafruit/Adafruit SSD1306`
- Arduino `Wire`

These dependencies are declared in `platformio.ini`.

## Build

```powershell
pio run
```

## Upload

Replace `COM17` with your board port if needed.

```powershell
pio run -t upload --upload-port COM17
```

## Game Rules

Each match lasts 60 seconds. When the timer reaches zero, the player with the highest score wins. If both players have the same score, overtime starts and the next player to score wins the match.

After the victory animation, the score resets to `0-0`, a new opponent is selected, and the next match starts automatically.

## Opponent Pool

Portugal can play against one of these teams:

- Brasil
- Argentina
- Espanha
- Franca
- Alemanha
- Inglaterra
- Japao
- Mexico
- Marrocos
- Uruguai

Names are written without accents in the firmware to keep display text simple and ASCII-compatible.
