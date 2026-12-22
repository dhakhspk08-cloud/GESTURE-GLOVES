# ESP32 Gesture Glove – Gesture to Speech

A wearable glove that turns hand gestures into spoken phrases. Five flex sensors read finger bending, an MPU6050 reads hand tilt, and an ESP32 matches the pose to a phrase that is played from an SD card through a DFPlayer Mini, an amplifier and a 3 W speaker. An OLED shows live finger bend, current mode and the last phrase spoken.

Useful as an assistive communication aid, a sign-to-speech prototype, or a learning project in sensors, I2C, ADC and audio.

## Features
- 5 flex sensors, with auto-calibration at every power-on (no buttons needed)
- 8 hand gestures x 2 modes (hand level / hand tilted up) = **16 phrases**
- Hold-to-confirm (0.7 s) and cooldown to avoid accidental triggers
- Live finger-bend bars and mode on a 128x64 OLED
- Speaker output through a 3 W amplifier, powered by a 5 V rechargeable battery
- Serial debug output at 115200 baud for tuning

## Components
| Qty | Component |
|-----|-----------|
| 1 | ESP32 WROOM DevKit |
| 1 | MPU6050 accelerometer/gyro module |
| 5 | Flex sensors |
| 5 | 10 kΩ resistors (voltage dividers) |
| 1 | DFPlayer Mini |
| 1 | microSD card (FAT32) |
| 1 | 0.96" SSD1306 OLED, I2C, 128x64 |
| 1 | Audio amplifier board |
| 1 | 3 W speaker |
| 1 | 5 V rechargeable battery / power bank |
| – | Glove, wires, optional 1 kΩ resistor + 1000 µF capacitor |

## Pin connections
| Part | Part pin | ESP32 pin |
|------|----------|-----------|
| Flex 1 (thumb) | divider node | GPIO36 (VP) |
| Flex 2 (index) | divider node | GPIO39 (VN) |
| Flex 3 (middle) | divider node | GPIO34 |
| Flex 4 (ring) | divider node | GPIO35 |
| Flex 5 (pinky) | divider node | GPIO32 |
| MPU6050 | SDA / SCL | GPIO21 / GPIO22 |
| OLED | SDA / SCL | GPIO21 / GPIO22 (shared I2C) |
| DFPlayer | RX (via 1 kΩ) | GPIO17 (TX2) |
| DFPlayer | TX | GPIO16 (RX2) |

Power: battery 5 V -> ESP32 VIN, DFPlayer VCC, amplifier VCC. MPU6050 and OLED run from the ESP32 3V3 pin. **All grounds must be common.** See [docs/wiring.md](docs/wiring.md) for diagrams.

## Software setup
1. Install the Arduino IDE and the **ESP32 board package** (Espressif).
2. Install these libraries from Library Manager:
   - Adafruit SSD1306, Adafruit GFX Library, Adafruit BusIO
   - Adafruit MPU6050, Adafruit Unified Sensor
   - DFRobotDFPlayerMini
3. Open `src/gesture_glove/gesture_glove.ino`, select **ESP32 Dev Module**, and upload.

PlatformIO users: `platformio.ini` is included.

## SD card audio
1. Format the SD card as **FAT32**.
2. Generate the voice files: `pip install gTTS` then `python tools/generate_audio.py` (use `--lang ta` for Tamil after translating the phrases). You can also record your own voice.
3. Copy the `mp3` folder to the **root** of the SD card. Files must be named `0001.mp3` ... `0016.mp3`.

## Using the glove
1. Power on. The OLED asks you to **hold your hand flat** for 3 s, then **make a fist** for 3 s. This sets each finger's range.
2. Make a gesture and hold it for about 0.7 s. The phrase is spoken.
3. Tilt your hand up (fingers pointing upward, past about 50°) to switch to **Mode B**, which has the second phrase for each gesture.
4. Change the pose (or relax the hand) before repeating the same phrase.

### Gesture table
Finger state: **S** = straight, **B** = bent.

| # | Thumb | Index | Middle | Ring | Pinky | Mode A (level) | Mode B (tilted up) |
|---|-------|-------|--------|------|-------|----------------|--------------------|
| 1 | S | S | S | S | S | Hello | Goodbye |
| 2 | B | B | B | B | B | Yes | No |
| 3 | S | B | B | B | B | Good | Not good |
| 4 | B | S | S | B | B | Thank you | Please |
| 5 | B | S | B | B | B | I need help | Stop |
| 6 | S | B | B | B | S | Water | Food |
| 7 | S | S | B | B | B | Washroom | Medicine |
| 8 | S | S | B | B | S | I love you | Call my family |

Edit [`gestures.h`](src/gesture_glove/gestures.h) to change patterns or phrases (and update `tools/generate_audio.py` to match).

## Tuning (`config.h`)
| Setting | Purpose |
|---------|---------|
| `HOLD_MS` | How long a gesture must be held |
| `COOLDOWN_MS` | Minimum gap between phrases |
| `PITCH_ON_DEG` / `PITCH_OFF_DEG` | Tilt angle for switching to Mode B |
| `BEND_HYST` | Stability margin around the bend threshold |
| `DF_VOLUME` | Speaker volume (0–30) |

If Mode B triggers at the wrong angle, check the Serial Monitor `pitch` value and adjust it, or change how the MPU6050 is mounted on the glove.

## Troubleshooting
- **"DFPlayer/SD error"**: check TX/RX are crossed, the card is FAT32 and the `mp3` folder is in the root.
- **"Calib failed: Finger N no change"**: that flex sensor or its 10 kΩ divider is wired wrong, or you did not bend it fully.
- **Speaker hiss or resets when audio plays**: add a 1000 µF capacitor across 5 V/GND near the DFPlayer and amplifier, and keep grounds common.
- **Wrong gestures**: open the Serial Monitor (115200), read the `bent:` bits and compare them to the gesture table.
- **OLED blank**: try address `0x3D` in `config.h`.

## Project structure
```
esp32-gesture-glove/
├── README.md
├── LICENSE
├── platformio.ini
├── src/gesture_glove/      # Arduino sketch (.ino, config.h, gestures.h)
├── tools/generate_audio.py # creates the mp3 files
├── sd_card/mp3/            # put generated mp3 files here, copy to SD
├── hardware/               # bill of materials
└── docs/                   # wiring guide, add photos to docs/images
```

## Future improvements
- Use the MPU6050 gyro for motion gestures (wave, shake)
- Bluetooth/Wi-Fi output to a phone app
- Machine-learning gesture classification
- Battery level indicator and charging circuit
- Custom PCB and a more compact enclosure

## License
MIT. See [LICENSE](LICENSE).
