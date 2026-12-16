# ESP32 OLED Snake 🐍

**English** | [Türkçe](README.tr.md)

The classic Snake game running on an **ESP32** with a **2.42" OLED display** and an **analog joystick**. There is no computer and no app involved: plug it into USB power and play.

![Finished build](docs/photos/setup-side.jpg)

## Features
- 128x64 playfield with a score bar (32 x 14 cells)
- Smooth movement driven by a joystick, with a dead zone so the snake doesn't jitter
- The game speeds up a little every time you eat
- Pause and resume with the joystick button
- High score saved in the ESP32's flash memory, so it survives power loss
- Optional "turbo" button: hold it to move at double speed
- Turkish or English screen texts (one setting)
- Works with **SPI** (7-pin) and **I2C** (4-pin) versions of the display

## Parts list

| Part | Qty | Notes |
|------|-----|-------|
| ESP32 development board | 1 | Any classic ESP32 DevKit (ESP32-WROOM-32 / ESP32-WROOM-32D, 30 or 38 pins). |
| 2.42" OLED display, 128x64, SSD1309 | 1 | Usually sold as "2.42 inch OLED SPI/I2C". This build uses the **7-pin SPI** version (pins: GND VCC SCK SDA RES DC CS). Any color works. |
| Analog joystick module (KY-023 or similar) | 1 | 5 pins: GND, +5V, VRx, VRy, SW |
| Breadboard, full size (830 points) | 1 | Holds the ESP32 and the display |
| Breadboard, half size (400 points) | 1 | Holds the joystick, so you can hold it like a controller |
| Jumper wires | ~15 | Male-to-male for the breadboard. Female-to-male if you connect the display's pins directly. |
| USB cable | 1 | Must be a **data** cable, not a charge-only one. Micro-USB or USB-C depending on your board. |
| Push button (optional) | 1 | Turbo button on GPIO26 |

## Wiring

![Wiring diagram](docs/wiring-diagram.svg)

> ⚠️ **Power everything from the ESP32's 3.3V pin, not 5V.**
> The joystick is labeled "+5V", but the voltage it outputs on VRx/VRy follows its supply. With 5V it would send up to 5V into the ESP32's analog pins, which only accept 3.3V. That gives wrong readings and can damage the chip.

### Joystick → ESP32

| Joystick | ESP32 |
|----------|-------|
| GND | GND |
| +5V | **3.3V** |
| VRx | GPIO34 |
| VRy | GPIO35 |
| SW | GPIO25 |

### OLED (SPI, 7 pins) → ESP32

| OLED | ESP32 | What it does |
|------|-------|--------------|
| GND | GND | Ground |
| VCC | 3.3V | Power |
| SCK (some boards print SCL or D0) | GPIO18 | SPI clock |
| SDA (some boards print D1) | GPIO23 | SPI data (MOSI) |
| RES | GPIO17 | Reset. Must be connected, or the display may stay dark. |
| DC | GPIO16 | Data/command select |
| CS | GPIO5 | Chip select |

On SPI boards the pins are often still printed as SCL/SDA. On this module they are the SPI clock and data lines, not I2C.

### OLED (I2C, 4 pins) → ESP32
If your display only has 4 pins, or it was configured for I2C, set `#define USE_I2C 1` in the code and wire it like this:

| OLED | ESP32 |
|------|-------|
| GND | GND |
| VCC | 3.3V |
| SCL | GPIO22 |
| SDA | GPIO21 |
| RES (if present) | GPIO17 |

### Optional turbo button
Connect one leg to **GPIO26** and the other to **GND**. No resistor is needed because the code turns on the ESP32's internal pull-up resistor. The game works fine without it.

### How I laid out the breadboards
I used **two breadboards**: a full-size one and a half-size one.

![Top view](docs/photos/setup-top.jpg)

1. **Full breadboard:** holds the ESP32. Jumper wires go into the holes next to its pins. The display sits beside it, with its 7 pins wired to the ESP32.
2. **Half breadboard:** holds the joystick by its pin header, next to the main board. This keeps it steady while you play, and the joystick's wires plug in right next to its pins.
3. Run the ESP32's **3.3V** and **GND** pins to the **+** and **−** power rails of the breadboard. Then feed the joystick and the display from those rails instead of running every wire to the ESP32 pin itself.
4. Connect the remaining signal wires straight to the GPIO pins in the tables above.

Tip: the ESP32 DevKit is wide. On a single breadboard it often leaves free holes on only one side of the board. If that happens, wire that side through the breadboard and connect the other side's pins with female jumper wires, or put two breadboards side by side.

## Software setup

### 1. Arduino IDE
Install [Arduino IDE 2](https://www.arduino.cc/en/software).

### 2. ESP32 board support
1. Go to **File → Preferences → Additional boards manager URLs** and add:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. Go to **Tools → Board → Boards Manager**, search for **esp32** and install **esp32 by Espressif Systems** (version 3.x).

### 3. U8g2 library
Go to **Tools → Manage Libraries**, search for **U8g2** and install **U8g2 by oliver**.

### 4. Upload
1. Open `esp32_oled_snake/esp32_oled_snake.ino`.
2. **Tools → Board → esp32 → ESP32 Dev Module**
3. **Tools → Port** → select your ESP32's COM port.
4. Click **Upload**.

If no COM port appears, install the USB driver for your board's USB chip: [CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers) or [CH340](https://www.wch-ic.com/downloads/CH341SER_EXE.html). The chip name is printed on the small chip next to the USB connector.

#### Using arduino-cli instead
```bash
arduino-cli core install esp32:esp32
arduino-cli lib install U8g2
arduino-cli compile --fqbn esp32:esp32:esp32 --upload -p COM5 esp32_oled_snake
```
Change `COM5` to your port (`/dev/ttyUSB0` on Linux).

## How to play

| Control | Action |
|---------|--------|
| Joystick | Steer the snake |
| Joystick button (press down) | Start / pause / resume / play again |
| Turbo button (hold) | Double speed |

Eat the food to grow. Hitting the wall or your own body ends the game. If you fill the whole screen, you win.

## Settings
All settings are at the top of `esp32_oled_snake.ino`:

| Setting | Default | Meaning |
|---------|---------|---------|
| `LANG_TR` | `1` | `1` = Turkish screen texts, `0` = English |
| `USE_I2C` | `0` | `0` = SPI display, `1` = I2C display |
| `WRAP_WALLS` | `0` | `1` = no walls: the snake comes out on the other side |
| `INVERT_X` | `0` | Set to `1` if left and right are reversed |
| `INVERT_Y` | `0` | Set to `1` if up and down are reversed |

The starting speed (`stepMs = 160`) and the speed-up per food (`stepMs -= 4`) are in `startGame()` and `moveSnake()`.

## Why these choices?

**Why U8g2?**
Most 2.42" modules use the **SSD1309** controller, not the SSD1306 found on small 0.96" displays. The popular Adafruit SSD1306 library sometimes works with them, but often shows a shifted or garbled image. U8g2 supports the SSD1309 directly, works over both SPI and I2C, and comes with many built-in fonts. It also offers a full frame buffer mode (`_F_`): each frame is drawn in memory and sent at once, so the image doesn't flicker.

**Why SPI instead of I2C?**
SPI is many times faster. A full 128x64 frame goes out in about a millisecond at hardware SPI speed, while I2C at 400 kHz needs over 20 ms. The game redraws the whole screen in every loop, so SPI keeps it smooth. I2C works too and needs fewer wires.

**Why GPIO18 and GPIO23 for the display?**
They are the ESP32's hardware SPI (VSPI) clock and MOSI pins. Using them lets the SPI hardware do the work instead of slower bit-banging in software.

**Why GPIO34 and GPIO35 for the joystick?**
They are on **ADC1**. The ESP32's other ADC (ADC2) cannot be used while Wi-Fi is on, so ADC1 pins keep the project ready for future Wi-Fi features. GPIO34/35 are also input-only, which is all a joystick needs, and that leaves the general-purpose pins free.

**Why GPIO25 and GPIO26 for the buttons?**
They are normal input pins with internal pull-up resistors and no special role at boot. Some other pins (0, 2, 12, 15) affect how the ESP32 starts, so it's safer to avoid them for buttons.

**Why Preferences for the high score?**
`Preferences` is the ESP32's built-in way to store small values in flash (NVS). It handles wear leveling itself, so writing the high score after each game is safe.

## Troubleshooting

| Problem | Fix |
|---------|-----|
| The display stays dark | Check the **RES** and **CS** wires. Make sure VCC goes to 3.3V and GND is shared. If your module has 4 pins, set `USE_I2C 1`. |
| The image is shifted, has garbage at the edges or looks noisy | In the code, change `NONAME0` to `NONAME2` in the display line. |
| The snake goes the wrong way | Set `INVERT_X` or `INVERT_Y` to `1`. |
| Up/down and left/right are swapped | Swap the VRx and VRy wires (GPIO34 ↔ GPIO35). |
| The snake turns by itself | The joystick isn't centered near 2048. Increase `DEADZONE` in `readJoystick()`, for example to 1300. |
| The button does nothing | SW must go to GPIO25, and the other side of the button is the joystick's GND. |
| No COM port / upload fails | Use a data USB cable and install the CP210x or CH340 driver. If upload hangs at "Connecting...", hold the **BOOT** button on the ESP32 until it starts writing. |
| "U8g2lib.h: No such file" | Install the U8g2 library (see Software setup). |

## Project structure
```
esp32-oled-snake/
├── esp32_oled_snake/
│   └── esp32_oled_snake.ino   # the game
├── docs/
│   ├── wiring-diagram.svg     # wiring diagram
│   └── photos/                # photos of the build
├── README.md                  # this file (English)
└── README.tr.md               # Turkish
```

## How the code works
- **State machine:** the game is always in one of four states: `MENU`, `PLAYING`, `PAUSED`, `GAME_OVER`. Each loop reads input for the current state, then draws the screen for it.
- **Timing without `delay()`:** the snake moves when `millis()` says enough time has passed, so the joystick and buttons are read continuously and nothing feels laggy.
- **Snake body:** two arrays hold the x and y of each segment. Each step shifts the body by one and puts the head in its new cell. When the snake eats, the length grows by one, so the tail stays where it was.
- **No U-turns:** a joystick direction opposite to the current one is ignored, so you can't crash into your own neck by accident.

## Ideas for next steps
- Add a buzzer for eat and game-over sounds
- More games on the same hardware: Pong, Tetris-like, Flappy, a space shooter
- A start menu to pick a game or a difficulty level
- Run it on a LiPo battery with a charging module and put it in a 3D-printed case

## License

[MIT](LICENSE): free to use, modify and share, including in commercial projects. Keep the copyright notice.
